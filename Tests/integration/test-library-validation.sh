#!/usr/bin/env bash
# Regression test: the signed host must load plug-ins signed by someone else.
#
# Release builds are Developer ID signed with hardened runtime. Hardened runtime turns on
# library validation, and without com.apple.security.cs.disable-library-validation dlopen
# rejects every plug-in that is not signed by the host's team. AgentPluginHost v0.3.0
# shipped that way and failed on every ad-hoc-signed EHL plug-in with
# "Unable to load VST-3 plug-in file" (exit 3), while its own team-signed fixtures loaded.
#
# The foreign-signed fixtures are copies of the staged fixtures re-signed ad-hoc with a
# different identifier, which is how local EHL plug-in builds are signed. A negative
# control re-signs a copy of the host without the entitlement and requires the load to
# fail, so this test fails if the fixtures ever stop reproducing the problem.
set -euo pipefail

if [[ $# -ne 3 ]]; then
  echo "usage: test-library-validation.sh <agent_plugin_host.app> <effect.vst3> <instrument.vst3>" >&2
  exit 2
fi

app="$1"
effect_fixture="$2"
instrument_fixture="$3"
entitlement='com.apple.security.cs.disable-library-validation'
host="${app}/Contents/MacOS/AgentPluginHost"
helper="${app}/Contents/Helpers/agent_plugin_scanner"
work_dir="$(mktemp -d)"
trap 'rm -rf "${work_dir}"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

[[ -x "${host}" ]] || fail "host is not executable: ${host}"
[[ -x "${helper}" ]] || fail "scanner helper is not executable: ${helper}"
[[ -d "${effect_fixture}" ]] || fail "effect fixture is missing: ${effect_fixture}"
[[ -d "${instrument_fixture}" ]] || fail "instrument fixture is missing: ${instrument_fixture}"

# 1. The shipped signature: hardened runtime plus the entitlement on the app and helper.
for code in "${app}" "${helper}"; do
  details="$(codesign -d --verbose=4 "${code}" 2>&1)"
  grep -Eq '^CodeDirectory .*flags=0x[0-9a-f]+\([^)]*runtime' <<< "${details}" \
    || fail "${code} is not signed with hardened runtime"
  codesign -d --entitlements :- "${code}" 2>/dev/null | grep -Fq "<key>${entitlement}</key>" \
    || fail "${code} lacks ${entitlement}"
done

# 2. Foreign-signed fixtures.
foreign_effect="${work_dir}/foreign_effect.vst3"
foreign_instrument="${work_dir}/foreign_instrument.vst3"
ditto "${effect_fixture}" "${foreign_effect}"
ditto "${instrument_fixture}" "${foreign_instrument}"
codesign --force --deep --sign - --identifier jp.ehl.aph.foreign.effect "${foreign_effect}" 2>/dev/null
codesign --force --deep --sign - --identifier jp.ehl.aph.foreign.instrument "${foreign_instrument}" 2>/dev/null

run_offline() {
  local host_binary="$1" plugin="$2" name="$3"
  "${host_binary}" \
    --mode offline \
    --no-gui \
    --plugin "${plugin}" \
    --source silence \
    --run-seconds 0.5 \
    --report "${work_dir}/${name}.json" \
    --events "${work_dir}/${name}.ndjson" \
    > "${work_dir}/${name}.stdout" 2> "${work_dir}/${name}.stderr"
}

# 3. The host loads and runs both; the scanner helper lists both.
for kind in effect instrument; do
  plugin="${work_dir}/foreign_${kind}.vst3"
  if ! run_offline "${host}" "${plugin}" "${kind}"; then
    cat "${work_dir}/${kind}.stderr" >&2
    fail "host could not run foreign-signed ${kind}"
  fi
  jq -e '.passed == true
         and .exitCode == 0
         and (.plugins | length) == 1
         and .plugins[0].loaded == true' "${work_dir}/${kind}.json" >/dev/null \
    || fail "unexpected report for foreign-signed ${kind}: $(cat "${work_dir}/${kind}.json")"

  "${helper}" "${plugin}" > "${work_dir}/${kind}-scan.json" \
    || fail "scanner helper failed on foreign-signed ${kind}"
  jq -e '.passed == true and (.plugins | length) == 1 and .plugins[0].format == "VST3"' \
    "${work_dir}/${kind}-scan.json" >/dev/null \
    || fail "unexpected scan for foreign-signed ${kind}: $(cat "${work_dir}/${kind}-scan.json")"
done

# 4. Negative control: the same host without the entitlement must refuse the plug-in.
control_app="${work_dir}/control.app"
ditto "${app}" "${control_app}"
codesign --force --sign - --options runtime "${control_app}/Contents/Helpers/agent_plugin_scanner" 2>/dev/null
codesign --force --sign - --options runtime "${control_app}" 2>/dev/null
#    Some machines do not enforce library validation at all (GitHub-hosted macOS runners
#    load the fixture here). Steps 1-3 still guard the release signature there; set
#    AGENTPLUGINHOST_REQUIRE_LV_CONTROL=1 to make an unenforced control a failure.
if run_offline "${control_app}/Contents/MacOS/AgentPluginHost" "${foreign_effect}" control; then
  if [[ "${AGENTPLUGINHOST_REQUIRE_LV_CONTROL:-0}" == "1" ]]; then
    fail "a hardened host without ${entitlement} loaded the foreign-signed fixture; the fixture no longer reproduces library validation"
  fi
  echo "library validation: foreign-signed effect and instrument load; SKIPPED negative control: this machine does not enforce library validation"
  exit 0
fi
grep -Fq 'Unable to load VST-3 plug-in file' "${work_dir}/control.stderr" \
  || fail "negative control failed for an unexpected reason: $(cat "${work_dir}/control.stderr")"

echo "library validation: foreign-signed effect and instrument load; control without ${entitlement} is rejected"

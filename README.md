# AgentPluginHost

AgentPluginHost is an EHL JUCE 8 desktop plug-in test host for deterministic manual, agent, and CI validation. It supports VST3 on macOS and Windows plus AUv2 `.component` bundles on macOS. It provides a serial plug-in chain, generated/file/mic input, sample-accurate MIDI, loopback OSC control, asynchronous float WAV capture, audio statistics, NDJSON progress, and final JSON reports.

## Identity

- Product: `AgentPluginHost`
- Bundle ID: `jp.ehl.agentpluginhost`
- Manufacturer: `EsionHsrahLatigid`
- Fixture manufacturer code: `EHL_`
- JUCE revision: `7c9d3783b127263d72bb65fe0a7e2dc8a02a7ac2` (`8.0.13`)

## Build

```sh
cmake --preset engine-debug -DEHL_JUCE_SOURCE_DIR=/path/to/JUCE
cmake --build --preset engine-debug
ctest --preset engine-debug --output-on-failure

cmake --preset host-release -DEHL_JUCE_SOURCE_DIR=/path/to/JUCE
cmake --build --preset host-release
ctest --preset host-release --output-on-failure
```

When `EHL_JUCE_SOURCE_DIR` is omitted, CMake fetches the pinned JUCE revision. See [BUILD.md](BUILD.md) for the target and artifact contract.

## Stable artifacts

```text
artifacts/host-release/macos-universal/app/agent_plugin_host.app
artifacts/host-release/macos-universal/scanner/agent_plugin_scanner
artifacts/host-release/macos-universal/fixtures/aph_test_gain.vst3
artifacts/host-release/macos-universal/fixtures/aph_test_synth.vst3
artifacts/host-release/macos-universal/fixtures/aph_test_gain.component
artifacts/host-release/macos-universal/fixtures/aph_test_synth.component
artifacts/host-release/macos-universal/ARTIFACTS.txt

artifacts/host-release/windows-x64/app/agent_plugin_host.exe
artifacts/host-release/windows-x64/scanner/agent_plugin_scanner.exe
artifacts/host-release/windows-x64/fixtures/aph_test_gain.vst3
artifacts/host-release/windows-x64/fixtures/aph_test_synth.vst3
artifacts/host-release/windows-x64/ARTIFACTS.txt
```

## Usage

```sh
AgentPluginHost --mode offline --plugin /path/to/plugin.vst3 \
  --source sine --run-seconds 1 --record result.wav --report result.json

AgentPluginHost --help
AgentPluginHost --list-devices
AgentPluginHost --inspect-plugin /path/to/plugin.vst3
```

For interactive use, launch the app with no `--plugin` argument, then use `PLUGIN > ADD VST3...`. On macOS the same `PLUGIN` menu is available both in the system menu bar and inside the host window, and `PLUGIN > ADD AUDIO UNIT...` also loads AUv2 `.component` bundles. You can drag supported bundles from Finder or Explorer onto the main console. Each selection is appended to the current chain; a bundle containing multiple plug-in classes adds all detected classes in scan order. During a realtime chain edit, the host briefly detaches its audio callback, updates the prepared chain, and resumes without resetting the source, transport, analysis, or capture state.

macOS Audio Units must be installed in a CoreAudio component location such as `~/Library/Audio/Plug-Ins/Components` or `/Library/Audio/Plug-Ins/Components` so the system registrar can discover them. The AU menu opens the user Components directory by default. Arbitrary copied `.component` paths that are not registered may fail to scan even when the bundle itself is valid.

Each loaded row exposes `GUI` for the native plug-in editor (with generic fallback), `PARAMS` for the generic parameter editor, and `DEL` to remove that plug-in. `PLUGIN > REMOVE PLUG-IN` lists the current entries by index and name for individual removal, while `PLUGIN > REMOVE ALL PLUG-INS` clears the chain.

The realtime console also maps `A W S E D / F T G Y H U J / K O L P ;` to MIDI notes C4-E5 by default, matching the familiar DAW computer-keyboard piano row. The same notes are available from the visible bottom keyboard. Use `MIDI ON/OFF` to gate the test keyboard and `OCT -` / `OCT +` to shift both the displayed and played range by up to four octaves; disabling or transposing safely releases held notes first.

The complete behavior contract is in [AGENT_PLUGIN_TEST_HOST_SPEC.md](AGENT_PLUGIN_TEST_HOST_SPEC.md). The EHL visual and interaction contract is in [DESIGN.md](DESIGN.md).

## Release binaries

Successful `main` CI runs produce checksum manifests and fixed-name ZIPs for:

- macOS universal 2 (arm64 + x86_64): `AgentPluginHost-macos-universal.zip`
- Windows x64: `AgentPluginHost-windows-x64.zip`

Pushing a semantic-version tag matching the CMake project version promotes the artifacts built from that exact commit into a GitHub Release. The release workflow does not rebuild. macOS bundles and the embedded scanner helper are Developer ID signed with Hardened Runtime, notarized, stapled, and independently verified before publication. The app and helper carry `com.apple.security.cs.disable-library-validation` (`Entitlements/AgentPluginHost.entitlements`) so the host can load plug-ins signed by other teams or ad-hoc; the release verification loads ad-hoc-signed fixtures to prove it. Each release also publishes `SHA256SUMS.txt` and `VERSION.txt`; the stable latest URLs are under `https://github.com/EsionHsrahLatigid/AgentPluginTester/releases/latest/download/`.

## Codex skill

The repository includes `skills/use-agent-plugin-tester` for repeatable agent-driven GUI and offline validation. Its macOS and Windows launchers fetch the matching checksum-verified ZIP from GitHub Releases on first use and retain a versioned user cache; no application binary is tracked in Git. Install it globally for Codex from a local checkout:

```sh
npx skills add . --skill use-agent-plugin-tester -g -a codex -y
```

Install the published skill with:

```sh
npx skills add EsionHsrahLatigid/AgentPluginTester --skill use-agent-plugin-tester -g -a codex -y
```

The launchers use GitHub Latest by default. The current public release can be pinned with `--host-version v0.4.0`; use `--update` to refresh the selected version and `--offline` to prohibit downloads. macOS caches under `~/Library/Caches/AgentPluginTester`; Windows caches under `%LOCALAPPDATA%\AgentPluginTester\Cache`.

## License

The project source is MIT licensed. JUCE and hosted plug-ins have separate licenses that must be satisfied before distribution or automated loading.

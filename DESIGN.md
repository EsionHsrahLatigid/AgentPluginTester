# AgentPluginHost UI Design

Status: integrated and visually verified for the `juce-plugin` profile.

## Aesthetic direction

The UI is a spacious harsh lab-console surface: flat monochrome, 4 px grid, square controls, dense operational readouts, and quantized meter data. It uses only `#050505`, `#2A2A2A`, `#8A8A86`, and `#F2F2F0`. There are no gradients, glow, chromatic accents, fake hardware details, decorative waveform logos, or damaged operational labels.

The surface expresses the EHL system through jagged grid construction, hard inversion states, ordered dither warnings, and reduced control travel. The wordmark is intentionally not embedded yet because the final serif logo and damage grammar are unresolved brand decisions.

The standalone app icon uses the canonical EHL symbol in off-white on near-black. Its flat square construction stays inside the circular-safe area and remains legible at 32 px; it introduces no audio-symbol shorthand or decorative glitch debris.

## Actual-size rationale

Implemented default size: `1080 x 720` logical px. The host is resizable from `1080 x 640` through `1600 x 1000`. The minimum preserves all eight plug-in rows, their metadata/meter lanes, the removal control, and the MIDI enable/octave-control row.

The larger test-console layout keeps the complete workflow visible at 100% scale:

- Left rail: source, transport, and status retain readable values and 28–32 px-high controls.
- Center chain: up to eight visible plugin rows expose metadata, latency, meter, bypass, native GUI, generic parameters, reorder controls, and removal.
- Right rail: larger input/chain/output peak and RMS meters, OSC status, capture/report state, and pass/fail state.
- Bottom rail: a permanently visible 17-note MIDI keyboard supports both pointer and computer-key input.
- Header: session, mode, sample rate, block size, plugin count, and result state remain visible during testing.

The former `512 x 320` compact surface was retired because it hid the MIDI interaction model, constrained plug-in metadata, and produced undersized GUI/editor controls. Widths below 1080 are also rejected because six per-row controls plus the FX meter collapse the required name and metadata lane. This product prioritizes test throughput over plug-in-like compactness.

## Integration contract

Files:

- `Source/ui/AgentPluginHostUI.h`
- `Source/ui/AgentPluginHostUI.cpp`

Expected include/link dependencies:

- Include `Source/ui/AgentPluginHostUI.h` from the application layer.
- Compile `Source/ui/AgentPluginHostUI.cpp` into the JUCE app target.
- Link with `juce::juce_gui_basics`.

Primary classes:

- `agentpluginhost::ui::HostMainComponent`
- `agentpluginhost::ui::HostMainWindow`

State input:

- Build an `agentpluginhost::ui::HostUiState` snapshot on the message thread.
- Call `HostMainComponent::setState(state)` whenever source, transport, chain, meter, OSC, report, or status data changes.
- `PluginSlotState::stableId` is reserved for the host's runtime UUID or persistent chain ID. The current component IDs use visible row indices for deterministic automation; command callbacks receive the plugin `index` field.

Action output:

- Fill `agentpluginhost::ui::HostUiActions`.
- Call `HostMainComponent::setActions(actions)`.
- Callbacks are intentionally UI-to-controller only. They must enqueue app/core commands and must not touch the audio thread directly.

Callback expectations:

- `addPlugins(paths)`: append supported `.vst3` bundles, or macOS AUv2 `.component` bundles, selected from the `PLUGIN` menu or dropped onto the console. The controller owns scanning, safe realtime suspension, loading, reporting, and UI refresh.
- `play()`: request `/transport/play`.
- `stop()`: request `/transport/stop`.
- `panic()`: request `/host/panic` and all-notes-off behavior.
- `toggleRecording()`: request capture start/stop based on current capture state.
- `writeReport()`: request `/host/report/write`.
- `setSourceByDelta(delta)`: cycle the source list by `-1` or `+1`.
- `toggleBypass(index)`: request `/plugin/<index>/bypass`.
- `showNativeEditor(index)`: open or front the plugin's native editor; fall back to the generic parameter editor when no native editor exists.
- `showGenericEditor(index)`: open or front the JUCE generic parameter editor.
- `removePlugin(index)`: remove the selected chain slot through its visible `DEL` button or the `PLUGIN > REMOVE PLUG-IN` submenu. The controller closes that slot's editor windows, performs the edit at a safe realtime suspension boundary, reindexes the remaining chain, and refreshes configuration, report, menu, and UI state.
- `movePlugin(index, targetIndex)`: move a chain slot while stopped, or let the controller reject it.

Automation IDs:

- `host.main`
- `source.prev`
- `source.next`
- `transport.play`
- `transport.stop`
- `transport.panic`
- `capture.toggle`
- `report.write`
- `plugin.<row>.bypass`
- `plugin.<row>.editor.native`
- `plugin.<row>.editor.generic`
- `plugin.<row>.move.up`
- `plugin.<row>.move.down`
- `plugin.<row>.remove`

Human loading surfaces:

- Embedded monochrome menu bar: `PLUGIN > ADD VST3...` (stable item ID `1`) and macOS-only `PLUGIN > ADD AUDIO UNIT...` (stable item ID `2`). On macOS the same model is registered as the native system menu so both surfaces execute the same commands.
- Dynamic `PLUGIN > REMOVE PLUG-IN` submenu for individual chain slots plus `REMOVE ALL PLUG-INS` (stable item ID `3`).
- Multi-select native file choosers supporting package-style macOS VST3/AUv2 bundles and directory-style Windows VST3 bundles.
- Whole-console file drop target accepting `.vst3` paths plus `.component` paths on macOS and removing duplicate paths before dispatch.
- High-contrast `DROP PLUG-IN TO ADD TO CHAIN` overlay while an acceptable drag is over the console.
- Empty-chain guidance names both the menu and drag-and-drop paths.

The component also exposes an Ableton/Logic-style chromatic computer-keyboard layout (`A W S E D / F T G Y H U J / K O L P ;`, default MIDI notes 60-76, C4-E5). A dedicated `MIDI ON/OFF` control gates both pointer and computer-key input, while `OCT -` / `OCT +` shift the visible and playable range from -4 to +4 octaves. Disabling or transposing first emits Note Off for every note held at the previous pitch. Pointer and key press/release are translated to queued Note On/Off commands without touching the audio processor directly. Repeated key-down events do not retrigger an already held note, and the visible monochrome key cells invert while active.

## UI coverage

The surface exposes the required operational groups:

- Source: type, level, frequency, channel layout, source cycling.
- Transport: play/stop/panic, BPM, time signature, sample position.
- Plugin chain: index, name, vendor, version, format, load state, bypass, native editor, generic editor, reorder controls, removal, latency, per-stage meter.
- Meters: input, chain, output peak readouts with quantized bars and dither fault indication.
- OSC: bind, port, enabled implied by bind status, RX, drop/reject/overflow total, last event.
- Report/capture: recording state, JSON report status/path, pass/fail.
- Status: warning count, error count, last host status.

## Typography

Control typography requests `Departure Mono`, a bitmap-influenced mono face distributed under the SIL Open Font License. The repository does not bundle the font file; production packaging should either embed the licensed font as binary data or replace `typefaceName` with the approved embedded EHL UI font. JUCE's platform fallback remains usable when it is unavailable.

## Verification notes

The `AgentPluginHost` JUCE GUI target compiles these files and opens `HostMainWindow`. Visual QA was performed on macOS at `1080 x 720` after an actual realtime-device launch with the staged fixtures. The host showed the complete three-column console and MIDI rail without clipping; the row `GUI` action opened the plug-in editor, and both `DEL` and the native removal submenu removed the loaded gain fixture. The native and embedded `PLUGIN > ADD VST3...` paths each opened the chooser. A minimum-size regression test verifies all eight rows' automation targets remain visible, inside the component, and at least `32 x 28` logical px. Additional regression coverage verifies platform-specific VST3/AUv2 drag filtering, stable menu IDs, path de-duplication, prepared-chain append/removal behavior, and staged gain-fixture synchronization across chain, configuration, and report state. The macOS integration test also proves that a registered staged AUv2 fixture scans, loads, renders offline, and reports its format as `AudioUnit`.

The design was cross-checked against the existing Canva direction `EHL / Plugins / 8-bit UI Template` (design ID `DAHSB2E1xQE`). Brand-template enumeration was unavailable under the connected Canva plan, so the implementation uses the established code-native EHL system rather than introducing an unverified logo treatment.

Release binaries are not stored inside the repository skill. The macOS universal 2 and Windows x64 skill launchers resolve platform ZIPs from immutable GitHub Releases, verify `SHA256SUMS.txt`, and execute from a versioned user cache.

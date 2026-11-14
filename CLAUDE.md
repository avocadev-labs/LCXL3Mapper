# LCXL3Mapper: project notes for Claude

Proof of concept: map Novation Launch Control XL 3 controls to VST3 parameters by **VST3 ParamID**, with
per-plug-in mapping presets that recall automatically. Headless JUCE 9 host, macOS arm64.

- `docs/DEVICE.md`: verified device facts vs documented protocol.
- `docs/DESIGN.md`: integration options, user flow, architecture, staged plan.

## Build and test

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release   # JUCE at ~/Developer/JUCE (or -DJUCE_DIR=)
cmake --build build
ctest --test-dir build --output-on-failure
```

## Use

```sh
B=build/lcxl3map_artefacts/Release/lcxl3map
V=/Library/Audio/Plug-Ins/VST3/Vinyl.vst3
$B list  $V                                     # parameter IDs
$B bind  $V 3 --cc=13 --channel=16 --curve=exponential
$B learn $V 1 --max=0.8                         # move a control on the XL 3 (Custom mode)
$B apply $V 16:13:64 16:37:127                  # fresh host: recall + simulated CCs
$B run   $V --seconds=60                        # live from "LCXL3 1 MIDI Out"
```

Presets go to `~/Library/Application Support/LCXL3Mapper/presets/<plugin id>.json`, and `--mapping=file.json` sets a
per-instance override. The device must be in a Custom mode (Mode + button 16 = factory map) so that controls arrive
on `LCXL3 1 MIDI Out`.

`tools/lcxl3mon.swift` is a MIDI monitor and query tool (`swiftc -O tools/lcxl3mon.swift -o lcxl3mon`).

## Structure

| Path | Role |
|---|---|
| `src/core` | pure logic: bindings, transforms, soft takeover, JSON store |
| `src/host` | VST3 hosting, mapping engine, reconnecting MIDI input |
| `src/cli` | commands |
| `src/config/Constants.h` | port name, tolerances, paths |
| `tests/` | JUCE UnitTest runner (ctest) |

## Conventions

- JUCE style (Allman braces, space before call parens), C++20, no warnings.
- Map by VST3 ParamID string (`HostedAudioProcessorParameter::getParameterID`), never by index.
- CLI long options: both `--opt=value` and `--opt value` work (`option()` in Commands.cpp).
- No remote yet: run `/start-project` to create the GitHub repo + CI.

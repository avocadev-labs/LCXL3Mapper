# Mapping the Launch Control XL 3 to VST3 parameters

## Key distinction

| Layer | What it is | Who owns it |
|---|---|---|
| MIDI CC | `channel + controller number + 0–127` on a CoreMIDI port | the controller |
| VST3 ParamID | a 32-bit ID the plug-in assigns to each parameter, normalised 0–1 | the plug-in |
| Host automation | the host calling `setParamNormalized` / `performEdit` and recording it | the host |

A CC only reaches a VST3 parameter in one of two ways:
1. **The plug-in's own MIDI Learn.** The host forwards MIDI to the plug-in. VST3 has no MIDI CC input events, so the host must translate CCs through `IMidiMapping`. Behaviour varies per plug-in, and the host does not see the mapping.
2. **The host maps the CC to a ParamID.** Only a host can see the ParamIDs, write them, and stay in sync with mouse edits and automation.

A MIDI-only utility (CC remapper, virtual port) can reshape CCs but can never address a VST3 parameter or read its value back. Pickup, feedback and multi-instance handling therefore need code that **hosts the plug-in**: a DAW, a plug-in host app, or a wrapper plug-in.

## Approaches

| # | Approach | Covers | Limits | Effort |
|---|---|---|---|---|
| A | **Live 12 built-in XL 3 script** (DAW Control mode), already active | Selected device's parameters on encoders, Configure to choose which VST3 params, banks via Page buttons, names on OLED, LED feedback | Fixed layout (Live decides which control drives which param), Live only, no per-control curves or ranges | none |
| B | **Live MIDI Map (⌘M) on a Custom mode** (`LCXL3 1 MIDI Out` with Remote=on) | Click param → move control; min/max (inverted if min>max); global Takeover mode (Pick-up/Value Scaling); saved with the Set | Per Live Set, not per plug-in; no banks; no curves; no hardware feedback in custom modes | minutes |
| C | Plug-in's own MIDI Learn | Works in any host | Per-plug-in UI, often no ranges, pickup or feedback, invisible to the host | none |
| D | Dedicated host (Gig Performer, Blue Cat PatchWork, Carla, Element: **not installed, not verified**) | Widget/parameter learn, ranges, rackspaces/banks; some have SysEx/feedback scripting | Another app in the chain; not inside Live; cost or learning curve | install + setup |
| E | **Custom host (this repo)** | Everything on the wish list, per plug-in presets, XL 3 OLED/LED via [PRG] SysEx | Must be built; to work *inside* Live it has to become a wrapper VST3 | staged, below |

**Simplest suitable option:**
- **Today, inside Live, use A for browsing and B for fixed per-song mappings.**
- **Only E delivers** per-plug-in auto-recall, named banks, curves, per-control pickup and XL 3 display feedback.
- E inside Live means a wrapper VST3 ("Mapper" plug-in hosting the target plug-in). Standalone, it is the `lcxl3map` host in this repo.

## Proposed user flow (target for E)

1. Load **LCXL3 Mapper** in a track and pick the plug-in to wrap. The plug-in UI opens inside it.
2. The previous mapping for that plug-in recalls automatically. The OLED shows `Bank 1: Main` and the button LEDs show the bank.
3. Click **Learn** beside a parameter, or touch the parameter in the plug-in UI (captured via `performEdit`), then move a control. The binding is saved immediately.
4. Per-binding popover: range, invert, curve, mode (absolute/toggle/momentary/stepped) and pickup.
5. Page ▲▼ switches banks, and the OLED names the active bank. Turning a control shows `param name + value text` on the OLED.
6. "Save as instance override" stores the mapping in the host session. Otherwise it is the per-plug-in default.

## Minimal architecture

```
CoreMIDI ports ─▶ ControllerInput (reconnect by port name) ─▶ MappingEngine ─▶ HostedParameter (VST3 ParamID)
                                                                 │  ▲
                 ControllerOutput (LED/OLED, echo filter) ◀──────┘  └── parameter listener (mouse/automation)
MappingStore: presets/<plugin identifier>.json  (+ per-instance override in host state)
```

- **core/** (pure, unit-tested): `Binding`, `ValueTransform` (range/invert/curve/steps/toggle), `SoftTakeover`, `MappingStore`.
- **host/**: `PluginHost` (JUCE VST3 headless hosting), `MappingEngine`, `ControllerInput`; later `ControllerOutput`.
- **Feedback-loop guard:** feedback goes only to `DAW In` / `MIDI In`, input comes only from `MIDI Out`, so no port is both. Per binding, drop an echoed value equal to the last value sent within ~50 ms, and never re-send a value that came from hardware.
- **Multiple instances:** mapping keyed by plug-in identifier. Each wrapper instance owns its own engine; only the *focused* instance (last touched or selected) gets controller input.

## Stages

1. **PoC (done):** headless host; bind/learn/apply/run; per-plug-in JSON; pickup, toggle, curves, ranges; reconnect polling; recall verified on iZotope Vinyl.
2. **Hardware validation:** run the test sequence in Mode 16. Confirm the CC map, absolute vs relative behaviour, and that custom-mode buttons send 127/0.
3. **Parameter listener:** release pickup on mouse/automation edits through `AudioProcessorParameter::Listener` instead of polling. Add stepped-parameter detents.
4. **Feedback:** a DAW-mode session owned by the mapper (`9F 0C 7F`) gives OLED names/values, LED colours per bank and encoder position echo. This needs Live's XL 3 surface turned off, because both want DAW In.
5. **Wrapper VST3/AU:** JUCE plug-in hosting one child plug-in, with an editor holding the Learn list. State = child state + instance override.
6. **Banks UI and multi-instance focus.**

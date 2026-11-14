# Launch Control XL 3: device facts

Sources: **[V]** verified on this Mac 2026-11-14; **[PRG]** Programmer's Reference Guide v1.0;
**[UG]** User Guide v2.0 (both from fael-downloads-prod.focusrite.com); **[3P]** third-party review.
Anything not marked [V] still needs a hardware test.

## Connection [V]

| Item | Value |
|---|---|
| USB | "LCXL3 1", Focusrite - Novation, VID 0x1235 PID 0x0148, bcdDevice 0x0100 |
| CoreMIDI sources (device → Mac) | `LCXL3 1 MIDI Out` (custom modes), `LCXL3 1 DAW Out` (DAW modes) |
| CoreMIDI destinations | `LCXL3 1 MIDI In`, `LCXL3 1 DAW In`, `LCXL3 1 To DIN Out`, `LCXL3 1 To DIN Out 2` |
| Identity reply | `F0 7E 00 06 02 00 20 29 48 01 00 0p 01 02 0C 1B F7` (p = 00 MIDI port, 01 DAW port); version bytes `01 02 0C 1B` not decoded |
| Surface-mode query | sent `B7 1E 00` to DAW In → got `B6 1E 01` = DAW Mixer mode |
| Why DAW mode | Ableton Live 12.4.25b1 runs the built-in `Launch_Control_XL_3` remote script on DAW Out/In (Live Log.txt). Live has `MIDI Out` with Track=off, Remote=off |
| Software | Novation Components 1.72.1, Ableton Live 12 Beta, pluginval 1.0.4. No Bitwig, Reaper, Logic, Gig Performer, Carla |

## Observed control messages [V] (DAW Mixer mode, Live's XL 3 script active, 2026-11-14)

| Control | Message | Behaviour |
|---|---|---|
| Encoders, rows 1 / 2 / 3 | ch16 CC 77–84 / 85–92 / 93–100 | **relative, offset-64**: 65/66/68 clockwise and 63/62/60 anticlockwise (built-in acceleration ±1/±2/±4). Live switches the rows to relative |
| Faders 1–8 | ch16 CC 5–12 | absolute 7-bit (7…102 seen in partial moves) |
| Touch events | ch15, same CC numbers as the control (5–12, 77–100) | 127 on touch, 0 on release (enabled by Live) |
| Track ▶ / ◀, Page ▲ / ▼, Play, Record | ch1 CC 102 / 103 / 106 / 107 / 116 / 118 | momentary 127 / 0 |
| Shift | ch7 CC63 | momentary 127 / 0 |
| Mode + button N | ch7 CC30 = mode (1, 2, 6–9, 18–29, as [PRG]) **plus undocumented ch7 CC31** = 1, 2, 6–9, 13–24 | sent on every mode change |
| Live reconnect | Live sends `…02 00` / identity / `…02 7F` | Live re-asserts DAW mode when it re-initialises the surface |

Not yet observed: the two 8-button rows, Solo/Arm, Mute/Select, and **anything in a Custom mode** (no message ever arrived on `MIDI Out`).

## Controls [UG]

- 24 endless encoders, one RGB LED each (no LED ring), not touch-sensitive [3P].
- 8 faders, no LEDs.
- 16 RGB buttons.
- Page ▲▼, Track ◀▶, Record, Play, Shift, Mode, Solo/Arm and Mute/Select.
- 128×64 OLED.
- DIN In, Out, Out2/Thru.

## Modes [UG][PRG]

- **Mode slots:** DAW Mixer, DAW Control, Custom 1–15, and read-only Default "Mode 16".
- **Switching on the device:** Mode + one of the 16 buttons.
- **Switching over MIDI:** CC30 on ch7 to DAW In: 1, 2, 6–9 and 18–29.
- **Power-up:** the device starts in standalone (custom) mode, per [PRG].
- **Custom modes:** edited in Components.
  - Per-control options are message type (CC/NRPN/note/PC), number, channel, min/max, name, LED colour, and button momentary/toggle.
  - Relative encoders arrived in later firmware; their encoding is not documented.
  - 14-bit CC/NRPN is mentioned only by a third party [3P].

## Mode 16 / DAW map [UG p.88, PRG p.9]: verify with hardware

| Control | Mode 16 (all ch16) | DAW modes |
|---|---|---|
| Faders 1–8 | CC 5–12 | CC 5–12, ch16 |
| Encoder row 1 / 2 / 3 | CC 13–20 / 21–28 / 29–36 | same, ch16 (absolute; +64 when a row is set relative, offset-64) |
| Button row 1 / 2 | CC 37–44 / 45–52 | ch1 |
| Page ▲▼, Track ◀▶ | n/a | CC 106/107, 103/102, ch1 |
| Record, Play, Solo/Arm, Mute/Select, Shift | n/a | CC 118, 116, 65, 66; Shift CC63 ch7 |

## What software can drive on the device [PRG]

All of this goes to DAW In and is documented for DAW mode. Whether custom modes accept it is **not documented**.

- **DAW mode on/off:** `9F 0C 7F` / `9F 0C 00`.
- **LED colour:** palette `B0 <ctl> <0–127>`, or RGB `F0 00 20 29 02 15 01 53 <ctl> R G B F7`.
- **Encoder position feedback:** send the CC value back while the encoder is absolute.
- **OLED:**
  - Configure: `F0 00 20 29 02 15 04 <target> <cfg> F7`.
  - Text: `… 06 <target> <field> <ASCII> F7`.
  - Bitmap (1216 bytes): `… 09 …`.
- **Feature controls:** CC on ch7, queried on ch8, replies on ch7.
  - Covers relative rows, fader pickup, touch events, brightness, display timeout, global channel and encoder curve.
  - Standalone mode needs `9F 0B 7F` first.

# Retro Keyboard Tester

**English** | [Deutsch](README.de.md)

Keyboard and mouse tester for PCs from **DOS to Windows 10**, with one program per era
in the look of that operating system. Supports PS/2, USB and AT keyboards
(AT protocol tests under DOS/Win9x).

| Era | Directory | Status |
|---|---|---|
| Windows 7–10 | [`win7/`](win7/) | **v0.2 working**, tested on Windows 10 with USB and PS/2 keyboard and mouse |
| Windows XP | [`winxp/`](winxp/) | planned |
| Windows 95/98/ME | [`win9x/`](win9x/) | planned |
| DOS | [`dos/`](dos/) | planned |

Plan, options and feature selection: [docs/PLAN.md](docs/PLAN.md)

Download: [latest release](https://github.com/bertibertig/Retro-Keyboard-Tester/releases/latest)

## Windows 7–10 (`win7/RKT7.exe`)

- On-screen keyboard: white = untested, blue = pressed, green = tested, red = chatter
- Layouts: German ISO 105/102, English US ANSI 104/101, English UK ISO 105, IBM PC/AT 84.
  The default follows the system keyboard layout and can be changed in a drop-down.
- UI in English and German (follows the system language, switch button)
- Raw Input: every event with its device (USB / PS/2 / Bluetooth …, including VID:PID and
  product name), scan code set 1 and set 2, virtual key
- Filter on a single device
- Win keys, Alt+Tab and Ctrl+Esc are captured and can be tested (can be turned off)
- Chatter (< 30 ms between release and the next press), max. keys held at once
  (rollover), typematic delay and rate
- Num/Caps/Scroll LED display and LED chaser test
- Keys outside the layout (F13–F24, multimedia …) under "Other keys"
- Report as text, HTML (with keyboard picture) or JSON; *File → Compare reports*
  shows two JSON reports as a before/after comparison in the browser
- **Guided test** (keys → LEDs with yes/no → key repeat → rollover →
  passed/failed) and **rollover test** with seven patterns (3–11 keys),
  NKRO/nKRO rating and ghost keys
- Scan rate estimate (USB polling rate from the shortest gaps between reports)
- Per key: right click → mark as defective, own chatter threshold; hold time
  (shortest/longest), stuck keys (> 5 s), untested keys can blink
- Character column in the log (what the key types in the OS layout); injected input
  (AutoHotkey, on-screen keyboard) is shown in grey and not counted
- Click sound, workshop mode (full screen, "Next keyboard" saves the report),
  automatic switch to newly connected keyboards
- Adapter database: known PS/2→USB adapters, converters and KVMs by VID:PID with a note
- Looks: Flat (Windows 10), IBM Model M (beige), Cherry (black), Classic (Windows 9x)
- Custom layout files, example IBM PC/XT 83: [docs/LAYOUTS.md](docs/LAYOUTS.md)
- Settings in `rkt.ini` (next to the EXE if present – portable – otherwise `%APPDATA%`)

**Mouse tab**
- Mouse drawing with L/R/M/X1/X2, wheel in four directions (including tilt wheel)
- Double click defects (worn switch: release and next press < 40 ms)
- Wheel reversals (encoder jumps against the scroll direction)
- Polling rate (Hz) from the Raw Input motion reports, trail of the raw data
- Device detection and filter as for keyboards (USB/PS/2/Bluetooth)
- Clicks only count over the test area, so the controls stay usable
- DPI measurement (*Test → Measure mouse DPI*: hold the button, move 10 cm along a ruler)
- Sensor jumps and dropouts are reported in red in the log

**Command line** (`RKT7.exe /?`): `/lang=de|en`, `/layout=CODE`, `/look=0..3`,
`/report=FILE` (report on exit, format by extension), `/kiosk`, `/guided`,
`/rollover`, `/compare A.json B.json OUT.html`.
Exit code: 0 everything tested and OK, 1 untested keys, 2 chattering/defective keys.

Ctrl+Alt+Del, Win+L and Fn cannot be captured. Fn is handled by the keyboard itself.

### Building (Linux, MinGW-w64)

```sh
make -C win7          # -> win7/build/RKT7.exe (32 bit, runs on 32/64-bit Windows)
tools/wine-test.sh        # keyboard test under Wine/Xvfb, simulated keys, screenshots
tools/wine-mouse-test.sh  # mouse tab under Wine/Xvfb
```

## Layout of the repository

```
common/   shared C89 core: scan codes, layouts, keyboard and mouse test logic
win7/     Windows 7–10 (Win32/C)
winxp/ win9x/ dos/   further eras (planned)
tools/    test scripts
layouts/  example layout files
docs/     plan, layout format, release process
```

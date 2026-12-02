# Retro Keyboard Tester – Plan

**English** | [Deutsch](PLAN.de.md)

A keyboard tester for PCs from DOS to Windows 10. Each era gets its own program
in the look of that operating system; all programs share a common core in C.

## Goals

- Check every key: the on-screen keyboard colours pressed and already tested keys.
- Show raw data: scan code set 1 (as the system sees it), converted set 2
  (what the keyboard actually sends), virtual key, device.
- Find faults: chatter, stuck keys, rollover/ghosting (number of keys held at once),
  typematic (delay/repeat rate).
- Test the LEDs (Num/Caps/Scroll).
- Detect the connection: **USB**, **PS/2** and **AT** (AT/XT protocol tests only under DOS/Win9x).
- Selectable keyboard layouts, default from the OS language. Focus on **German and English**.
- Save a report as a text file.

## Language and architecture

**C (C89 in the core, C99 in the Windows frontends)** instead of C++:

| | C | C++ |
|---|---|---|
| DOS 8088/286 (real mode) | Open Watcom / ia16-gcc, tiny .COM/.EXE | possible, but runtime/exceptions/STL too heavy |
| Win9x | Open Watcom or MinGW, no CRT problems | runtime DLL dependencies |
| Win7–10 | the Win32 API is a C API | no real advantage without a framework |
| Shared core | one source for all eras | DOS compilers hardly know modern C++ |

Win32 and DOS hardware access are C interfaces. A shared C89 core compiles
everywhere, with any compiler from Turbo C to GCC 16.

```
common/      C89, platform independent
  keycodes   key IDs (set 1 codes), set 1→set 2 table, names
  layouts    geometries (ANSI 104/101, ISO 105/102, AT 84, later XT 83)
             + label sets (US, UK, DE) in UTF-8
  kbtest     test logic: pressed/tested, chatter, rollover, typematic
win7/        Win7–10: Win32, Raw Input, low-level hook, Common Controls 6
winxp/       XP: Luna look (see option B below)
win9x/       Win95/98/ME: classic 3D look
dos/         DOS: text mode, own INT 09h handler, 8042 commands
tools/       build/test scripts (Wine, DOSBox, QEMU)
```

## Mouse tester (in all eras)

Second tab next to the keyboard. The core `common/mstest.c` is platform independent.

| Era | Input | Detection |
|---|---|---|
| Win7–10 / XP | Raw Input (mouse): buttons 1–5, wheel, tilt wheel, relative counts | USB/PS/2/Bluetooth from the device path, polling rate in Hz |
| Win9x | `WM_*BUTTON*`, `WM_MOUSEWHEEL` (98), pointer movement | driver from the registry only |
| DOS | INT 33h (mouse driver) **or** direct: PS/2 mouse via the 8042 (port 64h `D4`), serial mouse (COM1/2, Microsoft/Mouse Systems protocol) | mouse ID (`F2`: 00 standard, 03 IntelliMouse with wheel, 04 5 buttons), set/read sample rate (`F3`), resolution (`E8`) |

Tests: clicks per button, double click defects (< 40 ms), wheel reversals, polling rate,
motion trail. Later: DPI measurement ("move the mouse 10 cm along a ruler"), check angle
snapping and acceleration, detect sensor dropouts (jumps).

## The programs per era

### 1. Windows 7–10 (`win7/`) – **in progress**

- Win32/C, 32-bit EXE without runtime dependencies, runs on 32- and 64-bit Windows.
- **Raw Input** delivers the scan code, E0/E1 flags and the **device handle**. With it
  every keyboard is recognised separately and classified by its device path:
  - `ACPI#PNP0303…` and similar → **PS/2** (i8042). AT keyboards on a passive
    DIN→Mini-DIN adapter also end up here.
  - `HID#VID_xxxx&PID_yyyy…` → **USB** (with VID:PID and product name)
  - Bluetooth, Remote Desktop, virtual keyboards
- A **low-level hook** captures Win keys, Alt+Tab, Ctrl+Esc so they can be tested.
  Can be turned off.
- Sticky Keys, Filter Keys and the accessibility shortcuts (5× Shift) are disabled
  during the test and restored afterwards.
- LED test with synthetic Num/Caps/Scroll key presses (chaser).
- Look: Segoe UI, Explorer ListView, system accent colour, flat keys.
- **Cannot be captured** (system limits): Ctrl+Alt+Del, Win+L, Fn key. Fn is handled
  by the keyboard itself.

### 2. Windows XP (`winxp/`)

- Win32 with Raw Input (available since XP), Luna look via the Common Controls 6 manifest.
- Device paths as under Win7 (PS/2 and USB can be told apart).

### 3. Windows 95/98/ME (`win9x/`)

- Classic look: grey, 3D borders, MS Sans Serif, gradient title bar (98).
- No Raw Input and no low-level hook. Scan codes come from `lParam` of
  `WM_KEYDOWN`/`WM_KEYUP` (bits 16–24), Win keys via `WH_KEYBOARD`.
- Connection type: only from the registry (driver/enum branches `USB\`, `ACPI\`, `*PNP0303`).
- AT/PS/2 protocol tests (keyboard ID etc.) are not safely possible under Windows,
  because VKD virtualises port 60h. Solution: point to the DOS version
  ("Restart in MS-DOS mode"); both are on the same floppy.

### 4. DOS (`dos/`)

- Text mode 80×25, look in the style of MS-DOS Edit and Norton (blue/grey, frames).
  Runs on MDA/Hercules/CGA/EGA/VGA from the 8088 on.
- Own **INT 09h handler**, reads port 60h raw, no BIOS translation.
- **Protocol level** (AT/PS/2 via the 8042):
  - `F2` keyboard ID: AT-84 only answers with ACK, MF2/PS/2 with `AB 83`.
    This is how **AT and PS/2 are told apart**.
  - `F0` read/switch the scan code set (1/2/3), `ED` set the LEDs directly,
    `F3` set typematic, `EE` echo, `FF` reset/self test (`AA`).
  - Optional: turn off 8042 translation and show native set 2/set 3 codes.
- XT (8088/PC/XT): read port 60h via the 8255, no commands possible, layout XT 83.
- USB under DOS: only through the BIOS legacy emulation, looks like PS/2. This is
  detected heuristically and shown. An own USB stack is not planned.

## Layouts

Layout = **geometry + label set**. Selectable in a drop-down. The default follows the
active OS keyboard layout and otherwise falls back to the UI language.

| Entry | Geometry | Labels |
|---|---|---|
| Deutsch – ISO 105 (QWERTZ) | ISO 105 | DE |
| Deutsch – ISO 102 (without Win keys) | ISO 102 | DE |
| English (US) – ANSI 104 | ANSI 104 | US |
| English (US) – ANSI 101 (no Win keys) | ANSI 101 | US |
| English (UK) – ISO 105 | ISO 105 | UK |
| IBM PC/AT 84 (US) | AT 84 | US |

Keys that are not part of the selected layout (F13–F24, multimedia, Japanese
keys …) appear under "Other keys". The UI is bilingual (EN/DE) and follows the
system language.

Possible later: XT 83, Model M 122 (terminal), German AT (Cherry G80), JIS, ABNT2,
more languages (French AZERTY, Swiss …).

## Toolchain and tests

| Era | Compiler | Test |
|---|---|---|
| Win7–10 | `i686-w64-mingw32-gcc` (installed) | Wine + Xvfb (automatic), real hardware |
| XP | MinGW-w64 (built XP compatible) or Open Watcom | QEMU with an XP image |
| Win9x | **Open Watcom v2** (recommended, robust for 9x) | QEMU/86Box with Win98 |
| DOS | **Open Watcom v2** (16 bit, 8088 code) | DOSBox (installed), 86Box/PCem for AT/XT |

Open Watcom v2 covers DOS, Win9x and XP from one source and is not installed yet.

## Options and decisions

**A. Shared core vs. completely separate programs**
Recommendation: shared C89 core (codes, layouts, test logic), separate frontends per era.
New layouts and bug fixes then apply everywhere at once.

**B. XP: own program or the Win7 version with an XP skin?**
- B1: own program (as requested, maximum Luna look)
- B2 (recommended): keep the Win7 code XP compatible. The keyboard drawing detects
  the Windows version and draws Luna (XP), Aero (7) or Flat (8/10). One EXE less to
  maintain. The code already falls back to XP-capable APIs today.

**C. Win9x toolchain**
- C1 (recommended): Open Watcom v2
- C2: MinGW with subsystem 4.0 and an old msvcrt. Works, but error-prone (new CRT imports).
- C3: period correct with Visual C++ 6 in a VM

**D. DOS compiler**
- D1 (recommended): Open Watcom v2. Cross compiling under Linux, 8088 code, inline asm.
- D2: ia16-elf-gcc
- D3: Turbo C 2.01 / Borland C++ 3.1 in DOSBox (period correct, but hard to automate)

**E. Win 3.1 / NT4 / Win2000?**
Not requested. Win 3.1 would be feasible with Open Watcom (Win16). Win2000 could run the
XP version.

**F. Distribution**
GitHub releases with a ZIP (Win7–10), floppy image `.img` (DOS + Win9x, 1.44 MB) and ISO.

**G. Extensions (later)**
- Adjustable chatter threshold (currently 30 ms)
- Ghosting assistant: walks through typical combinations (WASD+Shift+Space …)
- Latency/polling measurement for USB (interval between events)
- Detection of known USB-PS/2 adapters by VID:PID
- Report as HTML

## Order

1. **Win7–10** (now): core + frontend, build with MinGW, automatic test under Wine.
2. DOS (AT/PS/2 protocol tests, the unique feature for retro hardware).
3. Win9x.
4. XP (depending on decision B).

## Comfort features – selection

Research: PassMark KeyboardTest, Aqua's KeyTest, Switch Hitter, web testers
(keyboardtest.io, mechanicalkeyboard.net …), Chatter Blocker, VIA/QMK, evtest/xev
and DOS diagnostics (PC-Doctor, AMIDiag, QA Plus, IBM Advanced Diagnostics).
Effort: S = small, M = medium, L = large. **★ = recommendation for the next round.**

**Status 2026-12:** All selected features are implemented in the Windows 7–10 version,
except #13 (8042 tests), which are only possible under DOS and come with the DOS version.
The retro looks apply to the keyboard view; the mouse view stays in the flat style.

| # | Feature | Model | Effort | Eras |
|---|---|---|---|---|
| 1 ★ | Adjustable chatter threshold (global + per key), chatter count per key in the tooltip | Chatter Blocker, keyboardtest.io | S | all |
| 2 ★ | Hold time per key and shortest keystroke (press time statistics) | PassMark, IObit | S | all |
| 3 ★ | Stuck keys: warning when a key is held > N s without a break code | DOS tools | S | all |
| 4 ★ | "Still untested" list on demand, untested keys can blink | web testers | S | all |
| 5 ★ | Rollover assistant: test patterns (WASD+Shift+Space, S–F chord, whole rows), rating 2KRO/6KRO/NKRO, ghosting hint | mechanicalkeyboard.net, Aqua | M | all |
| 6 ★ | Character column in the log (what the key types in the active OS layout, incl. Shift/AltGr) | AMIDiag, web testers | S | all |
| 7 | Detect injected keys (AutoHotkey, on-screen keyboard) and mark them instead of counting | Aqua's KeyTest | S | Win7–10/XP |
| 8 | Click sound on key press (can be turned off), PC speaker under DOS | VIA | S | all |
| 9 | Estimate the polling/scan rate (gaps between events, fast typing test) | Monsgeek, Joltfly | M | Win7–10 |
| 10 | Test modes like PC-Doctor: keys / LEDs / typematic one by one with passed/failed | PC-Doctor | M | all |
| 11 | "Report fault" button (user marks a key as defective, e.g. sticking keycap), goes into the report | IBM Diagnostics | S | all |
| 12 | Command line/batch: `RKT /REPORT=x.txt`, exit code = result | QA Plus | S | DOS, Win |
| 13 | 8042 self test (AAh) and interface test (ABh) in plain words ("Clock stuck low") | Landmark and others | S | DOS |
| 14 | Custom layout files (text format, e.g. for Model M 122, Northgate, Cherry) | Switch Hitter | M | all |
| 15 | Report also as HTML (with keyboard picture) or JSON | web testers | M | Win7–10 |
| 16 | Full screen/kiosk mode for workshop and flea market tests, "Continue with next keyboard" | own idea | S | all |
| 17 | Device change notice: new keyboard plugged in → filter and reset automatically | own idea | S | Win7–10 |
| 18 | Adapter database: known PS/2→USB and AT→PS/2 adapters by VID:PID with a note on limits (e.g. 6KRO) | own idea | S | Win7–10/XP |
| 19 | Retro themes: selectable key look (beige IBM Model M, black Cherry, modern flat) | own idea | M | Win |
| 20 | Compare mode: two reports side by side (before/after cleaning) | own idea | M | Win7–10 |

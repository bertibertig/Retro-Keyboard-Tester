# Custom layout files

**English** | [Deutsch](LAYOUTS.de.md)

Additional keyboards (IBM PC/XT, Model M 122, Northgate, terminal keyboards …)
can be described in a text file without rebuilding the program.

- **Load automatically:** put `*.txt` files into the `layouts\` folder next to `RKT7.exe`.
  They appear in the layout selection at startup. Faulty files are skipped silently.
- **Load by hand:** *File → Load layout file…* – shows the line and the reason
  of an error.
- **Command line:** `RKT7.exe /layout=us-xt83` selects a loaded layout by its code.

Example: [`layouts/xt83.txt`](../layouts/xt83.txt) (IBM PC/XT, 83 keys).

## Format

UTF-8 text, one entry per line, `#` starts a comment.

| Line | Meaning |
|---|---|
| `code us-xt83` | unique code (letters, digits, `-`, `_`; max. 31 characters). Required. Codes of the built-in layouts are reserved. |
| `name IBM PC/XT 83 (US)` | English name. Required. |
| `name_de …` | German name (otherwise same as `name`) |
| `labels at` | built-in labels for keys without their own: `us`, `uk`, `de`, `at` (default `us`) |
| `lang en-us` | language (information only) |
| `leds none` or `leds X Y` | position of the three LEDs (16 × 4 quarters), `none` = in the info line |
| `key ID X Y W H [label]` | rectangular key |
| `lkey ID X Y W H X2 Y2 W2 H2 [label]` | L-shaped key (ISO Enter): second rectangle, both share the right edge |

- **ID** is the scan code from set 1 in hex: `1E` = A, `E01C` = keypad Enter,
  `E048` = up arrow, `E11D` = Pause. The event log shows the scan codes in the
  "Set 1" column – just press the key and read it off.
- **X Y W H** in quarter keys: `4` is a normal key, `6` = 1.5 keys.
  The program works out the total size and margins.
- **Label** is optional; `\n` separates the upper (Shift) and lower label,
  e.g. `!\n1` or `Num\nLock`.

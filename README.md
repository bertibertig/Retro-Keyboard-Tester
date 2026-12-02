# Retro Keyboard Tester

Tastatur- und Maus-Tester für PCs von **DOS bis Windows 10**, mit eigenem Programm pro Ära
im Look des jeweiligen Betriebssystems. Unterstützt PS/2-, USB- und AT-Tastaturen
(AT-Protokolltests unter DOS/Win9x).

| Ära | Verzeichnis | Status |
|---|---|---|
| Windows 7–10 | [`win7/`](win7/) | **v0.1 funktionsfähig** |
| Windows XP | [`winxp/`](winxp/) | geplant |
| Windows 95/98/ME | [`win9x/`](win9x/) | geplant |
| DOS | [`dos/`](dos/) | geplant |

Plan, Optionen und Feature-Auswahl: [docs/PLAN.md](docs/PLAN.md)

## Windows 7–10 (`win7/RKT7.exe`)

- Bildschirmtastatur: weiß = ungetestet, blau = gedrückt, grün = getestet, rot = prellt
- Layouts: Deutsch ISO 105/102, English US ANSI 104/101, English UK ISO 105, IBM PC/AT 84.
  Der Standard folgt dem Tastaturlayout des Systems, umschaltbar per Dropdown.
- Oberfläche Deutsch/Englisch (folgt der Systemsprache, Umschaltknopf)
- Raw Input: jedes Ereignis mit Gerät (USB / PS/2 / Bluetooth …, inkl. VID:PID und
  Produktname), Scancode Set 1 und Set 2, Virtual-Key
- Filter auf ein einzelnes Gerät
- Win-Tasten, Alt+Tab, Strg+Esc werden abgefangen und sind testbar (abschaltbar)
- Prellen (< 30 ms zwischen Loslassen und erneutem Drücken), max. gleichzeitige
  Tasten (Rollover), Typematic-Verzögerung und -Rate
- Num/Caps/Scroll-LED-Anzeige und LED-Lauflicht-Test
- Tasten außerhalb des Layouts (F13–F24, Multimedia …) unter „Weitere Tasten“
- Bericht als Textdatei (UTF-8)

**Maus-Reiter**
- Mauszeichnung mit L/R/M/X1/X2, Rad in vier Richtungen (inkl. Neige-Rad)
- Doppelklick-Fehler (verschlissener Taster: Loslassen und erneutes Drücken < 40 ms)
- Rad-Rücksprünge (Encoder springt gegen die Drehrichtung)
- Abfragerate (Hz) aus den Raw-Input-Bewegungsmeldungen, Bewegungsspur der Rohdaten
- Geräteerkennung und Filter wie bei Tastaturen (USB/PS/2/Bluetooth)
- Klicks zählen nur über der Testfläche, die Bedienelemente bleiben nutzbar

Nicht erfassbar sind Strg+Alt+Entf, Win+L und Fn. Fn wertet die Tastatur selbst aus.

### Bauen (Linux, MinGW-w64)

```sh
make -C win7          # -> win7/build/RKT7.exe (32 Bit, läuft auf 32/64-Bit-Windows)
tools/wine-test.sh        # Tastatur-Test unter Wine/Xvfb, simulierte Tasten, Screenshots
tools/wine-mouse-test.sh  # Maus-Reiter unter Wine/Xvfb
```

## Aufbau

```
common/   gemeinsamer C89-Kern: Scancodes, Layouts, Tastatur- und Maus-Testlogik
win7/     Windows 7–10 (Win32/C)
winxp/ win9x/ dos/   weitere Ären (geplant)
tools/    Test-Skripte
docs/     Plan
```

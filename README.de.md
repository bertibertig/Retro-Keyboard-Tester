# Retro Keyboard Tester

[English](README.md) | **Deutsch**

Tastatur- und Maus-Tester für PCs von **DOS bis Windows 10**, mit eigenem Programm pro Ära
im Look des jeweiligen Betriebssystems. Unterstützt PS/2-, USB- und AT-Tastaturen
(AT-Protokolltests unter DOS/Win9x).

| Ära | Verzeichnis | Status |
|---|---|---|
| Windows 7–10 | [`win7/`](win7/) | **v0.2 funktionsfähig**, auf Windows 10 mit USB- und PS/2-Tastatur und -Maus getestet |
| Windows XP | [`winxp/`](winxp/) | geplant |
| Windows 95/98/ME | [`win9x/`](win9x/) | geplant |
| DOS | [`dos/`](dos/) | geplant |

Plan, Optionen und Feature-Auswahl: [docs/PLAN.de.md](docs/PLAN.de.md)

Download: [neuestes Release](https://github.com/bertibertig/Retro-Keyboard-Tester/releases/latest)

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
- Bericht als Text, HTML (mit Tastaturbild) oder JSON; *Datei → Berichte vergleichen*
  zeigt zwei JSON-Berichte als Vorher/Nachher-Vergleich im Browser
- **Geführter Test** (Tasten → LEDs mit Ja/Nein → Tastenwiederholung → Rollover →
  Bestanden/Nicht bestanden) und **Rollover-Test** mit sieben Mustern (3–11 Tasten),
  Bewertung NKRO/nKRO und Geistertasten
- Scanrate-Schätzung (USB-Abfragerate aus den kürzesten Abständen zwischen Meldungen)
- Pro Taste: Rechtsklick → als defekt markieren, eigene Prell-Schwelle; Haltedauer
  (kürzeste/längste), hängende Tasten (> 5 s), ungetestete Tasten blinken auf Wunsch
- Zeichen-Spalte im Protokoll (was die Taste im OS-Layout tippt), injizierte Eingaben
  (AutoHotkey, Bildschirmtastatur) werden grau angezeigt und nicht gezählt
- Klick-Ton, Werkstattmodus (Vollbild, „Nächste Tastatur“ speichert den Bericht),
  automatischer Wechsel auf neu angesteckte Tastaturen
- Adapter-Datenbank: bekannte PS/2→USB-Adapter, Konverter und KVMs per VID:PID mit Hinweis
- Aussehen: Flach (Windows 10), IBM Model M (beige), Cherry (schwarz), Klassisch (Windows 9x)
- Eigene Layout-Dateien, Beispiel IBM PC/XT 83: [docs/LAYOUTS.de.md](docs/LAYOUTS.de.md)
- Einstellungen in `rkt.ini` (neben der EXE, falls vorhanden – portabel – sonst `%APPDATA%`)

**Maus-Reiter**
- Mauszeichnung mit L/R/M/X1/X2, Rad in vier Richtungen (inkl. Neige-Rad)
- Doppelklick-Fehler (verschlissener Taster: Loslassen und erneutes Drücken < 40 ms)
- Rad-Rücksprünge (Encoder springt gegen die Drehrichtung)
- Abfragerate (Hz) aus den Raw-Input-Bewegungsmeldungen, Bewegungsspur der Rohdaten
- Geräteerkennung und Filter wie bei Tastaturen (USB/PS/2/Bluetooth)
- Klicks zählen nur über der Testfläche, die Bedienelemente bleiben nutzbar
- DPI-Messung (*Test → Maus-DPI messen*: Taste halten, 10 cm am Lineal entlang bewegen)
- Sensor-Sprünge und -Aussetzer werden rot im Protokoll gemeldet

**Kommandozeile** (`RKT7.exe /?`): `/lang=de|en`, `/layout=CODE`, `/look=0..3`,
`/report=DATEI` (Bericht beim Beenden, Format nach Endung), `/kiosk`, `/guided`,
`/rollover`, `/compare A.json B.json AUS.html`.
Exit-Code: 0 alles getestet und in Ordnung, 1 ungetestete Tasten, 2 prellende/defekte Tasten.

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
layouts/  Beispiel-Layoutdateien
docs/     Plan, Layout-Format, Release-Ablauf
```

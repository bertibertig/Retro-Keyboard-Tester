# Retro Keyboard Tester – Plan

[English](PLAN.md) | **Deutsch**

Ein Tastatur-Tester für PCs von DOS bis Windows 10. Pro Ära gibt es ein eigenes
Programm im Look des jeweiligen Betriebssystems, alle Programme teilen sich
einen gemeinsamen Kern in C.

## Ziele

- Jede Taste prüfen: Bildschirmtastatur färbt gedrückte und schon getestete Tasten ein.
- Rohdaten anzeigen: Scancode Set 1 (wie das System ihn sieht), umgerechnet Set 2
  (was die Tastatur tatsächlich sendet), Virtual-Key, Gerät.
- Fehler finden: Prellen (Chatter), „hängende“ Tasten, Rollover/Ghosting
  (Anzahl gleichzeitig gehaltener Tasten), Typematic (Verzögerung/Wiederholrate).
- LEDs testen (Num/Caps/Scroll).
- Anschlussart erkennen: **USB**, **PS/2** und **AT** (AT/XT-Protokolltests nur unter DOS/Win9x).
- Tastaturlayouts wählbar, Standard nach OS-Sprache. Schwerpunkt **Deutsch und Englisch**.
- Bericht als Textdatei speichern.

## Sprache und Architektur

**C (C89 im Kern, C99 in den Windows-Frontends)** statt C++:

| | C | C++ |
|---|---|---|
| DOS 8088/286 (Real Mode) | Open Watcom / ia16-gcc, winzige .COM/.EXE | möglich, aber Laufzeit/Exceptions/STL zu schwer |
| Win9x | Open Watcom oder MinGW, keine CRT-Probleme | Runtime-DLL-Abhängigkeiten |
| Win7–10 | Win32-API ist eine C-API | kein echter Vorteil ohne Framework |
| Gemeinsamer Kern | eine Quelle für alle Ären | DOS-Compiler kennen kaum modernes C++ |

Win32 und DOS-Hardwarezugriff sind C-Schnittstellen. Ein gemeinsamer C89-Kern
lässt sich überall übersetzen, mit jedem Compiler von Turbo C bis GCC 16.

```
common/      C89, plattformunabhängig
  keycodes   Key-IDs (Set-1-Codes), Set-1→Set-2-Tabelle, Namen
  layouts    Geometrien (ANSI 104/101, ISO 105/102, AT 84, später XT 83)
             + Beschriftungssätze (US, UK, DE) in UTF-8
  kbtest     Testlogik: gedrückt/getestet, Prellen, Rollover, Typematic
win7/        Win7–10: Win32, Raw Input, Low-Level-Hook, Common Controls 6
winxp/       XP: Luna-Look (siehe Option B unten)
win9x/       Win95/98/ME: klassischer 3D-Look
dos/         DOS: Textmodus, eigener INT-09h-Handler, 8042-Befehle
tools/       Build-/Testskripte (Wine, DOSBox, QEMU)
```

## Maus-Tester (in allen Ären)

Zweiter Reiter neben der Tastatur. Der Kern `common/mstest.c` ist plattformunabhängig.

| Ära | Eingabe | Erkennung |
|---|---|---|
| Win7–10 / XP | Raw Input (Maus): Tasten 1–5, Rad, Neige-Rad, relative Counts | USB/PS/2/Bluetooth über den Gerätepfad, Abfragerate in Hz |
| Win9x | `WM_*BUTTON*`, `WM_MOUSEWHEEL` (98), Zeigerbewegung | nur Treiber aus der Registry |
| DOS | INT 33h (Maustreiber) **oder** direkt: PS/2-Maus über 8042 (Port 64h `D4`), serielle Maus (COM1/2, Microsoft/Mouse-Systems-Protokoll) | Maus-ID (`F2`: 00 Standard, 03 IntelliMouse mit Rad, 04 5-Tasten), Sample-Rate setzen/lesen (`F3`), Auflösung (`E8`) |

Tests: Klicks pro Taste, Doppelklick-Fehler (< 40 ms), Rad-Rücksprünge, Abfragerate,
Bewegungsspur. Später: DPI-Messung („Maus 10 cm am Lineal entlang“), Winkelkorrektur und
Beschleunigung prüfen, Sensor-Aussetzer (Sprünge) erkennen.

## Die Programme pro Ära

### 1. Windows 7–10 (`win7/`) – **in Arbeit**

- Win32/C, 32-Bit-EXE ohne Laufzeitabhängigkeiten, läuft auf 32- und 64-Bit-Windows.
- **Raw Input** liefert Scancode, E0/E1-Flags und den **Geräte-Handle**. Darüber
  wird jede Tastatur einzeln erkannt und über ihren Gerätepfad klassifiziert:
  - `ACPI#PNP0303…` u. ä. → **PS/2** (i8042). Hier landen auch AT-Tastaturen
    am passiven DIN→Mini-DIN-Adapter.
  - `HID#VID_xxxx&PID_yyyy…` → **USB** (mit VID:PID und Produktname)
  - Bluetooth, Remotedesktop, virtuelle Tastaturen
- **Low-Level-Hook** fängt Win-Tasten, Alt+Tab, Strg+Esc ab, damit sie testbar sind.
  Lässt sich abschalten.
- Einrastfunktion, Filtertasten und Statusanzeige-Tastenkürzel (5× Shift) werden während
  des Tests deaktiviert und danach wiederhergestellt.
- LED-Test über synthetische Num-/Caps-/Scroll-Tastendrücke (Lauflicht).
- Look: Segoe UI, Explorer-ListView, Akzentfarbe des Systems, flache Tasten.
- **Nicht erfassbar** (Systemgrenzen): Strg+Alt+Entf, Win+L, Fn-Taste. Fn wertet die
  Tastatur selbst aus.

### 2. Windows XP (`winxp/`)

- Win32 mit Raw Input (ab XP vorhanden), Luna-Look über das Common-Controls-6-Manifest.
- Gerätepfade wie unter Win7 (PS/2 vs. USB unterscheidbar).

### 3. Windows 95/98/ME (`win9x/`)

- Klassischer Look: grau, 3D-Rahmen, MS Sans Serif, Farbverlauf in der Titelleiste (98).
- Kein Raw Input und kein Low-Level-Hook. Scancodes kommen aus `lParam` von
  `WM_KEYDOWN`/`WM_KEYUP` (Bits 16–24), Win-Tasten über `WH_KEYBOARD`.
- Anschlussart: nur über Registry (Treiber/Enum-Zweige `USB\`, `ACPI\`, `*PNP0303`).
- AT-/PS/2-Protokolltests (Keyboard-ID usw.) sind unter Windows nicht sicher
  möglich, weil VKD den Port 60h virtualisiert. Lösung: Verweis auf die DOS-Version
  („Im MS-DOS-Modus neu starten“), beide liegen auf derselben Diskette.

### 4. DOS (`dos/`)

- Textmodus 80×25, Look im Stil von MS-DOS-Edit und Norton (blau/grau, Rahmen).
  Läuft auf MDA/Hercules/CGA/EGA/VGA ab 8088.
- Eigener **INT-09h-Handler**, liest Port 60h roh, keine BIOS-Übersetzung.
- **Protokoll-Ebene** (AT/PS/2 über den 8042):
  - `F2` Keyboard-ID: AT-84 antwortet nur mit ACK, MF2/PS/2 mit `AB 83`.
    So werden **AT und PS/2 unterschieden**.
  - `F0` Scancode-Set lesen/umschalten (1/2/3), `ED` LEDs direkt setzen,
    `F3` Typematic einstellen, `EE` Echo, `FF` Reset/Selbsttest (`AA`).
  - Optional: 8042-Übersetzung abschalten und native Set-2/Set-3-Codes zeigen.
- XT (8088/PC/XT): Port 60h über den 8255 lesen, keine Befehle möglich, Layout XT 83.
- USB unter DOS: nur über die BIOS-Legacy-Emulation, sieht aus wie PS/2. Das wird
  heuristisch erkannt und angezeigt. Ein eigener USB-Stack ist nicht geplant.

## Layouts

Layout = **Geometrie + Beschriftungssatz**. Auswählbar per Dropdown. Der Standard
richtet sich nach dem aktiven Tastaturlayout des OS und fällt sonst auf die
UI-Sprache zurück.

| Eintrag | Geometrie | Beschriftung |
|---|---|---|
| Deutsch – ISO 105 (QWERTZ) | ISO 105 | DE |
| Deutsch – ISO 102 (ohne Win-Tasten) | ISO 102 | DE |
| English (US) – ANSI 104 | ANSI 104 | US |
| English (US) – ANSI 101 (no Win keys) | ANSI 101 | US |
| English (UK) – ISO 105 | ISO 105 | UK |
| IBM PC/AT 84 (US) | AT 84 | US |

Tasten, die nicht im gewählten Layout vorkommen (F13–F24, Multimedia, japanische
Tasten …), erscheinen unter „Weitere Tasten“. Die Programmoberfläche ist zweisprachig
(DE/EN) und folgt der Systemsprache.

Später möglich: XT 83, Model M 122 (Terminal), DE AT (Cherry G80), JIS, ABNT2,
weitere Sprachen (FR AZERTY, CH …).

## Toolchain und Tests

| Ära | Compiler | Test |
|---|---|---|
| Win7–10 | `i686-w64-mingw32-gcc` (vorhanden) | Wine + Xvfb (automatisch), echte Hardware |
| XP | MinGW-w64 (XP-kompatibel gebaut) oder Open Watcom | QEMU mit XP-Image |
| Win9x | **Open Watcom v2** (empfohlen, robust für 9x) | QEMU/86Box mit Win98 |
| DOS | **Open Watcom v2** (16-Bit, 8088-Code) | DOSBox (vorhanden), 86Box/PCem für AT/XT |

Open Watcom v2 deckt DOS, Win9x und XP aus einer Hand ab und ist noch nicht installiert.

## Optionen und Entscheidungen

**A. Gemeinsamer Kern vs. völlig getrennte Programme**
Empfehlung: gemeinsamer C89-Kern (Codes, Layouts, Testlogik), getrennte Frontends pro Ära.
Neue Layouts oder Fehlerkorrekturen gelten so sofort überall.

**B. XP: eigenes Programm oder die Win7-Version mit XP-Skin?**
- B1: eigenes Programm (wie angefragt, maximaler Luna-Look)
- B2 (Empfehlung): Win7-Code XP-tauglich halten. Die Tastatur-Zeichnung erkennt
  die Windows-Version und zeichnet Luna (XP), Aero (7) oder Flat (8/10). Das ist eine
  EXE weniger zu pflegen. Der Code fällt heute schon auf XP-fähige APIs zurück.

**C. Win9x-Toolchain**
- C1 (Empfehlung): Open Watcom v2
- C2: MinGW mit Subsystem 4.0 und alter msvcrt. Geht, ist aber fehleranfällig (neue CRT-Importe).
- C3: periodentreu mit Visual C++ 6 in einer VM

**D. DOS-Compiler**
- D1 (Empfehlung): Open Watcom v2. Kreuzkompilierung unter Linux, 8088-Code, Inline-Asm.
- D2: ia16-elf-gcc
- D3: Turbo C 2.01 / Borland C++ 3.1 in DOSBox (periodentreu, aber schlecht automatisierbar)

**E. Win 3.1 / NT4 / Win2000?**
Nicht angefragt. Win 3.1 wäre mit Open Watcom (Win16) machbar. Win2000 könnte über die
XP-Version laufen.

**F. Verteilung**
GitHub-Releases mit ZIP (Win7–10), Diskettenimage `.img` (DOS + Win9x, 1,44 MB) und ISO.

**G. Erweiterungen (später)**
- Einstellbare Prell-Schwelle (aktuell 30 ms)
- Ghosting-Assistent: führt durch typische Kombinationen (WASD+Shift+Space …)
- Latenz-/Polling-Messung für USB (Intervall zwischen Ereignissen)
- Erkennung bekannter USB-PS/2-Adapter anhand von VID:PID
- Bericht als HTML

## Reihenfolge

1. **Win7–10** (jetzt): Kern + Frontend, Build mit MinGW, automatischer Test unter Wine.
2. DOS (Protokolltests AT/PS/2, das Alleinstellungsmerkmal für Retro-Hardware).
3. Win9x.
4. XP (je nach Entscheidung B).

## Komfortfunktionen – Auswahl

Recherche: PassMark KeyboardTest, Aqua's KeyTest, Switch Hitter, Web-Tester
(keyboardtest.io, mechanicalkeyboard.net …), Chatter-Blocker, VIA/QMK, evtest/xev
sowie DOS-Diagnosen (PC-Doctor, AMIDiag, QA Plus, IBM Advanced Diagnostics).
Aufwand: S = klein, M = mittel, L = groß. **★ = Empfehlung für die nächste Runde.**

**Stand 2026-12:** Alle ausgewählten Funktionen sind in der Windows-7–10-Version umgesetzt,
außer #13 (8042-Tests), die nur unter DOS möglich sind und mit der DOS-Version kommen.
Die Retro-Looks gelten für die Tastaturansicht; die Mausansicht bleibt im flachen Stil.

| # | Funktion | Vorbild | Aufwand | Ären |
|---|---|---|---|---|
| 1 ★ | Prell-Schwelle einstellbar (global + pro Taste), Prell-Zähler pro Taste im Tooltip | Chatter Blocker, keyboardtest.io | S | alle |
| 2 ★ | Haltedauer pro Taste und kürzester Anschlag (Drückzeit-Statistik) | PassMark, IObit | S | alle |
| 3 ★ | Hängende Tasten: Warnung, wenn eine Taste > N s ohne Break gehalten wird | DOS-Tools | S | alle |
| 4 ★ | Liste „noch ungetestet“ einblendbar, ungetestete Tasten blinken auf Wunsch | Web-Tester | S | alle |
| 5 ★ | Rollover-Assistent: Testmuster (WASD+Shift+Space, Note S–F, ganze Reihen), Bewertung 2KRO/6KRO/NKRO, Ghosting-Hinweis | mechanicalkeyboard.net, Aqua | M | alle |
| 6 ★ | Zeichen-Spalte im Log (was die Taste im aktiven OS-Layout tippt, inkl. Shift/AltGr) | AMIDiag, Web-Tester | S | alle |
| 7 | Injizierte Tasten (AutoHotkey, Bildschirmtastatur) erkennen und markieren statt mitzählen | Aqua's KeyTest | S | Win7–10/XP |
| 8 | Klick-Ton bei Tastendruck (abschaltbar), PC-Speaker unter DOS | VIA | S | alle |
| 9 | Polling-/Scanrate schätzen (Abstände zwischen Ereignissen, Schnelltipp-Test) | Monsgeek, Joltfly | M | Win7–10 |
| 10 | Testmodi wie PC-Doctor: Tasten / LEDs / Typematic einzeln mit Bestanden/Fehlgeschlagen | PC-Doctor | M | alle |
| 11 | „Fehler melden“-Knopf (Nutzer markiert Taste als defekt, z. B. Kappe klemmt), landet im Bericht | IBM Diagnostics | S | alle |
| 12 | Kommandozeile/Batch: `RKT /REPORT=x.txt`, Exit-Code = Ergebnis | QA Plus | S | DOS, Win |
| 13 | 8042-Selbsttest (AAh) und Interface-Test (ABh) mit Klartext („Clock stuck low“) | Landmark-Umfeld | S | DOS |
| 14 | Eigene Layout-Dateien (Textformat, z. B. für Model M 122, Northgate, Cherry) | Switch Hitter | M | alle |
| 15 | Bericht zusätzlich als HTML (mit Tastaturbild) bzw. JSON | Web-Tester | M | Win7–10 |
| 16 | Vollbild-/Kiosk-Modus für Werkstatt- und Flohmarkttests, „Weiter mit nächster Tastatur“ | eigene Idee | S | alle |
| 17 | Gerätewechsel-Hinweis: neue Tastatur angesteckt → automatisch filtern und zurücksetzen | eigene Idee | S | Win7–10 |
| 18 | Adapter-Datenbank: bekannte PS/2→USB- und AT→PS/2-Adapter per VID:PID mit Hinweis auf Einschränkungen (z. B. 6KRO) | eigene Idee | S | Win7–10/XP |
| 19 | Retro-Themes: Tasten-Look wählbar (beige IBM Model M, schwarze Cherry, moderne Flat) | eigene Idee | M | Win |
| 20 | Vergleichsmodus: zwei Berichte nebeneinander (vorher/nachher Reinigung) | eigene Idee | M | Win7–10 |

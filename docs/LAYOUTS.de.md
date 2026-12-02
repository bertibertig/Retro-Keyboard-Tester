# Eigene Layout-Dateien

[English](LAYOUTS.md) | **Deutsch**

Zusätzliche Tastaturen (IBM PC/XT, Model M 122, Northgate, Terminal-Tastaturen …)
lassen sich als Textdatei beschreiben, ohne das Programm neu zu bauen.

- **Automatisch laden:** Dateien `*.txt` in den Ordner `layouts\` neben `RKT7.exe`
  legen. Sie erscheinen beim Start in der Layout-Auswahl. Fehlerhafte Dateien werden
  dort stillschweigend übersprungen.
- **Von Hand laden:** *Datei → Layout-Datei laden…* – zeigt bei Fehlern die Zeile
  und den Grund an.
- **Kommandozeile:** `RKT7.exe /layout=us-xt83` wählt ein geladenes Layout per Code.

Beispiel: [`layouts/xt83.txt`](../layouts/xt83.txt) (IBM PC/XT, 83 Tasten).

## Format

UTF-8-Text, eine Angabe pro Zeile, `#` leitet einen Kommentar ein.

| Zeile | Bedeutung |
|---|---|
| `code us-xt83` | eindeutiger Code (Buchstaben, Ziffern, `-`, `_`; max. 31 Zeichen). Pflicht. Codes der eingebauten Layouts sind gesperrt. |
| `name IBM PC/XT 83 (US)` | englischer Name. Pflicht. |
| `name_de …` | deutscher Name (sonst wie `name`) |
| `labels at` | eingebaute Beschriftung für Tasten ohne eigene: `us`, `uk`, `de`, `at` (Standard `us`) |
| `lang en-us` | Sprache (nur Information) |
| `leds none` oder `leds X Y` | Position der drei LEDs (16 × 4 Viertel), `none` = in der Infozeile |
| `key ID X Y W H [Beschriftung]` | rechteckige Taste |
| `lkey ID X Y W H X2 Y2 W2 H2 [Beschriftung]` | L-förmige Taste (ISO-Enter): zweites Rechteck, beide teilen die rechte Kante |

- **ID** ist der Scancode aus Set 1 in hex: `1E` = A, `E01C` = Enter im Ziffernblock,
  `E048` = Pfeil hoch, `E11D` = Pause. Die Scancodes zeigt das Ereignisprotokoll in der
  Spalte „Set 1“ an – einfach die Taste drücken und ablesen.
- **X Y W H** in Viertel-Tasten: `4` ist eine normale Taste, `6` = 1,5 Tasten.
  Gesamtgröße und Ränder berechnet das Programm.
- **Beschriftung** ist optional; `\n` trennt obere (Shift) und untere Beschriftung,
  z. B. `!\n1` oder `Num\nLock`.

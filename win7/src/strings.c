/* strings.c - UI strings, English and German */
#include "app.h"

int g_lang_de = 0;

static const WCHAR *const tbl[S_COUNT][2] = {
    /* S_APPTITLE */      { L"Retro Keyboard Tester", L"Retro Keyboard Tester" },
    /* S_LAYOUT */        { L"Layout:", L"Layout:" },
    /* S_DEVICE */        { L"Device:", L"Gerät:" },
    /* S_ALLDEV */        { L"All keyboards (%d)", L"Alle Tastaturen (%d)" },
    /* S_CAPTURE */       { L"Capture system keys", L"Systemtasten abfangen" },
    /* S_LEDTEST */       { L"LED test", L"LED-Test" },
    /* S_RESET */         { L"Reset", L"Zurücksetzen" },
    /* S_REPORT */        { L"Save report…", L"Bericht speichern…" },
    /* S_LANGBTN */       { L"Deutsch", L"English" },
    /* S_COL_TIME */      { L"Time", L"Zeit" },
    /* S_COL_DEV */       { L"Device", L"Gerät" },
    /* S_COL_EVENT */     { L"Event", L"Ereignis" },
    /* S_COL_SET1 */      { L"Set 1", L"Set 1" },
    /* S_COL_SET2 */      { L"Set 2", L"Set 2" },
    /* S_COL_VK */        { L"VK", L"VK" },
    /* S_COL_KEY */       { L"Key", L"Taste" },
    /* S_EV_DOWN */       { L"down", L"gedrückt" },
    /* S_EV_UP */         { L"up", L"losgelassen" },
    /* S_EV_REPEAT */     { L"repeat ×%lu", L"Wiederholung ×%lu" },
    /* S_EV_CHATTER */    { L"CHATTER (%lu ms after release)", L"PRELLT (%lu ms nach Loslassen)" },
    /* S_EV_STRAY */      { L"up without down", L"losgelassen ohne Drücken" },
    /* S_TESTED */        { L"Tested: %d / %d", L"Getestet: %d / %d" },
    /* S_HELD */          { L"Held: %d", L"Gedrückt: %d" },
    /* S_MAXHELD */       { L"Max. simultaneous: %d", L"Max. gleichzeitig: %d" },
    /* S_CHATTER */       { L"Chatter: %d", L"Prellen: %d" },
    /* S_HELDKEYS */      { L"Held keys: ", L"Gehalten: " },
    /* S_TYPEMATIC */     { L"Typematic (%s): delay %lu ms, %lu.%lu/s",
                            L"Typematic (%s): Verzögerung %lu ms, %lu,%lu/s" },
    /* S_EXTRA */         { L"Other keys:", L"Weitere Tasten:" },
    /* S_LEG_UNTESTED */  { L"untested", L"ungetestet" },
    /* S_LEG_HELD */      { L"held", L"gedrückt" },
    /* S_LEG_TESTED */    { L"tested", L"getestet" },
    /* S_LEG_CHATTER */   { L"chatter", L"prellt" },
    /* S_STATUS_ACTIVE */ { L"All keys are captured while this window is active. Not capturable: Ctrl+Alt+Del, Win+L, Fn.",
                            L"Alle Tasten werden erfasst, solange dieses Fenster aktiv ist. Nicht erfassbar: Strg+Alt+Entf, Win+L, Fn." },
    /* S_STATUS_INACTIVE */{ L"Window inactive – keystrokes are not captured. Click here to continue.",
                            L"Fenster inaktiv – Eingaben werden nicht erfasst. Zum Fortsetzen hier klicken." },
    /* S_STATUS_LED */    { L"LED test running – watch Num, Caps and Scroll Lock on the keyboard …",
                            L"LED-Test läuft – Num-, Caps- und Scroll-Lock auf der Tastatur beobachten …" },
    /* S_DEV_UNKNOWN */   { L"Unknown", L"Unbekannt" },
    /* S_DEV_USB */       { L"USB", L"USB" },
    /* S_DEV_PS2 */       { L"PS/2", L"PS/2" },
    /* S_DEV_BT */        { L"Bluetooth", L"Bluetooth" },
    /* S_DEV_HID */       { L"HID", L"HID" },
    /* S_DEV_RDP */       { L"Remote", L"Remote" },
    /* S_DEV_VIRTUAL */   { L"Virtual", L"Virtuell" },
    /* S_DEV_INJECTED */  { L"injected", L"injiziert" },
    /* S_PS2_NAME */      { L"PS/2 or AT keyboard (i8042)", L"PS/2- oder AT-Tastatur (i8042)" },
    /* S_VIA_HOOK */      { L" (hook)", L" (Hook)" },
    /* S_REPORT_SAVED */  { L"Report saved: %s", L"Bericht gespeichert: %s" },
    /* S_REPORT_FAILED */ { L"Could not save the report.", L"Der Bericht konnte nicht gespeichert werden." },
    /* S_REPORT_FILTER */ { L"Text report (*.txt)\0*.txt\0HTML report with keyboard picture (*.html)\0*.html\0JSON (for comparing, *.json)\0*.json\0",
                            L"Textbericht (*.txt)\0*.txt\0HTML-Bericht mit Tastaturbild (*.html)\0*.html\0JSON (zum Vergleichen, *.json)\0*.json\0" },
    /* S_RPT_TITLE */     { L"Retro Keyboard Tester – Report", L"Retro Keyboard Tester – Bericht" },
    /* S_RPT_DATE */      { L"Date", L"Datum" },
    /* S_RPT_OS */        { L"Operating system", L"Betriebssystem" },
    /* S_RPT_LAYOUT */    { L"Layout", L"Layout" },
    /* S_RPT_DEVICES */   { L"Devices", L"Geräte" },
    /* S_RPT_SUMMARY */   { L"Summary", L"Zusammenfassung" },
    /* S_RPT_UNTESTED */  { L"Untested keys", L"Ungetestete Tasten" },
    /* S_RPT_CHATTERKEYS */{ L"Keys with chatter", L"Prellende Tasten" },
    /* S_RPT_LOG */       { L"Event log (oldest first)", L"Ereignisprotokoll (älteste zuerst)" },
    /* S_RPT_NONE */      { L"none", L"keine" },
    /* S_TAB_KBD */       { L"Keyboard", L"Tastatur" },
    /* S_TAB_MOUSE */     { L"Mouse", L"Maus" },
    /* S_ALLMICE */       { L"All mice (%d)", L"Alle Mäuse (%d)" },
    /* S_MOUSE */         { L"Mouse", L"Maus" },
    /* S_MB_LEFT */       { L"Left button", L"Linke Taste" },
    /* S_MB_RIGHT */      { L"Right button", L"Rechte Taste" },
    /* S_MB_MIDDLE */     { L"Middle button", L"Mittlere Taste" },
    /* S_MB_X1 */         { L"Back (X1)", L"Zurück (X1)" },
    /* S_MB_X2 */         { L"Forward (X2)", L"Vorwärts (X2)" },
    /* S_MW_UP */         { L"Wheel up", L"Rad hoch" },
    /* S_MW_DOWN */       { L"Wheel down", L"Rad runter" },
    /* S_MW_LEFT */       { L"Wheel left", L"Rad links" },
    /* S_MW_RIGHT */      { L"Wheel right", L"Rad rechts" },
    /* S_EV_WHEEL */      { L"wheel ×%lu", L"Rad ×%lu" },
    /* S_EV_REVERSAL */   { L"WHEEL REVERSAL (jumped back)", L"RAD-RÜCKSPRUNG (springt zurück)" },
    /* S_EV_DCLICK */     { L"DOUBLE CLICK DEFECT (%lu ms after release)", L"DOPPELKLICK-FEHLER (%lu ms nach Loslassen)" },
    /* S_M_CLICKS */      { L"Clicks:", L"Klicks:" },
    /* S_M_CHATTER */     { L"Double click defects: %d", L"Doppelklick-Fehler: %d" },
    /* S_M_WHEEL */       { L"Wheel: ↑ %lu  ↓ %lu  ← %lu  → %lu", L"Rad: ↑ %lu  ↓ %lu  ← %lu  → %lu" },
    /* S_M_REVERSALS */   { L"Wheel reversals: %lu", L"Rad-Rücksprünge: %lu" },
    /* S_M_RATE */        { L"Polling rate (while moving): %u Hz, max. %u Hz", L"Abfragerate (bei Bewegung): %u Hz, max. %u Hz" },
    /* S_M_MOVE */        { L"Movement: X %ld, Y %ld counts, distance %lu", L"Bewegung: X %ld, Y %ld Counts, Strecke %lu" },
    /* S_M_HINT */        { L"Clicks and wheel count while the pointer is over this area. Circle the mouse quickly to measure the polling rate.",
                            L"Klicks und Rad zählen, solange der Zeiger über dieser Fläche ist. Maus zügig kreisen lassen, um die Abfragerate zu messen." },
    /* S_M_TRAIL */       { L"Movement (raw counts)", L"Bewegung (Rohdaten)" },
    /* S_MENU_FILE */     { L"&File", L"&Datei" },
    /* S_MENU_SAVE */     { L"&Save report…", L"Bericht &speichern…" },
    /* S_MENU_EXIT */     { L"E&xit", L"&Beenden" },
    /* S_MENU_VIEW */     { L"&View", L"&Ansicht" },
    /* S_MENU_KIOSK */    { L"&Full screen / workshop mode", L"&Vollbild / Werkstattmodus" },
    /* S_MENU_BLINK */    { L"&Blink untested keys", L"Ungetestete Tasten &blinken" },
    /* S_MENU_SOUND */    { L"&Click sound", L"&Klick-Ton" },
    /* S_MENU_LANG */     { L"&Language", L"&Sprache" },
    /* S_MENU_TEST */     { L"&Test", L"&Test" },
    /* S_MENU_THRESH */   { L"&Chatter threshold", L"&Prell-Schwelle" },
    /* S_MENU_AUTODEV */  { L"Switch to &newly connected device", L"Bei &neuem Gerät automatisch wechseln" },
    /* S_MENU_HELP */     { L"&Help", L"&Hilfe" },
    /* S_MENU_ABOUT */    { L"&About…", L"Ü&ber…" },
    /* S_ABOUT_TEXT */    { L"Retro Keyboard Tester %s\nKeyboard and mouse tester for Windows 7–10\n\nhttps://github.com/bertibertig/Retro-Keyboard-Tester\n\nRight-click a key for details, to mark it defective or to set its own chatter threshold.",
                            L"Retro Keyboard Tester %s\nTastatur- und Maus-Tester für Windows 7–10\n\nhttps://github.com/bertibertig/Retro-Keyboard-Tester\n\nRechtsklick auf eine Taste: Details, als defekt markieren, eigene Prell-Schwelle." },
    /* S_KEY_INFO */      { L"%s: pressed %u×, last %lu ms, shortest %lu ms, longest %lu ms, chatter %u× (threshold %lu ms)",
                            L"%s: %u× gedrückt, zuletzt %lu ms gehalten, kürzester %lu ms, längster %lu ms, Prellen %u× (Schwelle %lu ms)" },
    /* S_KEY_DEFECT */    { L"Mark as &defective", L"Als &defekt markieren" },
    /* S_KEY_THRESH */    { L"Chatter &threshold for this key", L"Prell-&Schwelle für diese Taste" },
    /* S_THRESH_GLOBAL */ { L"Global (%lu ms)", L"Global (%lu ms)" },
    /* S_HUNG */          { L"Stuck? %s held for %lu s", L"Hängt? %s seit %lu s gedrückt" },
    /* S_DEFECTS */       { L"Defective: %d", L"Defekt: %d" },
    /* S_LEG_DEFECT */    { L"defective", L"defekt" },
    /* S_EV_INJECTED */   { L"injected (ignored)", L"injiziert (ignoriert)" },
    /* S_COL_CHAR */      { L"Char", L"Zeichen" },
    /* S_NEWDEV */        { L"New device: %s – test reset", L"Neues Gerät: %s – Test zurückgesetzt" },
    /* S_NEXT */          { L"Next keyboard", L"Nächste Tastatur" },
    /* S_EXITKIOSK */     { L"Exit full screen", L"Vollbild beenden" },
    /* S_KIOSK_SAVED */   { L"Report saved: %s – ready for the next keyboard", L"Bericht gespeichert: %s – bereit für die nächste Tastatur" },
    /* S_RPT_DEFECTS */   { L"Keys marked defective", L"Als defekt markierte Tasten" },
    /* S_RPT_HOLD */      { L"Press durations (shortest / longest)", L"Haltedauer (kürzeste / längste)" },
    /* S_MENU_LANG_AUTO */{ L"&Automatic (system)", L"&Automatisch (System)" },
    /* S_MOUSE_INFO */    { L"Right-click a key for details", L"Rechtsklick auf eine Taste für Details" },
    /* S_MENU_GUIDED */   { L"&Guided test", L"&Geführter Test" },
    /* S_MENU_ROLLOVER */ { L"&Rollover test", L"&Rollover-Test" },
    /* S_MENU_COMPARE */  { L"&Compare reports…", L"Berichte &vergleichen…" },
    /* S_USAGE */         { L"RKT7.exe [options]\n\n"
                            L"/lang=de|en\tuser interface language\n"
                            L"/layout=CODE\tkeyboard layout: %s\n"
                            L"/report=FILE\tsave the report on exit (.txt, .html or .json)\n"
                            L"/look=0..3\tflat, IBM Model M, Cherry black, classic\n"
                            L"/kiosk\t\tstart in workshop mode\n"
                            L"/guided\t\tstart the guided test\n"
                            L"/rollover\tstart the rollover test\n"
                            L"/compare A.json B.json OUT.html\n\t\tcompare two reports and exit\n\n"
                            L"Exit code: 0 all keys tested and fine, 1 untested keys, 2 chatter or defective keys, 3 bad arguments.",
                            L"RKT7.exe [Optionen]\n\n"
                            L"/lang=de|en\tSprache der Oberfläche\n"
                            L"/layout=CODE\tTastaturlayout: %s\n"
                            L"/report=DATEI\tBericht beim Beenden speichern (.txt, .html oder .json)\n"
                            L"/look=0..3\tflach, IBM Model M, Cherry schwarz, klassisch\n"
                            L"/kiosk\t\tim Werkstattmodus starten\n"
                            L"/guided\t\tgeführten Test starten\n"
                            L"/rollover\tRollover-Test starten\n"
                            L"/compare A.json B.json AUS.html\n\t\tzwei Berichte vergleichen und beenden\n\n"
                            L"Exitcode: 0 alle Tasten getestet und in Ordnung, 1 ungetestete Tasten, 2 prellende oder defekte Tasten, 3 falsche Argumente." },
    /* S_MENU_DPI */      { L"Measure mouse &DPI", L"Maus-&DPI messen" },
    /* S_DPI_ARMED */     { L"DPI measurement: put a ruler next to the mouse, press and hold the left button over this area, move the mouse exactly %d cm in a straight line, then release.",
                            L"DPI-Messung: Lineal neben die Maus legen, linke Taste über dieser Fläche gedrückt halten, die Maus genau %d cm geradeaus bewegen, dann loslassen." },
    /* S_DPI_RUNNING */   { L"Measuring … %ld counts so far – release the button after %d cm.",
                            L"Messung läuft … bisher %ld Counts – Taste nach %d cm loslassen." },
    /* S_DPI_RESULT */    { L"Mouse resolution ≈ %u DPI (%lu counts over %d cm)",
                            L"Mausauflösung ≈ %u DPI (%lu Counts auf %d cm)" },
    /* S_EV_JUMP */       { L"SENSOR JUMP (%lu counts in one report)", L"SENSOR-SPRUNG (%lu Counts in einem Bericht)" },
    /* S_EV_DROPOUT */    { L"SENSOR DROPOUT (no data for %lu ms while moving)", L"SENSOR-AUSSETZER (%lu ms keine Daten während der Bewegung)" },
    /* S_EV_DPI */        { L"DPI measurement: ≈ %lu DPI", L"DPI-Messung: ≈ %lu DPI" },
    /* S_M_SENSOR */      { L"Sensor", L"Sensor" },
    /* S_M_SENSORSTAT */  { L"Sensor jumps: %lu, dropouts: %lu", L"Sensor-Sprünge: %lu, Aussetzer: %lu" },
    /* S_MENU_LOOK */     { L"&Look", L"&Aussehen" },
    /* S_MENU_LOADLAYOUT */{ L"&Load layout file…", L"Layout-Datei &laden…" },
    /* S_LAYOUT_FILTER */ { L"Layout files (*.txt)\0*.txt\0All files\0*.*\0", L"Layout-Dateien (*.txt)\0*.txt\0Alle Dateien\0*.*\0" },
    /* S_LAYOUT_READFAIL */{ L"The file could not be read.", L"Die Datei konnte nicht gelesen werden." },
    /* S_LAYOUT_CODEUSED */{ L"The code of this layout belongs to a built-in layout; please choose another \"code\".",
                            L"Der Code dieses Layouts gehört zu einem eingebauten Layout; bitte einen anderen \"code\" wählen." },
};

const WCHAR *S(int id)
{
    if (id < 0 || id >= S_COUNT) return L"";
    return tbl[id][g_lang_de ? 1 : 0];
}

void utf8_to_w(const char *s, WCHAR *buf, int n)
{
    if (n <= 0) return;
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, buf, n)) buf[0] = 0;
    buf[n - 1] = 0;
}

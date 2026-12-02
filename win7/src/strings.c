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
    /* S_REPORT_FILTER */ { L"Text files (*.txt)\0*.txt\0All files\0*.*\0",
                            L"Textdateien (*.txt)\0*.txt\0Alle Dateien\0*.*\0" },
    /* S_RPT_TITLE */     { L"Retro Keyboard Tester – Report", L"Retro Keyboard Tester – Bericht" },
    /* S_RPT_DATE */      { L"Date", L"Datum" },
    /* S_RPT_OS */        { L"Operating system", L"Betriebssystem" },
    /* S_RPT_LAYOUT */    { L"Layout", L"Layout" },
    /* S_RPT_DEVICES */   { L"Keyboards", L"Tastaturen" },
    /* S_RPT_SUMMARY */   { L"Summary", L"Zusammenfassung" },
    /* S_RPT_UNTESTED */  { L"Untested keys", L"Ungetestete Tasten" },
    /* S_RPT_CHATTERKEYS */{ L"Keys with chatter", L"Prellende Tasten" },
    /* S_RPT_LOG */       { L"Event log (oldest first)", L"Ereignisprotokoll (älteste zuerst)" },
    /* S_RPT_NONE */      { L"none", L"keine" },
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

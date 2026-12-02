/* app.h - Retro Keyboard Tester, Windows 7-10 frontend */
#ifndef RKT_APP_H
#define RKT_APP_H

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "keycodes.h"
#include "layouts.h"
#include "kbtest.h"
#include "mstest.h"
#include "scanrate.h"

#define RKT_VERSION_W L"0.1.0"

/* ---- strings.c ------------------------------------------------------ */
enum {
    S_APPTITLE, S_LAYOUT, S_DEVICE, S_ALLDEV, S_CAPTURE, S_LEDTEST, S_RESET,
    S_REPORT, S_LANGBTN,
    S_COL_TIME, S_COL_DEV, S_COL_EVENT, S_COL_SET1, S_COL_SET2, S_COL_VK, S_COL_KEY,
    S_EV_DOWN, S_EV_UP, S_EV_REPEAT, S_EV_CHATTER, S_EV_STRAY,
    S_TESTED, S_HELD, S_MAXHELD, S_CHATTER, S_HELDKEYS, S_TYPEMATIC, S_EXTRA,
    S_LEG_UNTESTED, S_LEG_HELD, S_LEG_TESTED, S_LEG_CHATTER,
    S_STATUS_ACTIVE, S_STATUS_INACTIVE, S_STATUS_LED,
    S_DEV_UNKNOWN, S_DEV_USB, S_DEV_PS2, S_DEV_BT, S_DEV_HID, S_DEV_RDP, S_DEV_VIRTUAL,
    S_DEV_INJECTED, S_PS2_NAME, S_VIA_HOOK,
    S_REPORT_SAVED, S_REPORT_FAILED, S_REPORT_FILTER,
    S_RPT_TITLE, S_RPT_DATE, S_RPT_OS, S_RPT_LAYOUT, S_RPT_DEVICES, S_RPT_SUMMARY,
    S_RPT_UNTESTED, S_RPT_CHATTERKEYS, S_RPT_LOG, S_RPT_NONE,
    S_TAB_KBD, S_TAB_MOUSE, S_ALLMICE, S_MOUSE,
    S_MB_LEFT, S_MB_RIGHT, S_MB_MIDDLE, S_MB_X1, S_MB_X2,
    S_MW_UP, S_MW_DOWN, S_MW_LEFT, S_MW_RIGHT,
    S_EV_WHEEL, S_EV_REVERSAL, S_EV_DCLICK,
    S_M_CLICKS, S_M_CHATTER, S_M_WHEEL, S_M_REVERSALS, S_M_RATE, S_M_MOVE, S_M_HINT, S_M_TRAIL,
    S_MENU_FILE, S_MENU_SAVE, S_MENU_EXIT, S_MENU_VIEW, S_MENU_KIOSK, S_MENU_BLINK, S_MENU_SOUND, S_MENU_LANG, S_MENU_TEST, S_MENU_THRESH, S_MENU_AUTODEV, S_MENU_HELP, S_MENU_ABOUT, S_ABOUT_TEXT, S_KEY_INFO, S_KEY_DEFECT, S_KEY_THRESH, S_THRESH_GLOBAL, S_HUNG, S_DEFECTS, S_LEG_DEFECT, S_EV_INJECTED, S_COL_CHAR, S_NEWDEV, S_NEXT, S_EXITKIOSK, S_KIOSK_SAVED, S_RPT_DEFECTS, S_RPT_HOLD, S_MENU_LANG_AUTO, S_MOUSE_INFO,
    S_MENU_GUIDED, S_MENU_ROLLOVER, S_MENU_COMPARE, S_USAGE,
    S_MENU_DPI, S_DPI_ARMED, S_DPI_RUNNING, S_DPI_RESULT, S_EV_JUMP, S_EV_DROPOUT, S_EV_DPI, S_M_SENSOR, S_M_SENSORSTAT, S_MENU_LOOK,
    S_MENU_LOADLAYOUT, S_LAYOUT_FILTER, S_LAYOUT_READFAIL, S_LAYOUT_CODEUSED,
    S_COUNT
};
extern int g_lang_de;
const WCHAR *S(int id);

/* UTF-8 -> UTF-16 into buf */
void utf8_to_w(const char *s, WCHAR *buf, int n);

/* ---- devices.c ------------------------------------------------------ */
enum { DEV_UNKNOWN, DEV_USB, DEV_PS2, DEV_BT, DEV_HID, DEV_RDP, DEV_VIRTUAL };

typedef struct {
    HANDLE h;
    int kind;               /* 0 keyboard, 1 mouse */
    int type;
    int num;                /* running number per type, 1-based */
    unsigned short vid, pid;
    WCHAR name[128];
    WCHAR path[260];
    WCHAR adapter[300];     /* known adapter/converter/KVM, "" if none */
} KbDevice;

#define MAX_DEVICES 32
extern KbDevice g_dev[MAX_DEVICES];
extern int g_ndev;

void devices_refresh(void);
int devices_find(HANDLE h);                 /* index or -1 */
const WCHAR *dev_type_name(int type);
BOOL adapter_lookup(unsigned short vid, unsigned short pid, const WCHAR *product, WCHAR *buf, int n);
void dev_short(int idx, WCHAR *buf, int n); /* "USB #1" */
void dev_long(int idx, WCHAR *buf, int n);  /* "[USB] Name (046D:C31C)" */

/* ---- event log (main.c) --------------------------------------------- */
typedef struct {
    unsigned long ms;
    unsigned short id;
    unsigned short vk;
    unsigned short ev;      /* KT_EV_*, MS_EV_* */
    unsigned short hook;    /* captured by the low level hook */
    int dev;                /* device index, -1 unknown/injected */
    unsigned long reps;     /* collapsed repeats */
    unsigned long gap;      /* chatter gap */
    WCHAR ch[8];            /* character produced (WM_CHAR), "" if none */
} LogEntry;

#define EV_INJECTED 0x80    /* LogEntry.ev: injected input, not counted */

#define LOG_MAX 5000
extern LogEntry g_log[LOG_MAX];
extern int g_log_count;     /* number of valid entries */
extern int g_log_next;      /* ring position for the next entry */
const LogEntry *log_get(int newest_index);  /* 0 = newest */
void log_format(const LogEntry *e, int col, WCHAR *buf, int n);

/* ---- tester state (main.c) ------------------------------------------ */
extern KtState g_kt;
extern MsState g_ms;
extern const LayoutDef *g_layout;
extern HFONT g_font;
extern int g_dpi;
#define SC(v) MulDiv((v), g_dpi, 96)

#define MAX_EXTRA 48
extern unsigned short g_extra[MAX_EXTRA];
extern int g_nextra;

void key_label(unsigned id, WCHAR *buf, int n);     /* keycap label */
void key_name(unsigned id, WCHAR *buf, int n);      /* one line name */

/* ---- kbdview.c ------------------------------------------------------ */
HWND kbdview_create(HWND parent, int id);
int kbdview_preferred_height(int width);
void kbdview_refresh(void);
void kbdview_fonts_changed(void);
unsigned kbdview_key_at(int x, int y);
void kbdview_blink_tick(void);
int kbdview_theme_count(void);
const WCHAR *kbdview_theme_name(int i);
void kbdview_set_theme(int i);

/* ---- mouseview.c ---------------------------------------------------- */
HWND mouseview_create(HWND parent, int id);
void mouseview_clear(void);
void mouseview_moved(void);
void mouseview_wheel(int dir, BOOL reversal, unsigned long ms);
void mouseview_tick(unsigned long now);
void mouseview_refresh(void);
void mouse_cursor_move(int x, int y);       /* main.c */

/* ---- kbdview.c helpers used by the mouse view ------------------------ */
COLORREF kbdview_accent(void);
void kbdview_state_colors(unsigned st, COLORREF *fill, COLORREF *edge, COLORREF *text);

/* ---- settings.c ----------------------------------------------------- */
typedef struct {
    int lang;               /* -1 auto, 0 English, 1 German */
    char layout[32];        /* layout code, "" = automatic */
    int chatter_ms;         /* keyboard chatter threshold */
    int sound;              /* click sound */
    int blink;              /* blink untested keys */
    int autodev;            /* switch to newly connected devices */
    int capture;            /* capture system keys */
    int theme;              /* look, see kbdview.c */
} Settings;
extern Settings g_set;
void settings_load(void);
void settings_save(void);

/* ---- sound.c -------------------------------------------------------- */
void sound_play(int kind);  /* 0 click, 1 alarm */

/* ---- main.c helpers for the views ------------------------------------ */
void key_context_menu(unsigned id, int sx, int sy);
void key_hover(unsigned id);
void log_attach_char(WCHAR ch, int dead);
unsigned long app_now_ms(void);

/* ---- wizard.c ------------------------------------------------------- */
enum { WZ_NONE, WZ_ROLLOVER, WZ_GUIDED };
typedef struct {
    WCHAR title[120];
    WCHAR text[300];
    const WCHAR *btn[3];
    int nbtn;
    int tone;               /* 0 neutral, 1 passed, 2 failed */
} WzBanner;
extern SrState g_sr;
int wizard_active(void);
void wizard_start(int kind);
void wizard_cancel(void);
void wizard_clear(void);                    /* forget all results (reset) */
void wizard_key(unsigned key, int ev);
void wizard_tick(void);
int wizard_highlight(unsigned id);
BOOL wizard_banner(WzBanner *b);
void wizard_button(int i);
void wizard_scanrate_text(WCHAR *buf, int n, int ps2);
void wizard_report_text(WCHAR *buf, int n);
int wizard_verdict(void);

/* main.c services for the wizard */
void app_led_test(void);
BOOL app_led_running(void);
void app_relayout(void);
void app_save_report(void);
int app_scan_dev_ps2(void);
void app_paint_done(void);                 /* 1 if the scan rate device is PS/2 */

/* ---- report.c ------------------------------------------------------- */
BOOL report_save(HWND owner, WCHAR *saved_path, int n);
BOOL report_write(const WCHAR *path);      /* .txt, .html or .json by extension */
int report_exit_code(void);
BOOL write_utf8(const WCHAR *file, const WCHAR *text, size_t len, BOOL bom);

/* ---- compare.c ------------------------------------------------------ */
void report_compare(HWND owner);
BOOL report_compare_files(const WCHAR *fa, const WCHAR *fb, const WCHAR *out, WCHAR *err, int nerr);

#endif

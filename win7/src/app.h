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
} KbDevice;

#define MAX_DEVICES 32
extern KbDevice g_dev[MAX_DEVICES];
extern int g_ndev;

void devices_refresh(void);
int devices_find(HANDLE h);                 /* index or -1 */
const WCHAR *dev_type_name(int type);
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
} LogEntry;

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

/* ---- report.c ------------------------------------------------------- */
BOOL report_save(HWND owner, WCHAR *saved_path, int n);

#endif

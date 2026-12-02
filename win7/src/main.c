/* main.c - Retro Keyboard Tester for Windows 7-10 */
#include "app.h"
#include <commctrl.h>
#include <uxtheme.h>
#include <wchar.h>

#define IDC_LBL_LAYOUT  100
#define IDC_LAYOUT      101
#define IDC_LBL_DEVICE  102
#define IDC_DEVICE      103
#define IDC_CAPTURE     104
#define IDC_LEDTEST     105
#define IDC_RESET       106
#define IDC_REPORT      107
#define IDC_LANG        108
#define IDC_KBD         110
#define IDC_LIST        111
#define IDC_STATUS      112
#define IDC_TAB         113
#define IDC_MOUSE       114

#define IDT_LED         1
#define IDT_REFRESH     2
#define IDT_MOUSE       3
#define WM_APP_HOOKKEY  (WM_APP + 1)

#ifndef RIDEV_DEVNOTIFY
#define RIDEV_DEVNOTIFY 0x00002000
#endif
#ifndef RI_MOUSE_HWHEEL
#define RI_MOUSE_HWHEEL 0x0800
#endif
#ifndef WM_INPUT_DEVICE_CHANGE
#define WM_INPUT_DEVICE_CHANGE 0x00FE
#endif

/* ---- globals -------------------------------------------------------- */
KtState g_kt;
MsState g_ms;
const LayoutDef *g_layout = &rkt_layouts[0];
HFONT g_font;
int g_dpi = 96;
unsigned short g_extra[MAX_EXTRA];
int g_nextra;
LogEntry g_log[LOG_MAX];
int g_log_count, g_log_next;

static HINSTANCE g_inst;
static HWND g_hwnd, g_kbd, g_list, g_status;
static HWND g_lbl_layout, g_cb_layout, g_lbl_device, g_cb_device, g_chk_capture;
static HWND g_btn_led, g_btn_reset, g_btn_report, g_btn_lang;
static HWND g_tab, g_mview;
static int g_mode;                  /* 0 keyboard, 1 mouse */
static HANDLE g_filter_m;           /* mouse device filter */
static LONG g_abs_x, g_abs_y;
static BOOL g_abs_valid;
static unsigned long g_raw_move_ms;     /* last raw motion report, 0 = never */
static HHOOK g_hook;
static BOOL g_capture = TRUE, g_active;
static HANDLE g_filter;             /* device filter, NULL = all */
static int g_last_dev = -1;
static LARGE_INTEGER g_qpf, g_qp0;
static unsigned long g_hook_ms[KC_INDEX_COUNT];
static unsigned char g_hook_dir[KC_INDEX_COUNT];
static int g_led_step = -1;
static BOOL g_led_saved[3];
static const BYTE g_led_vk[3] = { VK_NUMLOCK, VK_CAPITAL, VK_SCROLL };
static WCHAR g_status_msg[512];

static STICKYKEYS g_sk_saved = { sizeof(STICKYKEYS), 0 };
static TOGGLEKEYS g_tk_saved = { sizeof(TOGGLEKEYS), 0 };
static FILTERKEYS g_fk_saved = { sizeof(FILTERKEYS), 0, 0, 0, 0, 0 };

static unsigned long now_ms(void)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (unsigned long)((t.QuadPart - g_qp0.QuadPart) * 1000 / g_qpf.QuadPart);
}

/* ---- labels --------------------------------------------------------- */

void key_label(unsigned id, WCHAR *buf, int n)
{
    if (KC_IS_VKONLY(id)) {
        _snwprintf(buf, n, L"VK %02X", id & 0xFF);
        buf[n - 1] = 0;
        return;
    }
    utf8_to_w(layout_label(g_layout, id), buf, n);
    if (!buf[0] && id == 0x39) lstrcpynW(buf, g_lang_de ? L"Leertaste" : L"Space", n);
}

void key_name(unsigned id, WCHAR *buf, int n)
{
    WCHAR *p;
    int li;
    if (MS_IS_ID(id)) {
        unsigned k = id & 0xFF;
        if (k < MS_BUTTONS) lstrcpynW(buf, S(S_MB_LEFT + (int)k), n);
        else if (k >= 0x10 && k < 0x14) lstrcpynW(buf, S(S_MW_UP + (int)(k - 0x10)), n);
        else lstrcpynW(buf, L"?", n);
        return;
    }
    li = layout_find(g_layout, id);
    if (li < 0 && !KC_IS_VKONLY(id)) {
        if (kc_name(id)) utf8_to_w(kc_name(id), buf, n);
        else {
            char tmp[40];
            utf8_to_w(kc_set1_str(id, 1, tmp), buf, n);
        }
        return;
    }
    key_label(li >= 0 ? g_layout->geo->keys[li].id : id, buf, n);
    /* "!\n1" -> "1", "Scroll\nLock" -> "Scroll Lock" */
    if ((p = wcschr(buf, L'\n')) != NULL) {
        if (wcslen(buf) == 3) { buf[0] = p[1]; buf[1] = 0; }
        else for (; *p; p++) if (*p == L'\n') *p = L' ';
    }
}

/* ---- event log ------------------------------------------------------ */

const LogEntry *log_get(int newest_index)
{
    int i;
    if (newest_index < 0 || newest_index >= g_log_count) return NULL;
    i = g_log_next - 1 - newest_index;
    if (i < 0) i += LOG_MAX;
    return &g_log[i];
}

void log_format(const LogEntry *e, int col, WCHAR *buf, int n)
{
    char tmp[40];
    WCHAR w[128];
    buf[0] = 0;
    switch (col) {
    case 0:
        _snwprintf(buf, n, L"%lu.%03lu", e->ms / 1000, e->ms % 1000);
        break;
    case 1:
        dev_short(e->dev, buf, n);
        if (e->hook) { buf[n - 1] = 0; if ((int)(wcslen(buf) + wcslen(S(S_VIA_HOOK))) < n) lstrcatW(buf, S(S_VIA_HOOK)); }
        break;
    case 2:
        if (e->ev & MS_EV_REVERSAL) lstrcpynW(buf, S(S_EV_REVERSAL), n);
        else if (e->ev & MS_EV_WHEEL) _snwprintf(buf, n, S(S_EV_WHEEL), e->reps);
        else if ((e->ev & KT_EV_CHATTER) && MS_IS_ID(e->id)) _snwprintf(buf, n, S(S_EV_DCLICK), e->gap);
        else if (e->ev & KT_EV_CHATTER) _snwprintf(buf, n, S(S_EV_CHATTER), e->gap);
        else if (e->ev & KT_EV_REPEAT) _snwprintf(buf, n, S(S_EV_REPEAT), e->reps);
        else if (e->ev & KT_EV_STRAY) lstrcpynW(buf, S(S_EV_STRAY), n);
        else lstrcpynW(buf, S((e->ev & KT_EV_DOWN) ? S_EV_DOWN : S_EV_UP), n);
        break;
    case 3:
    case 4:
        if (KC_IS_VKONLY(e->id)) { lstrcpynW(buf, L"--", n); break; }
        if (col == 3) kc_set1_str(e->id, (e->ev & KT_EV_UP) == 0, tmp);
        else kc_set2_str(e->id, (e->ev & KT_EV_UP) == 0, tmp);
        utf8_to_w(tmp, buf, n);
        break;
    case 5:
        if (MS_IS_ID(e->id) && !e->vk) lstrcpynW(buf, L"--", n);
        else _snwprintf(buf, n, L"%02X", e->vk);
        break;
    case 6:
        key_name(e->id, w, 128);
        lstrcpynW(buf, w, n);
        break;
    }
    buf[n - 1] = 0;
}

static void log_add(unsigned id, unsigned vk, int ev, int dev, int hook, unsigned long ms,
                    unsigned long gap, unsigned long count)
{
    LogEntry *e;
    if ((ev & KT_EV_REPEAT) || ((ev & MS_EV_WHEEL) && !(ev & MS_EV_REVERSAL))) {
        LogEntry *last = (LogEntry *)log_get(0);
        if (last && last->id == id && last->ev == ev && last->dev == dev) {
            last->reps += count;
            last->ms = ms;
            ListView_RedrawItems(g_list, 0, 0);
            return;
        }
    }
    e = &g_log[g_log_next];
    e->ms = ms; e->id = (unsigned short)id; e->vk = (unsigned short)vk;
    e->ev = (unsigned short)ev; e->hook = (unsigned short)hook; e->dev = dev;
    e->reps = count; e->gap = gap;
    g_log_next = (g_log_next + 1) % LOG_MAX;
    if (g_log_count < LOG_MAX) g_log_count++;
    ListView_SetItemCountEx(g_list, g_log_count, LVSICF_NOSCROLL);
    InvalidateRect(g_list, NULL, FALSE);
}

/* ---- key processing ------------------------------------------------- */

static void add_extra(unsigned id)
{
    int i;
    for (i = 0; i < g_nextra; i++) if (g_extra[i] == id) return;
    if (g_nextra < MAX_EXTRA) g_extra[g_nextra++] = (unsigned short)id;
}

static void process_key(unsigned id, int down, unsigned vk, int dev, int hook)
{
    unsigned long ms = now_ms(), gap;
    int li = layout_find(g_layout, id);
    unsigned key = li >= 0 ? g_layout->geo->keys[li].id : id;
    int ev;
    if (li < 0) add_extra(id);
    ev = kt_event(&g_kt, key, down, ms, &gap);
    log_add(id, vk, ev, dev, hook, ms, gap, 1);
    kbdview_refresh();
}

static void set_status(const WCHAR *msg)
{
    SendMessageW(g_status, SB_SETTEXTW, 0, (LPARAM)msg);
}

static void update_status(void)
{
    if (g_led_step >= 0) set_status(S(S_STATUS_LED));
    else if (g_status_msg[0]) set_status(g_status_msg);
    else set_status(S(g_active ? S_STATUS_ACTIVE : S_STATUS_INACTIVE));
}

static void fill_device_combo(void);

static int device_index(HANDLE hdev)
{
    int dev = devices_find(hdev);
    if (dev < 0 && hdev) {                          /* device appeared meanwhile */
        devices_refresh();
        fill_device_combo();
        dev = devices_find(hdev);
    }
    return dev;
}

static void on_raw_mouse(const RAWMOUSE *m, HANDLE hdev)
{
    static const USHORT down_flag[MS_BUTTONS] = {
        RI_MOUSE_LEFT_BUTTON_DOWN, RI_MOUSE_RIGHT_BUTTON_DOWN, RI_MOUSE_MIDDLE_BUTTON_DOWN,
        RI_MOUSE_BUTTON_4_DOWN, RI_MOUSE_BUTTON_5_DOWN
    };
    static const USHORT vk[MS_BUTTONS] = { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2 };
    unsigned long ms = now_ms(), gap;
    USHORT f = m->usButtonFlags;
    LONG dx = m->lLastX, dy = m->lLastY;
    POINT pt;
    BOOL over;
    int b, dev, ev;

    if (g_filter_m && hdev != g_filter_m) return;
    dev = device_index(hdev);

    if (m->usFlags & MOUSE_MOVE_ABSOLUTE) {         /* tablets, VMs, remote desktop */
        LONG ax = dx, ay = dy;
        dx = g_abs_valid ? (ax - g_abs_x) / 32 : 0;
        dy = g_abs_valid ? (ay - g_abs_y) / 32 : 0;
        g_abs_x = ax; g_abs_y = ay; g_abs_valid = TRUE;
    }
    if (dx || dy) {
        ms_move(&g_ms, dx, dy, ms);
        g_raw_move_ms = ms ? ms : 1;
        mouseview_moved();
    }
    if (!f) return;

    /* clicks only count over the test area, so the toolbar stays usable */
    GetCursorPos(&pt);
    over = g_mode == 1 && WindowFromPoint(pt) == g_mview;
    for (b = 0; b < MS_BUTTONS; b++) {
        if ((f & down_flag[b]) && over) {
            ev = ms_button(&g_ms, b, 1, ms, &gap);
            log_add(MS_ID_BUTTON(b), vk[b], ev, dev, 0, ms, gap, 1);
        }
        if ((f & (down_flag[b] << 1)) && (over || (g_ms.state[b] & KT_HELD))) {
            ev = ms_button(&g_ms, b, 0, ms, &gap);
            log_add(MS_ID_BUTTON(b), vk[b], ev, dev, 0, ms, 0, 1);
        }
    }
    if ((f & (RI_MOUSE_WHEEL | RI_MOUSE_HWHEEL)) && over) {
        int dir, notches;
        ev = ms_wheel(&g_ms, (f & RI_MOUSE_HWHEEL) != 0, (SHORT)m->usButtonData, ms, &dir, &notches);
        if (ev) {
            log_add(MS_ID_WHEEL(dir), 0, ev, dev, 0, ms, 0, (unsigned long)notches);
            mouseview_wheel(dir, (ev & MS_EV_REVERSAL) != 0, ms);
        }
    }
    mouseview_refresh();
}

/* pointer movement over the mouse view; only used while no raw motion arrives */
void mouse_cursor_move(int x, int y)
{
    static int lx, ly, valid;
    unsigned long ms = now_ms();
    if (valid && (!g_raw_move_ms || ms - g_raw_move_ms > 1000) && (x != lx || y != ly)) {
        ms_move_cursor(&g_ms, x - lx, y - ly);
        mouseview_moved();
    }
    lx = x; ly = y; valid = 1;
}

static void on_raw_input(HRAWINPUT hri)
{
    union { RAWINPUT ri; BYTE b[sizeof(RAWINPUT) + 64]; } u;
    UINT sz = sizeof(u);
    RAWKEYBOARD *kb;
    HANDLE hdev;
    unsigned mc, fl, vk, id;
    int down, dev, idx;

    if (GetRawInputData(hri, RID_INPUT, &u, &sz, sizeof(RAWINPUTHEADER)) == (UINT)-1) return;
    if (!g_active) return;
    hdev = u.ri.header.hDevice;
    if (u.ri.header.dwType == RIM_TYPEMOUSE) {
        on_raw_mouse(&u.ri.data.mouse, hdev);
        return;
    }
    if (u.ri.header.dwType != RIM_TYPEKEYBOARD) return;
    kb = &u.ri.data.keyboard;
    if (!hdev && g_led_step >= 0) return;           /* our own LED test */
    if (g_filter && hdev != g_filter) return;

    mc = kb->MakeCode; fl = kb->Flags; vk = kb->VKey;
    down = (fl & RI_KEY_BREAK) == 0;
    if (fl & RI_KEY_E1) {
        if ((mc & 0x7F) != 0x1D) return;
        id = KC_PAUSE;
    } else if (vk == 0xFF) {
        return;                                     /* fake shifts, 2nd half of Pause */
    } else if (mc == 0 || mc >= 0x80) {
        id = KC_VKONLY(vk);
    } else {
        id = ((fl & RI_KEY_E0) ? 0xE000u : 0u) | mc;
    }

    dev = device_index(hdev);
    if (dev >= 0) g_last_dev = dev;

    /* already processed by the low level hook? */
    idx = kc_index(id);
    if (idx >= 0 && g_hook_ms[idx] && g_hook_dir[idx] == down && now_ms() - g_hook_ms[idx] < 250) {
        g_hook_ms[idx] = 0;
        return;
    }
    process_key(id, down, vk, dev, 0);
}

/* Low level hook: swallows keys that Windows would otherwise act upon */
static LRESULT CALLBACK ll_proc(int code, WPARAM wp, LPARAM lp)
{
    if (code == HC_ACTION && g_active) {
        const KBDLLHOOKSTRUCT *k = (const KBDLLHOOKSTRUCT *)lp;
        if (!(k->flags & LLKHF_INJECTED)) {
            BOOL alt = (k->flags & LLKHF_ALTDOWN) != 0;
            BOOL ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
            BOOL block = FALSE;
            switch (k->vkCode) {
            case VK_LWIN: case VK_RWIN: block = TRUE; break;
            case VK_TAB: block = alt; break;
            case VK_ESCAPE: block = alt || ctrl; break;
            case VK_SPACE: block = alt; break;
            }
            if (block) {
                unsigned id = ((k->flags & LLKHF_EXTENDED) ? 0xE000u : 0u) | (k->scanCode & 0x7F);
                int up = (k->flags & LLKHF_UP) != 0;
                PostMessageW(g_hwnd, WM_APP_HOOKKEY, id, (LPARAM)((up ? 0 : 1) | (k->vkCode << 8)));
                return 1;
            }
        }
    }
    return CallNextHookEx(g_hook, code, wp, lp);
}

static void hook_update(void)
{
    BOOL want = g_capture && g_active;
    if (want && !g_hook)
        g_hook = SetWindowsHookExW(WH_KEYBOARD_LL, ll_proc, g_inst, 0);
    else if (!want && g_hook) {
        UnhookWindowsHookEx(g_hook);
        g_hook = NULL;
    }
}

/* Sticky/Filter/Toggle keys hotkeys (5x Shift etc.) get in the way of testing */
static void accessibility_shortcuts(BOOL allow)
{
    if (allow) {
        SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &g_sk_saved, 0);
        SystemParametersInfoW(SPI_SETTOGGLEKEYS, sizeof(TOGGLEKEYS), &g_tk_saved, 0);
        SystemParametersInfoW(SPI_SETFILTERKEYS, sizeof(FILTERKEYS), &g_fk_saved, 0);
    } else {
        STICKYKEYS sk = g_sk_saved;
        TOGGLEKEYS tk = g_tk_saved;
        FILTERKEYS fk = g_fk_saved;
        if (!(sk.dwFlags & SKF_STICKYKEYSON)) {
            sk.dwFlags &= ~(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY);
            SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof(sk), &sk, 0);
        }
        if (!(tk.dwFlags & TKF_TOGGLEKEYSON)) {
            tk.dwFlags &= ~(TKF_HOTKEYACTIVE | TKF_CONFIRMHOTKEY);
            SystemParametersInfoW(SPI_SETTOGGLEKEYS, sizeof(tk), &tk, 0);
        }
        if (!(fk.dwFlags & FKF_FILTERKEYSON)) {
            fk.dwFlags &= ~(FKF_HOTKEYACTIVE | FKF_CONFIRMHOTKEY);
            SystemParametersInfoW(SPI_SETFILTERKEYS, sizeof(fk), &fk, 0);
        }
    }
}

/* ---- LED test ------------------------------------------------------- */

static void tap_key(BYTE vk)
{
    INPUT in[2];
    ZeroMemory(in, sizeof(in));
    in[0].type = in[1].type = INPUT_KEYBOARD;
    in[0].ki.wVk = in[1].ki.wVk = vk;
    in[0].ki.wScan = in[1].ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    in[0].ki.dwFlags = (vk == VK_NUMLOCK) ? KEYEVENTF_EXTENDEDKEY : 0;
    in[1].ki.dwFlags = in[0].ki.dwFlags | KEYEVENTF_KEYUP;
    SendInput(2, in, sizeof(INPUT));
}

#define LED_STEPS 18

static void led_test_start(void)
{
    int i;
    if (g_led_step >= 0) return;
    for (i = 0; i < 3; i++) g_led_saved[i] = (GetKeyState(g_led_vk[i]) & 1) != 0;
    g_led_step = 0;
    EnableWindow(g_btn_led, FALSE);
    SetTimer(g_hwnd, IDT_LED, 200, NULL);
    update_status();
}

static void led_test_tick(void)
{
    int i;
    if (g_led_step < LED_STEPS) {
        tap_key(g_led_vk[g_led_step % 3]);
    } else if (g_led_step == LED_STEPS) {
        for (i = 0; i < 3; i++)
            if (((GetKeyState(g_led_vk[i]) & 1) != 0) != g_led_saved[i]) tap_key(g_led_vk[i]);
    } else {
        KillTimer(g_hwnd, IDT_LED);
        g_led_step = -1;
        EnableWindow(g_btn_led, g_mode == 0);
        update_status();
        kbdview_refresh();
        return;
    }
    g_led_step++;
    kbdview_refresh();
}

/* ---- controls ------------------------------------------------------- */

static void fill_layout_combo(void)
{
    int i, sel = (int)(g_layout - rkt_layouts);
    WCHAR w[128];
    SendMessageW(g_cb_layout, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < rkt_layout_count; i++) {
        utf8_to_w(g_lang_de ? rkt_layouts[i].name_de : rkt_layouts[i].name_en, w, 128);
        SendMessageW(g_cb_layout, CB_ADDSTRING, 0, (LPARAM)w);
    }
    SendMessageW(g_cb_layout, CB_SETCURSEL, sel, 0);
}

static void fill_device_combo(void)
{
    WCHAR w[256];
    int i, n = 0, sel = 0, item;
    HANDLE *filter = g_mode ? &g_filter_m : &g_filter;
    SendMessageW(g_cb_device, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_ndev; i++) if (g_dev[i].kind == g_mode) n++;
    _snwprintf(w, 256, S(g_mode ? S_ALLMICE : S_ALLDEV), n);
    w[255] = 0;
    SendMessageW(g_cb_device, CB_ADDSTRING, 0, (LPARAM)w);
    SendMessageW(g_cb_device, CB_SETITEMDATA, 0, (LPARAM)-1);
    for (i = 0; i < g_ndev; i++) {
        if (g_dev[i].kind != g_mode) continue;
        dev_long(i, w, 256);
        item = (int)SendMessageW(g_cb_device, CB_ADDSTRING, 0, (LPARAM)w);
        SendMessageW(g_cb_device, CB_SETITEMDATA, item, (LPARAM)i);
        if (*filter && g_dev[i].h == *filter) sel = item;
    }
    if (*filter && sel == 0) *filter = NULL;        /* filtered device is gone */
    SendMessageW(g_cb_device, CB_SETCURSEL, sel, 0);
}

static void set_mode(int mode)
{
    g_mode = mode;
    TabCtrl_SetCurSel(g_tab, mode);
    ShowWindow(g_kbd, mode == 0 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_mview, mode == 1 ? SW_SHOW : SW_HIDE);
    EnableWindow(g_cb_layout, mode == 0);
    EnableWindow(g_btn_led, mode == 0 && g_led_step < 0);
    EnableWindow(g_chk_capture, mode == 0);
    fill_device_combo();
    SetFocus(mode == 0 ? g_kbd : g_mview);
}

static void set_list_columns(BOOL create)
{
    static const int widths[7] = { 70, 100, 280, 80, 110, 40, 150 };
    int i;
    LVCOLUMNW c;
    ZeroMemory(&c, sizeof(c));
    c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    for (i = 0; i < 7; i++) {
        c.pszText = (LPWSTR)S(S_COL_TIME + i);
        c.cx = SC(widths[i]);
        c.iSubItem = i;
        if (create) ListView_InsertColumn(g_list, i, &c);
        else { c.mask = LVCF_TEXT; ListView_SetColumn(g_list, i, &c); }
    }
}

static void apply_texts(void)
{
    SetWindowTextW(g_hwnd, S(S_APPTITLE));
    SetWindowTextW(g_lbl_layout, S(S_LAYOUT));
    SetWindowTextW(g_lbl_device, S(S_DEVICE));
    SetWindowTextW(g_chk_capture, S(S_CAPTURE));
    SetWindowTextW(g_btn_led, S(S_LEDTEST));
    SetWindowTextW(g_btn_reset, S(S_RESET));
    SetWindowTextW(g_btn_report, S(S_REPORT));
    SetWindowTextW(g_btn_lang, S(S_LANGBTN));
    {
        TCITEMW ti;
        ti.mask = TCIF_TEXT;
        ti.pszText = (LPWSTR)S(S_TAB_KBD);
        TabCtrl_SetItem(g_tab, 0, &ti);
        ti.pszText = (LPWSTR)S(S_TAB_MOUSE);
        TabCtrl_SetItem(g_tab, 1, &ti);
    }
    fill_layout_combo();
    devices_refresh();
    fill_device_combo();
    set_list_columns(FALSE);
    InvalidateRect(g_list, NULL, FALSE);
    update_status();
    kbdview_refresh();
    mouseview_refresh();
}

static int text_width(HWND h)
{
    WCHAR t[256];
    SIZE sz;
    HDC dc = GetDC(h);
    HGDIOBJ old = SelectObject(dc, g_font);
    GetWindowTextW(h, t, 256);
    GetTextExtentPoint32W(dc, t, (int)wcslen(t), &sz);
    SelectObject(dc, old);
    ReleaseDC(h, dc);
    return sz.cx;
}

static void relayout(void)
{
    RECT rc, sr;
    int m = SC(8), h = SC(25), x, y, w, cw, ch, sbh, kh, lh;
    int wl, wd, wc, wb1, wb2, wb3, wb4, combo_dev;
    HDWP dw;

    GetClientRect(g_hwnd, &rc);
    cw = rc.right; ch = rc.bottom;
    SendMessageW(g_status, WM_SIZE, 0, 0);
    GetWindowRect(g_status, &sr);
    sbh = sr.bottom - sr.top;

    wl = text_width(g_lbl_layout) + SC(6);
    wd = text_width(g_lbl_device) + SC(6);
    wc = text_width(g_chk_capture) + SC(24);
    wb1 = text_width(g_btn_led) + SC(24);
    wb2 = text_width(g_btn_reset) + SC(24);
    wb3 = text_width(g_btn_report) + SC(24);
    wb4 = text_width(g_btn_lang) + SC(24);
    combo_dev = cw - (m + wl + SC(250) + m * 2 + wd + m * 2 + wc + wb1 + wb2 + wb3 + wb4 + m * 5);
    if (combo_dev < SC(160)) combo_dev = SC(160);

    dw = BeginDeferWindowPos(18);
    x = m; y = m;
    dw = DeferWindowPos(dw, g_lbl_layout, NULL, x, y + SC(4), wl, h, SWP_NOZORDER); x += wl;
    dw = DeferWindowPos(dw, g_cb_layout, NULL, x, y, SC(250), SC(300), SWP_NOZORDER); x += SC(250) + m * 2;
    dw = DeferWindowPos(dw, g_lbl_device, NULL, x, y + SC(4), wd, h, SWP_NOZORDER); x += wd;
    dw = DeferWindowPos(dw, g_cb_device, NULL, x, y, combo_dev, SC(300), SWP_NOZORDER); x += combo_dev + m * 2;
    dw = DeferWindowPos(dw, g_chk_capture, NULL, x, y, wc, h, SWP_NOZORDER);
    x = cw - m - wb4;
    dw = DeferWindowPos(dw, g_btn_lang, NULL, x, y, wb4, h, SWP_NOZORDER); x -= wb3 + m;
    dw = DeferWindowPos(dw, g_btn_report, NULL, x, y, wb3, h, SWP_NOZORDER); x -= wb2 + m;
    dw = DeferWindowPos(dw, g_btn_reset, NULL, x, y, wb2, h, SWP_NOZORDER); x -= wb1 + m;
    dw = DeferWindowPos(dw, g_btn_led, NULL, x, y, wb1, h, SWP_NOZORDER);

    y = m + h + m;
    {
        RECT tr;
        int th;
        tr.left = tr.top = 0; tr.right = cw; tr.bottom = 0;
        TabCtrl_AdjustRect(g_tab, TRUE, &tr);
        th = -tr.top + SC(1);
        if (th < SC(20)) th = SC(24);
        dw = DeferWindowPos(dw, g_tab, NULL, m, y, cw - 2 * m, th, SWP_NOZORDER);
        y += th;
    }
    w = cw;
    kh = kbdview_preferred_height(w);
    lh = ch - sbh - y - kh;
    if (lh < SC(140)) { lh = SC(140); kh = ch - sbh - y - lh; }
    if (kh < SC(100)) kh = SC(100);
    dw = DeferWindowPos(dw, g_kbd, NULL, 0, y, w, kh, SWP_NOZORDER);
    dw = DeferWindowPos(dw, g_mview, NULL, 0, y, w, kh, SWP_NOZORDER);
    dw = DeferWindowPos(dw, g_list, NULL, m, y + kh, cw - 2 * m, ch - sbh - y - kh - m / 2, SWP_NOZORDER);
    EndDeferWindowPos(dw);
}

static HWND mkctl(const WCHAR *cls, DWORD style, int id)
{
    HWND h = CreateWindowExW(0, cls, L"", WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10,
                             g_hwnd, (HMENU)(INT_PTR)id, g_inst, NULL);
    SendMessageW(h, WM_SETFONT, (WPARAM)g_font, FALSE);
    return h;
}

static void choose_defaults(void)
{
    LANGID ui = GetUserDefaultUILanguage();
    LANGID kb = LOWORD((DWORD_PTR)GetKeyboardLayout(0));
    const char *code;
    int i;
    g_lang_de = PRIMARYLANGID(ui) == LANG_GERMAN;
    if (PRIMARYLANGID(kb) == LANG_GERMAN) code = "de-iso105";
    else if (PRIMARYLANGID(kb) == LANG_ENGLISH)
        code = SUBLANGID(kb) == SUBLANG_ENGLISH_UK ? "uk-iso105" : "us-ansi104";
    else code = g_lang_de ? "de-iso105" : "us-ansi104";
    i = layout_by_code(code);
    g_layout = &rkt_layouts[i < 0 ? 0 : i];
}

static void reset_test(void)
{
    kt_reset(&g_kt);
    ms_reset(&g_ms);
    mouseview_clear();
    g_nextra = 0;
    g_log_count = g_log_next = 0;
    ZeroMemory(g_hook_ms, sizeof(g_hook_ms));
    ListView_SetItemCountEx(g_list, 0, 0);
    g_status_msg[0] = 0;
    update_status();
    kbdview_refresh();
    mouseview_refresh();
}

static void register_raw(void)
{
    RAWINPUTDEVICE rid[2];
    int i;
    for (i = 0; i < 2; i++) {
        rid[i].usUsagePage = 0x01;
        rid[i].usUsage = i ? 0x02 : 0x06;   /* mouse, keyboard */
        rid[i].dwFlags = RIDEV_INPUTSINK | RIDEV_DEVNOTIFY;
        rid[i].hwndTarget = g_hwnd;
    }
    if (!RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE))) {
        for (i = 0; i < 2; i++) rid[i].dwFlags = RIDEV_INPUTSINK;  /* XP: no DEVNOTIFY */
        RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE));
    }
}

static void focus_keyboard(void)
{
    SetFocus(g_mode ? g_mview : g_kbd);
}

static LRESULT on_notify(NMHDR *nh)
{
    if (nh->idFrom == IDC_TAB && nh->code == TCN_SELCHANGE) {
        set_mode(TabCtrl_GetCurSel(g_tab));
        return 0;
    }
    if (nh->idFrom != IDC_LIST) return 0;
    if (nh->code == LVN_GETDISPINFOW) {
        NMLVDISPINFOW *di = (NMLVDISPINFOW *)nh;
        const LogEntry *e = log_get(di->item.iItem);
        if (e && (di->item.mask & LVIF_TEXT) && di->item.cchTextMax > 0)
            log_format(e, di->item.iSubItem, di->item.pszText, di->item.cchTextMax);
        return 0;
    }
    if (nh->code == NM_CUSTOMDRAW) {
        NMLVCUSTOMDRAW *cd = (NMLVCUSTOMDRAW *)nh;
        if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
            const LogEntry *e = log_get((int)cd->nmcd.dwItemSpec);
            if (e) {
                if (e->ev & KT_EV_CHATTER) cd->clrText = RGB(197, 15, 31);
                else if (e->ev & KT_EV_STRAY) cd->clrText = RGB(202, 80, 16);
                else if (e->ev & KT_EV_REPEAT) cd->clrText = RGB(128, 128, 128);
                else if (e->ev & KT_EV_UP) cd->clrText = RGB(90, 90, 90);
            }
            return CDRF_NEWFONT;
        }
        return CDRF_DODEFAULT;
    }
    if (nh->code == NM_SETFOCUS) PostMessageW(g_hwnd, WM_APP + 2, 0, 0);
    return 0;
}

static void on_create(HWND hwnd)
{
    NONCLIENTMETRICSW ncm;
    HDC dc = GetDC(NULL);
    g_dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(NULL, dc);
    g_hwnd = hwnd;

    ZeroMemory(&ncm, sizeof(ncm));
    ncm.cbSize = sizeof(ncm);
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0))
        g_font = CreateFontIndirectW(&ncm.lfMessageFont);
    else
        g_font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

    g_lbl_layout = mkctl(L"STATIC", SS_LEFT, IDC_LBL_LAYOUT);
    g_cb_layout = mkctl(WC_COMBOBOXW, CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, IDC_LAYOUT);
    g_lbl_device = mkctl(L"STATIC", SS_LEFT, IDC_LBL_DEVICE);
    g_cb_device = mkctl(WC_COMBOBOXW, CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, IDC_DEVICE);
    g_chk_capture = mkctl(L"BUTTON", BS_AUTOCHECKBOX | WS_TABSTOP, IDC_CAPTURE);
    g_btn_led = mkctl(L"BUTTON", BS_PUSHBUTTON | WS_TABSTOP, IDC_LEDTEST);
    g_btn_reset = mkctl(L"BUTTON", BS_PUSHBUTTON | WS_TABSTOP, IDC_RESET);
    g_btn_report = mkctl(L"BUTTON", BS_PUSHBUTTON | WS_TABSTOP, IDC_REPORT);
    g_btn_lang = mkctl(L"BUTTON", BS_PUSHBUTTON | WS_TABSTOP, IDC_LANG);
    SendMessageW(g_chk_capture, BM_SETCHECK, BST_CHECKED, 0);

    g_tab = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                            0, 0, 10, 10, hwnd, (HMENU)IDC_TAB, g_inst, NULL);
    SendMessageW(g_tab, WM_SETFONT, (WPARAM)g_font, FALSE);
    {
        TCITEMW ti;
        ti.mask = TCIF_TEXT;
        ti.pszText = (LPWSTR)L"";
        TabCtrl_InsertItem(g_tab, 0, &ti);
        TabCtrl_InsertItem(g_tab, 1, &ti);
    }
    g_kbd = kbdview_create(hwnd, IDC_KBD);
    g_mview = mouseview_create(hwnd, IDC_MOUSE);
    g_list = CreateWindowExW(0, WC_LISTVIEWW, L"",
                             WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_OWNERDATA |
                             LVS_NOSORTHEADER | LVS_SHOWSELALWAYS,
                             0, 0, 10, 10, hwnd, (HMENU)IDC_LIST, g_inst, NULL);
    SendMessageW(g_list, WM_SETFONT, (WPARAM)g_font, FALSE);
    ListView_SetExtendedListViewStyle(g_list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    SetWindowTheme(g_list, L"Explorer", NULL);
    set_list_columns(TRUE);
    g_status = CreateWindowExW(0, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                               0, 0, 0, 0, hwnd, (HMENU)IDC_STATUS, g_inst, NULL);
    SendMessageW(g_status, WM_SETFONT, (WPARAM)g_font, FALSE);

    register_raw();
    apply_texts();
    SetTimer(hwnd, IDT_REFRESH, 500, NULL);
    SetTimer(hwnd, IDT_MOUSE, 33, NULL);
    relayout();
    set_mode(0);
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        on_create(hwnd);
        return 0;

    case WM_SIZE:
        if (g_status) relayout();
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = SC(900);
        mm->ptMinTrackSize.y = SC(560);
        return 0;
    }

    case WM_ACTIVATEAPP:
        g_active = (BOOL)wp;
        if (!g_active) {
            kt_release_all(&g_kt);
            ms_release_all(&g_ms);
            g_abs_valid = FALSE;
            accessibility_shortcuts(TRUE);
        } else {
            accessibility_shortcuts(FALSE);
        }
        hook_update();
        update_status();
        kbdview_refresh();
        return 0;

    case WM_SETFOCUS:
    case WM_APP + 2:
        focus_keyboard();
        return 0;

    case WM_INPUT:
        on_raw_input((HRAWINPUT)lp);
        return DefWindowProcW(hwnd, msg, wp, lp);

    case WM_INPUT_DEVICE_CHANGE:
        devices_refresh();
        fill_device_combo();
        return 0;

    case WM_APP_HOOKKEY: {
        unsigned id = (unsigned)wp;
        int down = (int)(lp & 1);
        int idx = kc_index(id);
        process_key(id, down, (unsigned)(lp >> 8), g_last_dev, 1);
        if (idx >= 0) { g_hook_ms[idx] = now_ms(); g_hook_dir[idx] = (unsigned char)down; }
        return 0;
    }

    case WM_TIMER:
        if (wp == IDT_LED) led_test_tick();
        else if (wp == IDT_REFRESH) kbdview_refresh();
        else if (wp == IDT_MOUSE) mouseview_tick(now_ms());
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_LAYOUT:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int i = (int)SendMessageW(g_cb_layout, CB_GETCURSEL, 0, 0);
                if (i >= 0 && i < rkt_layout_count) {
                    g_layout = &rkt_layouts[i];
                    g_nextra = 0;
                    relayout();
                    kbdview_refresh();
                    InvalidateRect(g_list, NULL, FALSE);
                }
            } else if (HIWORD(wp) == CBN_CLOSEUP) focus_keyboard();
            return 0;
        case IDC_DEVICE:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int i = (int)SendMessageW(g_cb_device, CB_GETCURSEL, 0, 0);
                int d = i > 0 ? (int)SendMessageW(g_cb_device, CB_GETITEMDATA, i, 0) : -1;
                HANDLE h = (d >= 0 && d < g_ndev) ? g_dev[d].h : NULL;
                if (g_mode) g_filter_m = h; else g_filter = h;
                kt_release_all(&g_kt);
                ms_release_all(&g_ms);
                kbdview_refresh();
            } else if (HIWORD(wp) == CBN_CLOSEUP) focus_keyboard();
            return 0;
        case IDC_CAPTURE:
            g_capture = SendMessageW(g_chk_capture, BM_GETCHECK, 0, 0) == BST_CHECKED;
            hook_update();
            focus_keyboard();
            return 0;
        case IDC_LEDTEST:
            led_test_start();
            focus_keyboard();
            return 0;
        case IDC_RESET:
            reset_test();
            focus_keyboard();
            return 0;
        case IDC_REPORT: {
            WCHAR path[MAX_PATH];
            if (report_save(hwnd, path, MAX_PATH)) {
                _snwprintf(g_status_msg, 512, S(S_REPORT_SAVED), path);
                g_status_msg[511] = 0;
            } else if (path[0]) {
                lstrcpynW(g_status_msg, S(S_REPORT_FAILED), 512);
            }
            update_status();
            focus_keyboard();
            return 0;
        }
        case IDC_LANG:
            g_lang_de = !g_lang_de;
            apply_texts();
            relayout();
            focus_keyboard();
            return 0;
        }
        break;

    case WM_NOTIFY:
        return on_notify((NMHDR *)lp);

    case WM_SETTINGCHANGE:
    case WM_DWMCOLORIZATIONCOLORCHANGED:
        kbdview_refresh();
        break;

    case WM_DESTROY:
        if (g_hook) UnhookWindowsHookEx(g_hook);
        g_hook = NULL;
        accessibility_shortcuts(TRUE);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR cmd, int show)
{
    WNDCLASSEXW wc;
    INITCOMMONCONTROLSEX icc;
    MSG m;
    HWND hwnd;
    RECT wa;
    int w, h;
    (void)prev; (void)cmd;

    g_inst = inst;
    QueryPerformanceFrequency(&g_qpf);
    QueryPerformanceCounter(&g_qp0);
    kt_init(&g_kt, KT_DEFAULT_CHATTER_MS);
    ms_init(&g_ms);

    SystemParametersInfoW(SPI_GETSTICKYKEYS, sizeof(STICKYKEYS), &g_sk_saved, 0);
    SystemParametersInfoW(SPI_GETTOGGLEKEYS, sizeof(TOGGLEKEYS), &g_tk_saved, 0);
    SystemParametersInfoW(SPI_GETFILTERKEYS, sizeof(FILTERKEYS), &g_fk_saved, 0);

    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);
    choose_defaults();

    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hIconSm = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                   GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"RetroKeyboardTester";
    RegisterClassExW(&wc);

    {
        HDC dc = GetDC(NULL);
        int dpi = GetDeviceCaps(dc, LOGPIXELSY);
        ReleaseDC(NULL, dc);
        w = MulDiv(1180, dpi, 96);
        h = MulDiv(820, dpi, 96);
    }
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    if (w > wa.right - wa.left) w = wa.right - wa.left;
    if (h > wa.bottom - wa.top) h = wa.bottom - wa.top;

    hwnd = CreateWindowExW(0, wc.lpszClassName, L"Retro Keyboard Tester",
                           WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                           wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - h) / 2,
                           w, h, NULL, NULL, inst, NULL);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return (int)m.wParam;
}

/* mouseview.c - mouse test view: buttons, wheel, movement trail, statistics */
#include "app.h"
#include <wchar.h>

static HWND s_hwnd;
static HFONT s_font_big;
static int s_font_px = -1;
static BOOL s_dirty;

#define TRAIL_MAX   1500
#define TRAIL_RANGE 1200L       /* counts from the centre before the trail wraps */
static POINT s_trail[TRAIL_MAX];
static int s_trail_n, s_trail_next;
static unsigned long s_wheel_flash_ms[4];
static BOOL s_wheel_flash_rev[4];

#define C_BG          RGB(255, 255, 255)
#define C_BODY        RGB(232, 234, 237)
#define C_BODY_EDGE   RGB(170, 174, 180)
#define C_TEXT        RGB(26, 26, 26)
#define C_TEXT_DIM    RGB(96, 96, 96)
#define C_GRID        RGB(225, 228, 232)

extern COLORREF kbdview_accent(void);
void kbdview_state_colors(unsigned st, COLORREF *fill, COLORREF *edge, COLORREF *text);

static int line_height(void)
{
    TEXTMETRICW tm;
    HDC dc = GetDC(NULL);
    HGDIOBJ old = SelectObject(dc, g_font);
    GetTextMetricsW(dc, &tm);
    SelectObject(dc, old);
    ReleaseDC(NULL, dc);
    return tm.tmHeight + SC(6);
}

void mouseview_clear(void)
{
    s_trail_n = s_trail_next = 0;
    ZeroMemory(s_wheel_flash_ms, sizeof(s_wheel_flash_ms));
    if (s_hwnd) InvalidateRect(s_hwnd, NULL, FALSE);
}

void mouseview_moved(void)
{
    if (g_ms.pos_x > TRAIL_RANGE || g_ms.pos_x < -TRAIL_RANGE ||
        g_ms.pos_y > TRAIL_RANGE || g_ms.pos_y < -TRAIL_RANGE) {
        g_ms.pos_x = g_ms.pos_y = 0;        /* wrap to the centre */
        s_trail_n = s_trail_next = 0;
    }
    s_trail[s_trail_next].x = g_ms.pos_x;
    s_trail[s_trail_next].y = g_ms.pos_y;
    s_trail_next = (s_trail_next + 1) % TRAIL_MAX;
    if (s_trail_n < TRAIL_MAX) s_trail_n++;
    s_dirty = TRUE;
}

void mouseview_wheel(int dir, BOOL reversal, unsigned long ms)
{
    s_wheel_flash_ms[dir] = ms ? ms : 1;
    s_wheel_flash_rev[dir] = reversal;
    if (s_hwnd) InvalidateRect(s_hwnd, NULL, FALSE);
}

/* called from a fast timer: repaint after movement at most ~30 times per second */
void mouseview_tick(unsigned long now)
{
    int i;
    BOOL flash = FALSE;
    for (i = 0; i < 4; i++)
        if (s_wheel_flash_ms[i] && now - s_wheel_flash_ms[i] > 250) { s_wheel_flash_ms[i] = 0; flash = TRUE; }
    if ((s_dirty || flash) && s_hwnd && IsWindowVisible(s_hwnd)) {
        s_dirty = FALSE;
        InvalidateRect(s_hwnd, NULL, FALSE);
    }
}

void mouseview_refresh(void)
{
    if (s_hwnd) InvalidateRect(s_hwnd, NULL, FALSE);
}

static void shape(HDC dc, int l, int t, int r, int b, int rad, COLORREF fill, COLORREF edge)
{
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, edge);
    SelectObject(dc, pen); SelectObject(dc, br);
    RoundRect(dc, l, t, r, b, rad, rad);
    SelectObject(dc, GetStockObject(NULL_PEN));
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    DeleteObject(br); DeleteObject(pen);
}

static void text_in(HDC dc, int l, int t, int r, int b, const WCHAR *s, COLORREF c, UINT fmt)
{
    RECT rc;
    rc.left = l; rc.top = t; rc.right = r; rc.bottom = b;
    SetTextColor(dc, c);
    DrawTextW(dc, s, -1, &rc, fmt | DT_SINGLELINE | DT_NOPREFIX);
}

static void draw_button(HDC dc, int ox, int oy, double s, int b, int l, int t, int r, int bt, int rad,
                        const WCHAR *label)
{
    COLORREF fill, edge, text;
    kbdview_state_colors(g_ms.state[b], &fill, &edge, &text);
    shape(dc, ox + (int)(l * s), oy + (int)(t * s), ox + (int)(r * s), oy + (int)(bt * s),
          (int)(rad * s), fill, edge);
    SelectObject(dc, s_font_big);
    text_in(dc, ox + (int)(l * s), oy + (int)(t * s), ox + (int)(r * s), oy + (int)(bt * s) - (int)(6 * s),
            label, text, DT_CENTER | DT_BOTTOM);
}

static void arrow(HDC dc, int cx, int cy, int sz, int dir, COLORREF fill, COLORREF edge)
{
    POINT p[3];
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, edge);
    switch (dir) {
    case MS_WHEEL_UP:
        p[0].x = cx; p[0].y = cy - sz; p[1].x = cx + sz; p[1].y = cy + sz; p[2].x = cx - sz; p[2].y = cy + sz; break;
    case MS_WHEEL_DOWN:
        p[0].x = cx; p[0].y = cy + sz; p[1].x = cx + sz; p[1].y = cy - sz; p[2].x = cx - sz; p[2].y = cy - sz; break;
    case MS_WHEEL_LEFT:
        p[0].x = cx - sz; p[0].y = cy; p[1].x = cx + sz; p[1].y = cy - sz; p[2].x = cx + sz; p[2].y = cy + sz; break;
    default:
        p[0].x = cx + sz; p[0].y = cy; p[1].x = cx - sz; p[1].y = cy - sz; p[2].x = cx - sz; p[2].y = cy + sz; break;
    }
    SelectObject(dc, pen); SelectObject(dc, br);
    Polygon(dc, p, 3);
    SelectObject(dc, GetStockObject(NULL_PEN));
    DeleteObject(br); DeleteObject(pen);
}

static void wheel_colors(int d, COLORREF *fill, COLORREF *edge)
{
    COLORREF text;
    unsigned st = 0;
    if (g_ms.wheel[d]) st |= KT_TESTED;
    if (s_wheel_flash_ms[d]) st |= s_wheel_flash_rev[d] ? KT_CHATTER : KT_HELD;
    if (st & KT_CHATTER) st &= ~KT_TESTED;
    kbdview_state_colors(st, fill, edge, &text);
}

static void draw_wheel_box(HDC dc, int x, int y, int w, int h)
{
    static const int dirs[4] = { MS_WHEEL_UP, MS_WHEEL_DOWN, MS_WHEEL_LEFT, MS_WHEEL_RIGHT };
    int cx = x + w / 2, cy = y + h / 2, sz = w / 9, off = w / 4, i;
    WCHAR buf[32];
    shape(dc, x, y, x + w, y + h, SC(10), RGB(248, 249, 250), C_BODY_EDGE);
    SelectObject(dc, g_font);
    text_in(dc, x, y + SC(4), x + w, y + SC(24), g_lang_de ? L"Mausrad" : L"Wheel", C_TEXT_DIM, DT_CENTER | DT_TOP);
    for (i = 0; i < 4; i++) {
        COLORREF fill, edge;
        int ax = cx, ay = cy + SC(8);
        int d = dirs[i];
        if (d == MS_WHEEL_UP) ay -= off;
        if (d == MS_WHEEL_DOWN) ay += off;
        if (d == MS_WHEEL_LEFT) ax -= off;
        if (d == MS_WHEEL_RIGHT) ax += off;
        wheel_colors(d, &fill, &edge);
        arrow(dc, ax, ay, sz, d, fill, edge);
        _snwprintf(buf, 32, L"%lu", g_ms.wheel[d]);
        buf[31] = 0;
        if (d == MS_WHEEL_UP || d == MS_WHEEL_DOWN)
            text_in(dc, ax + sz + SC(4), ay - SC(10), ax + sz + SC(60), ay + SC(10), buf, C_TEXT, DT_LEFT | DT_VCENTER);
        else
            text_in(dc, ax - SC(30), ay + sz, ax + SC(30), ay + sz + SC(20), buf, C_TEXT, DT_CENTER | DT_TOP);
    }
}

static void draw_trail(HDC dc, int x, int y, int w, int h)
{
    HPEN grid = CreatePen(PS_SOLID, 1, C_GRID), pen;
    int cx = x + w / 2, cy = y + h / 2, i, n;
    double sc = (double)(w < h ? w : h) / 2.0 / TRAIL_RANGE;
    POINT pts[TRAIL_MAX];
    shape(dc, x, y, x + w, y + h, SC(10), RGB(250, 250, 251), C_BODY_EDGE);
    SelectObject(dc, grid);
    MoveToEx(dc, x + SC(6), cy, NULL); LineTo(dc, x + w - SC(6), cy);
    MoveToEx(dc, cx, y + SC(6), NULL); LineTo(dc, cx, y + h - SC(6));
    SelectObject(dc, GetStockObject(NULL_PEN));
    DeleteObject(grid);

    SelectObject(dc, g_font);
    text_in(dc, x + SC(10), y + SC(6), x + w - SC(10), y + SC(26), S(S_M_TRAIL), C_TEXT_DIM, DT_LEFT | DT_TOP);
    {
        /* DPI measurement */
        WCHAR d[300];
        RECT dr;
        d[0] = 0;
        if (g_ms.dpi_state == 1) _snwprintf(d, 300, S(S_DPI_ARMED), MS_DPI_CM);
        else if (g_ms.dpi_state == 2) {
            long ax = g_ms.dpi_x < 0 ? -g_ms.dpi_x : g_ms.dpi_x, ay = g_ms.dpi_y < 0 ? -g_ms.dpi_y : g_ms.dpi_y;
            _snwprintf(d, 300, S(S_DPI_RUNNING), ax > ay ? ax : ay, MS_DPI_CM);
        } else if (g_ms.dpi) _snwprintf(d, 300, S(S_DPI_RESULT), g_ms.dpi, g_ms.dpi_counts, MS_DPI_CM);
        d[299] = 0;
        if (d[0]) {
            dr.left = x + SC(10); dr.right = x + w - SC(10);
            dr.top = y + SC(28); dr.bottom = y + SC(90);
            SetTextColor(dc, RGB(0, 90, 158));
            DrawTextW(dc, d, -1, &dr, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
        }
    }

    n = s_trail_n;
    for (i = 0; i < n; i++) {
        int k = (s_trail_next - n + i + TRAIL_MAX) % TRAIL_MAX;
        pts[i].x = cx + (int)(s_trail[k].x * sc);
        pts[i].y = cy + (int)(s_trail[k].y * sc);
    }
    if (n > 1) {
        pen = CreatePen(PS_SOLID, SC(2), kbdview_accent());
        SelectObject(dc, pen);
        Polyline(dc, pts, n);
        SelectObject(dc, GetStockObject(NULL_PEN));
        DeleteObject(pen);
    }
    SelectObject(dc, g_font);
    {
        RECT hr;
        hr.left = x + SC(10); hr.right = x + w - SC(10);
        hr.top = y + h - SC(48); hr.bottom = y + h - SC(6);
        SetTextColor(dc, C_TEXT_DIM);
        DrawTextW(dc, S(S_M_HINT), -1, &hr, DT_LEFT | DT_BOTTOM | DT_WORDBREAK | DT_NOPREFIX);
    }
    {
        int px = n ? pts[n - 1].x : cx, py = n ? pts[n - 1].y : cy, r = SC(5);
        shape(dc, px - r, py - r, px + r, py + r, r * 2, kbdview_accent(), kbdview_accent());
    }
}

static int text_at(HDC dc, int x, int y, int h, const WCHAR *s, COLORREF c)
{
    SIZE sz;
    text_in(dc, x, y, x + 4000, y + h, s, c, DT_LEFT | DT_VCENTER);
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    return x + sz.cx;
}

static void draw_info(HDC dc, int x0, int y, int h)
{
    static const WCHAR *bn[MS_BUTTONS] = { L"L", L"R", L"M", L"X1", L"X2" };
    WCHAR buf[256];
    int x = x0, i, sep = SC(24);
    SelectObject(dc, g_font);
    x = text_at(dc, x, y, h, S(S_M_CLICKS), C_TEXT) + SC(6);
    for (i = 0; i < MS_BUTTONS; i++) {
        _snwprintf(buf, 256, L"%s %lu", bn[i], g_ms.presses[i]);
        buf[255] = 0;
        x = text_at(dc, x, y, h, buf, (g_ms.state[i] & KT_CHATTER) ? RGB(197, 15, 31) : C_TEXT) + SC(12);
    }
    x += sep - SC(12);
    _snwprintf(buf, 256, S(S_M_CHATTER), g_ms.chatter_events); buf[255] = 0;
    text_at(dc, x, y, h, buf, g_ms.chatter_events ? RGB(197, 15, 31) : C_TEXT);

    y += h;
    _snwprintf(buf, 256, S(S_M_WHEEL), g_ms.wheel[0], g_ms.wheel[1], g_ms.wheel[2], g_ms.wheel[3]);
    buf[255] = 0;
    x = text_at(dc, x0, y, h, buf, C_TEXT) + sep;
    _snwprintf(buf, 256, S(S_M_REVERSALS), g_ms.reversals); buf[255] = 0;
    x = text_at(dc, x, y, h, buf, g_ms.reversals ? RGB(197, 15, 31) : C_TEXT) + sep;
    _snwprintf(buf, 256, S(S_M_SENSORSTAT), g_ms.jumps, g_ms.dropouts); buf[255] = 0;
    text_at(dc, x, y, h, buf, (g_ms.jumps || g_ms.dropouts) ? RGB(197, 15, 31) : C_TEXT);

    y += h;
    _snwprintf(buf, 256, S(S_M_RATE), g_ms.rate_hz, g_ms.rate_max); buf[255] = 0;
    x = text_at(dc, x0, y, h, buf, C_TEXT) + sep;
    _snwprintf(buf, 256, S(S_M_MOVE), g_ms.sum_x, g_ms.sum_y, g_ms.dist); buf[255] = 0;
    text_at(dc, x, y, h, buf, C_TEXT_DIM);
}

static void paint(HWND hwnd)
{
    PAINTSTRUCT ps;
    RECT rc;
    HDC dc = BeginPaint(hwnd, &ps), mem;
    HBITMAP bmp;
    HGDIOBJ oldbmp;
    int lh = line_height(), info_h = 3 * lh + SC(8), pad = SC(8);
    int area_h, mw, mh, ox, oy, wbx, trail_x, trail_w;
    double s;

    GetClientRect(hwnd, &rc);
    mem = CreateCompatibleDC(dc);
    bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
    oldbmp = SelectObject(mem, bmp);
    SetBkMode(mem, TRANSPARENT);
    {
        HBRUSH bg = CreateSolidBrush(C_BG);
        FillRect(mem, &rc, bg);
        DeleteObject(bg);
    }

    area_h = rc.bottom - info_h - 2 * pad;
    if (area_h < SC(80)) area_h = SC(80);
    /* mouse drawing: 100 x 170 units plus side buttons */
    s = (double)(area_h - SC(10)) / 172.0;
    mh = (int)(170 * s);
    mw = (int)(100 * s);
    ox = pad + SC(40);
    oy = pad + (area_h - mh) / 2;

    if ((int)(s * 26) != s_font_px) {
        LOGFONTW lf;
        if (s_font_big) DeleteObject(s_font_big);
        GetObjectW(g_font, sizeof(lf), &lf);
        lf.lfHeight = -(int)(s * 26 > 10 ? s * 26 : 10);
        lf.lfWeight = FW_SEMIBOLD;
        lf.lfQuality = CLEARTYPE_QUALITY;
        s_font_big = CreateFontIndirectW(&lf);
        s_font_px = (int)(s * 26);
    }

    /* body */
    shape(mem, ox, oy, ox + mw, oy + mh, (int)(95 * s), C_BODY, C_BODY_EDGE);
    draw_button(mem, ox, oy, s, 3, -10, 104, 4, 128, 8, L"");
    draw_button(mem, ox, oy, s, 4, -10, 76, 4, 100, 8, L"");
    draw_button(mem, ox, oy, s, 0, 4, 4, 49, 74, 40, L"L");
    draw_button(mem, ox, oy, s, 1, 51, 4, 96, 74, 40, L"R");
    draw_button(mem, ox, oy, s, 2, 40, 14, 60, 54, 14, L"");
    {
        /* wheel ridges */
        HPEN p = CreatePen(PS_SOLID, 1, C_BODY_EDGE);
        int i;
        SelectObject(mem, p);
        for (i = 0; i < 5; i++) {
            int yy = oy + (int)((20 + i * 7) * s);
            MoveToEx(mem, ox + (int)(44 * s), yy, NULL);
            LineTo(mem, ox + (int)(56 * s), yy);
        }
        SelectObject(mem, GetStockObject(NULL_PEN));
        DeleteObject(p);
    }
    SelectObject(mem, g_font);
    text_in(mem, ox - SC(40), oy + (int)(76 * s), ox - (int)(12 * s), oy + (int)(100 * s), L"X2", C_TEXT_DIM, DT_RIGHT | DT_VCENTER);
    text_in(mem, ox - SC(40), oy + (int)(104 * s), ox - (int)(12 * s), oy + (int)(128 * s), L"X1", C_TEXT_DIM, DT_RIGHT | DT_VCENTER);
    text_in(mem, ox + (int)(30 * s), oy + (int)(56 * s), ox + (int)(70 * s), oy + (int)(72 * s), L"M", C_TEXT_DIM, DT_CENTER | DT_VCENTER);

    /* wheel box */
    wbx = ox + mw + SC(30);
    draw_wheel_box(mem, wbx, oy, SC(150), mh < SC(220) ? mh : SC(220));

    /* trail pad fills the rest */
    trail_x = wbx + SC(150) + SC(30);
    trail_w = rc.right - trail_x - pad;
    if (trail_w > SC(120)) draw_trail(mem, trail_x, pad, trail_w, area_h);

    /* hint + statistics */
    SelectObject(mem, g_font);
    draw_info(mem, pad + SC(8), pad + area_h + SC(4), lh);
    (void)ps;

    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldbmp);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK mouse_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        paint(hwnd);
        return 0;
    case WM_SIZE:
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    /* clicks and wheel are only test input here */
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN:
    case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_XBUTTONUP:
    case WM_MOUSEWHEEL: case 0x020E /* WM_MOUSEHWHEEL */:
    case WM_CONTEXTMENU:
        return msg == WM_XBUTTONDOWN || msg == WM_XBUTTONUP ? TRUE : 0;
    case WM_MOUSEMOVE:
        mouse_cursor_move((short)LOWORD(lp), (short)HIWORD(lp));
        return 0;
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_CROSS));
        return TRUE;
    case WM_KEYDOWN: case WM_KEYUP: case WM_SYSKEYDOWN: case WM_SYSKEYUP:
    case WM_CHAR: case WM_SYSCHAR:
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

HWND mouseview_create(HWND parent, int id)
{
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = mouse_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_CROSS);
    wc.lpszClassName = L"RktMouseView";
    RegisterClassW(&wc);
    s_hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_CHILD, 0, 0, 10, 10, parent,
                             (HMENU)(INT_PTR)id, wc.hInstance, NULL);
    return s_hwnd;
}

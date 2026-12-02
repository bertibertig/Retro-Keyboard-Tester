/* kbdview.c - on-screen keyboard and statistics, Windows 10 flat style */
#include "app.h"
#include <wchar.h>

static HWND s_hwnd;
static HFONT s_font_key, s_font_key_big, s_font_key_tiny, s_font_small;
static int s_font_unit = -1;
static COLORREF s_accent = RGB(0, 120, 215);
static int s_blink;                 /* blink phase for untested keys */

/* looks ("themes") */
typedef struct {
    const WCHAR *name_en, *name_de;
    COLORREF bg, plate, plate_edge, key, key_mod, key_edge, key_shadow, text, text_dim;
    COLORREF ok_fill, ok_edge, ok_text, bad_fill, bad_edge;
    COLORREF held;          /* CLR_INVALID = Windows accent colour */
    int radius;             /* corner radius in 1/10 unit, 0 = square */
    int bevel;              /* Windows 9x style 3D keys */
    const WCHAR *face;      /* key font, NULL = UI font */
} Theme;

static const Theme s_themes[] = {
    { L"Flat (Windows 10)", L"Flach (Windows 10)",
      RGB(255, 255, 255), RGB(232, 234, 237), RGB(208, 211, 216), RGB(255, 255, 255), RGB(255, 255, 255),
      RGB(150, 150, 150), RGB(190, 193, 198), RGB(26, 26, 26), RGB(96, 96, 96),
      RGB(223, 246, 221), RGB(16, 124, 16), RGB(14, 80, 14), RGB(253, 231, 233), RGB(197, 15, 31),
      CLR_INVALID, 12, 0, NULL },
    { L"IBM Model M (beige)", L"IBM Model M (beige)",
      RGB(238, 236, 228), RGB(205, 200, 186), RGB(165, 160, 146), RGB(238, 236, 228), RGB(178, 178, 172),
      RGB(130, 128, 120), RGB(140, 136, 125), RGB(38, 38, 38), RGB(96, 92, 86),
      RGB(206, 230, 196), RGB(60, 120, 50), RGB(30, 70, 25), RGB(245, 210, 200), RGB(170, 40, 30),
      RGB(62, 82, 132), 5, 0, L"Arial" },
    { L"Cherry (black)", L"Cherry (schwarz)",
      RGB(32, 33, 36), RGB(18, 18, 20), RGB(64, 64, 68), RGB(48, 48, 51), RGB(40, 40, 43),
      RGB(86, 86, 92), RGB(8, 8, 8), RGB(236, 236, 236), RGB(165, 165, 170),
      RGB(26, 72, 40), RGB(90, 200, 110), RGB(175, 240, 185), RGB(92, 26, 32), RGB(255, 100, 100),
      CLR_INVALID, 8, 0, NULL },
    { L"Classic (Windows 9x)", L"Klassisch (Windows 9x)",
      RGB(192, 192, 192), RGB(192, 192, 192), RGB(128, 128, 128), RGB(192, 192, 192), RGB(192, 192, 192),
      RGB(0, 0, 0), RGB(128, 128, 128), RGB(0, 0, 0), RGB(64, 64, 64),
      RGB(170, 220, 170), RGB(0, 128, 0), RGB(0, 64, 0), RGB(255, 190, 190), RGB(192, 0, 0),
      RGB(0, 0, 128), 0, 1, L"Microsoft Sans Serif" }
};
#define N_THEMES ((int)(sizeof(s_themes) / sizeof(s_themes[0])))
static const Theme *s_th = &s_themes[0];

#define C_BG          (s_th->bg)
#define C_PLATE       (s_th->plate)
#define C_PLATE_EDGE  (s_th->plate_edge)
#define C_KEY         (s_th->key)
#define C_KEY_EDGE    (s_th->key_edge)
#define C_KEY_SHADOW  (s_th->key_shadow)
#define C_TEXT        (s_th->text)
#define C_TEXT_DIM    (s_th->text_dim)
#define C_OK_FILL     (s_th->ok_fill)
#define C_OK_EDGE     (s_th->ok_edge)
#define C_BAD_FILL    (s_th->bad_fill)
#define C_BAD_EDGE    (s_th->bad_edge)
#define C_HELD        (s_th->held == CLR_INVALID ? s_accent : s_th->held)
#define C_LED_ON      RGB(60, 210, 60)
#define C_LED_OFF     RGB(200, 200, 200)
/* the wizard banner always uses light colours */
#define B_TEXT        RGB(26, 26, 26)
#define B_OK_FILL     RGB(223, 246, 221)
#define B_OK_EDGE     RGB(16, 124, 16)
#define B_BAD_FILL    RGB(253, 231, 233)
#define B_BAD_EDGE    RGB(197, 15, 31)

int kbdview_theme_count(void) { return N_THEMES; }
const WCHAR *kbdview_theme_name(int i) { return g_lang_de ? s_themes[i].name_de : s_themes[i].name_en; }
void kbdview_set_theme(int i)
{
    s_th = &s_themes[i >= 0 && i < N_THEMES ? i : 0];
    s_font_unit = -1;
    if (s_hwnd) InvalidateRect(s_hwnd, NULL, FALSE);
}

typedef struct {
    double unit;        /* pixels per quarter key */
    int ox, oy;         /* origin of the key area */
    RECT plate;
    int info_y;         /* top of the statistics area */
    int line_h;
    RECT banner;        /* wizard banner, empty if none */
} Geo;

static RECT s_btn[3];   /* banner buttons (client coordinates) */
static int s_nbtn;
static int s_btn_hot = -1;

static Geo s_geo;
static int s_geo_valid;

typedef HRESULT (WINAPI *PFN_DwmColor)(DWORD *, BOOL *);

static void load_accent(void)
{
    HMODULE m = LoadLibraryW(L"dwmapi.dll");
    if (m) {
        PFN_DwmColor f = (PFN_DwmColor)(void *)GetProcAddress(m, "DwmGetColorizationColor");
        DWORD c;
        BOOL opaque;
        if (f && SUCCEEDED(f(&c, &opaque))) {
            int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
            /* ignore very light or very dark colours, they make bad highlights */
            int lum = (r * 299 + g * 587 + b * 114) / 1000;
            if (lum > 40 && lum < 180) s_accent = RGB(r, g, b);
        }
    }
}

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

static int info_height(void)
{
    return 4 * line_height() + SC(8);
}

static int banner_height(void)
{
    return wizard_active() ? 2 * line_height() + SC(16) : 0;
}

#define PAD 8       /* outer padding, scaled */
#define PLATE 4     /* plate margin in quarter units * unit / 4 */
#define MAX_UNIT 15.0

int kbdview_preferred_height(int width)
{
    const Geometry *g = g_layout->geo;
    double unit = (double)(width - 2 * SC(PAD)) / (g->w + 2);
    if (unit > SC(MAX_UNIT)) unit = SC(MAX_UNIT);
    return (int)(unit * (g->h + 2)) + 2 * SC(PAD) + info_height() + banner_height();
}

static void geo_calc(const RECT *rc, Geo *o)
{
    const Geometry *g = g_layout->geo;
    int w = rc->right - 2 * SC(PAD);
    int bh = banner_height();
    int h = rc->bottom - 2 * SC(PAD) - info_height() - bh;
    double ux = (double)w / (g->w + 2), uy = (double)h / (g->h + 2);
    int pw, ph;
    o->unit = ux < uy ? ux : uy;
    if (o->unit > SC(MAX_UNIT)) o->unit = SC(MAX_UNIT);
    if (o->unit < 2) o->unit = 2;
    pw = (int)(o->unit * (g->w + 2));
    ph = (int)(o->unit * (g->h + 2));
    o->plate.left = (rc->right - pw) / 2;
    SetRectEmpty(&o->banner);
    if (bh) {
        o->banner.left = SC(PAD);
        o->banner.top = SC(PAD);
        o->banner.right = rc->right - SC(PAD);
        o->banner.bottom = SC(PAD) + bh - SC(6);
    }
    o->plate.top = SC(PAD) + bh;
    o->plate.right = o->plate.left + pw;
    o->plate.bottom = o->plate.top + ph;
    o->ox = o->plate.left + (int)o->unit;
    o->oy = o->plate.top + (int)o->unit;
    o->line_h = line_height();
    o->info_y = o->plate.bottom + SC(8);
}

static void make_fonts(int unit)
{
    LOGFONTW lf;
    if (unit == s_font_unit && s_font_key) return;
    if (s_font_key) DeleteObject(s_font_key);
    if (s_font_key_big) DeleteObject(s_font_key_big);
    if (s_font_key_tiny) DeleteObject(s_font_key_tiny);
    GetObjectW(g_font, sizeof(lf), &lf);
    lf.lfQuality = CLEARTYPE_QUALITY;
    if (s_th->face) lstrcpynW(lf.lfFaceName, s_th->face, LF_FACESIZE);
    lf.lfHeight = -(unit * 11 / 10 > 6 ? unit * 11 / 10 : 6);
    s_font_key = CreateFontIndirectW(&lf);
    lf.lfHeight = -(unit * 17 / 10 > 8 ? unit * 17 / 10 : 8);
    s_font_key_big = CreateFontIndirectW(&lf);
    lf.lfHeight = -(unit * 8 / 10 > 6 ? unit * 8 / 10 : 6);
    s_font_key_tiny = CreateFontIndirectW(&lf);
    s_font_unit = unit;
}

void kbdview_fonts_changed(void)
{
    LOGFONTW lf;
    s_font_unit = -1;
    if (s_font_small) DeleteObject(s_font_small);
    GetObjectW(g_font, sizeof(lf), &lf);
    lf.lfHeight = lf.lfHeight * 85 / 100;
    s_font_small = CreateFontIndirectW(&lf);
    if (s_hwnd) InvalidateRect(s_hwnd, NULL, FALSE);
}

static void key_colors(unsigned st, COLORREF *fill, COLORREF *edge, COLORREF *text)
{
    if (st & KT_HELD) {
        *fill = C_HELD; *edge = C_HELD; *text = RGB(255, 255, 255);
    } else if (st & (KT_CHATTER | KT_DEFECT)) {
        *fill = C_BAD_FILL; *edge = C_BAD_EDGE; *text = C_BAD_EDGE;
    } else if (st & KT_TESTED) {
        *fill = C_OK_FILL; *edge = C_OK_EDGE; *text = s_th->ok_text;
    } else {
        *fill = C_KEY; *edge = C_KEY_EDGE; *text = C_TEXT;
    }
}

COLORREF kbdview_accent(void)
{
    return s_accent;
}

void kbdview_state_colors(unsigned st, COLORREF *fill, COLORREF *edge, COLORREF *text)
{
    key_colors(st, fill, edge, text);
}

static void draw_label(HDC dc, const RECT *r, const WCHAR *label, COLORREF color)
{
    RECT tr = *r, calc;
    int big = (wcschr(label, L'\n') == NULL && wcslen(label) <= 2);
    int h;
    SetTextColor(dc, color);
    SelectObject(dc, big ? s_font_key_big : s_font_key);
    InflateRect(&tr, -2, -1);
    calc = tr;
    DrawTextW(dc, label, -1, &calc, DT_CENTER | DT_CALCRECT | DT_NOPREFIX);
    if (!big && calc.right - calc.left > tr.right - tr.left) {
        /* long words ("Print Screen", "Delete"): smaller font */
        SelectObject(dc, s_font_key_tiny);
        calc = tr;
        DrawTextW(dc, label, -1, &calc, DT_CENTER | DT_CALCRECT | DT_NOPREFIX);
    }
    h = calc.bottom - calc.top;
    tr.top += ((tr.bottom - tr.top) - h) / 2;
    DrawTextW(dc, label, -1, &tr, DT_CENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
}

/* keys drawn in the darker "modifier" colour of two-tone keyboards */
static int is_mod_key(const KeyGeo *k)
{
    unsigned id = k->id;
    if (k->w != 4 || k->h != 4 || k->w2) return 1;
    if (id >= 0x02 && id <= 0x0D) return 0;
    if (id >= 0x10 && id <= 0x1B) return 0;
    if (id >= 0x1E && id <= 0x29) return 0;
    if (id >= 0x2B && id <= 0x35) return 0;
    if (id == 0x56) return 0;
    if (id >= 0x47 && id <= 0x53 && id != 0x4A && id != 0x4E) return 0;
    return 1;
}

static void draw_key(HDC dc, const Geo *g, const KeyGeo *k, unsigned st, int hl)
{
    COLORREF fill, edge, text;
    int gap = (int)(g->unit * 0.35 + 0.5);
    int rad = (int)(g->unit * s_th->radius / 10);
    int sh = g->unit >= 8 ? 2 : 1;
    HPEN pen, spen;
    HBRUSH br, sbr;
    RECT r;
    WCHAR label[64];

    key_colors(st, &fill, &edge, &text);
    if (!(st & (KT_HELD | KT_TESTED | KT_CHATTER | KT_DEFECT)) && is_mod_key(k)) fill = s_th->key_mod;
    if (g_set.blink && s_blink && !(st & (KT_TESTED | KT_HELD | KT_DEFECT))) {
        fill = RGB(255, 236, 200);
        edge = RGB(230, 120, 0);
    }
    if (hl && !(st & KT_HELD)) {
        /* key the current wizard step asks for */
        fill = RGB(204, 228, 247);
        edge = s_accent;
        text = C_TEXT;
    }
    pen = CreatePen(PS_SOLID, (hl || (g_set.blink && s_blink && !(st & KT_TESTED))) ? 2 : 1, edge);
    br = CreateSolidBrush(fill);
    spen = CreatePen(PS_SOLID, 1, C_KEY_SHADOW);
    sbr = CreateSolidBrush(C_KEY_SHADOW);

    r.left = g->ox + (int)(k->x * g->unit) + gap;
    r.top = g->oy + (int)(k->y * g->unit) + gap;
    r.right = g->ox + (int)((k->x + k->w) * g->unit) - gap;
    r.bottom = g->oy + (int)((k->y + k->h) * g->unit) - gap;

    if (k->w2) {
        /* L-shaped key (ISO/AT Enter): both parts share the right edge */
        POINT p[6];
        int x1 = g->ox + (int)(k->x * g->unit) + gap;
        int x2 = g->ox + (int)(k->x2 * g->unit) + gap;
        int y2 = g->oy + (int)(k->y2 * g->unit);
        int bot = g->oy + (int)((k->y2 + k->h2) * g->unit) - gap;
        int step = (k->x2 > k->x) ? y2 - gap : y2 + gap;
        int i;
        p[0].x = x1;      p[0].y = r.top;
        p[1].x = r.right; p[1].y = r.top;
        p[2].x = r.right; p[2].y = bot;
        p[3].x = x2;      p[3].y = bot;
        p[4].x = x2;      p[4].y = step;
        p[5].x = x1;      p[5].y = step;
        for (i = 0; i < 6; i++) p[i].y += sh;
        SelectObject(dc, spen); SelectObject(dc, sbr);
        Polygon(dc, p, 6);
        for (i = 0; i < 6; i++) p[i].y -= sh;
        SelectObject(dc, pen); SelectObject(dc, br);
        Polygon(dc, p, 6);
        r.left = (x1 > x2 ? x1 : x2);
        r.bottom = (k->x2 > k->x) ? step : bot;
        if (k->x2 < k->x) r.top = step;
    } else if (s_th->bevel) {
        /* Windows 9x: raised 3D button, pressed = sunken */
        RECT e = r;
        FillRect(dc, &r, br);
        DrawEdge(dc, &e, (st & KT_HELD) ? EDGE_SUNKEN : EDGE_RAISED, BF_RECT);
        if (hl || (st & (KT_TESTED | KT_CHATTER | KT_DEFECT))) {
            /* coloured frame inside the bevel */
            HPEN fp = CreatePen(PS_SOLID, hl ? 2 : 1, edge);
            InflateRect(&e, -3, -3);
            SelectObject(dc, fp);
            SelectObject(dc, GetStockObject(NULL_BRUSH));
            Rectangle(dc, e.left, e.top, e.right, e.bottom);
            SelectObject(dc, GetStockObject(NULL_PEN));
            DeleteObject(fp);
        }
        if (st & KT_HELD) OffsetRect(&r, 1, 1);
    } else {
        SelectObject(dc, spen); SelectObject(dc, sbr);
        RoundRect(dc, r.left, r.top + sh, r.right, r.bottom + sh, rad, rad);
        SelectObject(dc, pen); SelectObject(dc, br);
        RoundRect(dc, r.left, r.top, r.right, r.bottom, rad, rad);
    }

    key_label(k->id, label, 64);
    draw_label(dc, &r, label, text);

    if (st & KT_DEFECT) {
        HPEN xp = CreatePen(PS_SOLID, 2, C_BAD_EDGE);
        int in = (int)(g->unit * 0.6);
        SelectObject(dc, xp);
        MoveToEx(dc, r.left + in, r.top + in, NULL); LineTo(dc, r.right - in, r.bottom - in);
        MoveToEx(dc, r.right - in, r.top + in, NULL); LineTo(dc, r.left + in, r.bottom - in);
        SelectObject(dc, GetStockObject(NULL_PEN));
        DeleteObject(xp);
    }

    SelectObject(dc, GetStockObject(NULL_PEN));
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    DeleteObject(pen); DeleteObject(br); DeleteObject(spen); DeleteObject(sbr);
}

static void draw_led(HDC dc, int x, int y, int d, BOOL on, const WCHAR *label)
{
    HBRUSH br = CreateSolidBrush(on ? C_LED_ON : C_LED_OFF);
    HPEN pen = CreatePen(PS_SOLID, 1, on ? RGB(30, 150, 30) : RGB(160, 160, 160));
    RECT tr;
    SelectObject(dc, pen); SelectObject(dc, br);
    Ellipse(dc, x, y, x + d, y + d);
    SelectObject(dc, GetStockObject(NULL_PEN));
    DeleteObject(br); DeleteObject(pen);
    SetTextColor(dc, C_TEXT_DIM);
    SelectObject(dc, s_font_small);
    tr.left = x + d + d / 2; tr.top = y - d; tr.right = tr.left + 200; tr.bottom = y + 2 * d;
    DrawTextW(dc, label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

static void draw_leds(HDC dc, int x, int y, int span, int d)
{
    draw_led(dc, x, y, d, (GetKeyState(VK_NUMLOCK) & 1) != 0, L"Num");
    draw_led(dc, x + span, y, d, (GetKeyState(VK_CAPITAL) & 1) != 0, L"Caps");
    draw_led(dc, x + 2 * span, y, d, (GetKeyState(VK_SCROLL) & 1) != 0, L"Scroll");
}

/* draws text at x and returns the new x */
static int text_at(HDC dc, int x, int y, int h, const WCHAR *s, COLORREF c)
{
    RECT r;
    SIZE sz;
    SetTextColor(dc, c);
    r.left = x; r.top = y; r.right = x + 4000; r.bottom = y + h;
    DrawTextW(dc, s, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    return x + sz.cx;
}

static int swatch(HDC dc, int x, int y, int h, unsigned st, const WCHAR *label)
{
    COLORREF fill, edge, text;
    HBRUSH br;
    HPEN pen;
    int s = h / 2;
    key_colors(st, &fill, &edge, &text);
    br = CreateSolidBrush(fill);
    pen = CreatePen(PS_SOLID, 1, edge);
    SelectObject(dc, pen); SelectObject(dc, br);
    RoundRect(dc, x, y + (h - s) / 2, x + s, y + (h - s) / 2 + s, 4, 4);
    SelectObject(dc, GetStockObject(NULL_PEN));
    DeleteObject(br); DeleteObject(pen);
    return text_at(dc, x + s + SC(4), y, h, label, C_TEXT_DIM) + SC(12);
}

static void draw_info(HDC dc, const Geo *g, const RECT *rc)
{
    WCHAR buf[512], name[64];
    int x = g->plate.left, y = g->info_y, h = g->line_h;
    int i, tested = 0, total = g_layout->geo->count, n;
    int sep = SC(24);
    const KtState *kt = &g_kt;

    for (i = 0; i < total; i++)
        if (kt_state(kt, g_layout->geo->keys[i].id) & KT_TESTED) tested++;

    SelectObject(dc, g_font);
    /* line 1: counters + legend */
    _snwprintf(buf, 512, S(S_TESTED), tested, total); buf[511] = 0;
    x = text_at(dc, x, y, h, buf, tested == total ? C_OK_EDGE : C_TEXT) + sep;
    _snwprintf(buf, 512, S(S_HELD), kt->held); buf[511] = 0;
    x = text_at(dc, x, y, h, buf, C_TEXT) + sep;
    _snwprintf(buf, 512, S(S_MAXHELD), kt->max_held); buf[511] = 0;
    x = text_at(dc, x, y, h, buf, C_TEXT) + sep;
    _snwprintf(buf, 512, S(S_CHATTER), kt->chatter_events); buf[511] = 0;
    x = text_at(dc, x, y, h, buf, kt->chatter_events ? C_BAD_EDGE : C_TEXT) + sep;
    {
        int d = 0;
        for (i = 0; i < KC_INDEX_COUNT; i++) if (kt->key[i].state & KT_DEFECT) d++;
        if (d) {
            _snwprintf(buf, 512, S(S_DEFECTS), d); buf[511] = 0;
            x = text_at(dc, x, y, h, buf, C_BAD_EDGE) + sep;
        }
    }

    SelectObject(dc, s_font_small);
    {
        int lx = g->plate.right - SC(400);
        if (lx < x) lx = x;
        lx = swatch(dc, lx, y, h, 0, S(S_LEG_UNTESTED));
        lx = swatch(dc, lx, y, h, KT_HELD, S(S_LEG_HELD));
        lx = swatch(dc, lx, y, h, KT_TESTED, S(S_LEG_TESTED));
        lx = swatch(dc, lx, y, h, KT_CHATTER, S(S_LEG_CHATTER));
        swatch(dc, lx, y, h, KT_DEFECT, S(S_LEG_DEFECT));
    }

    /* line 2: held keys and typematic */
    y += h;
    SelectObject(dc, g_font);
    lstrcpynW(buf, S(S_HELDKEYS), 512);
    n = 0;
    for (i = 0; i < KC_INDEX_COUNT; i++) {
        if (kt->key[i].state & KT_HELD) {
            if (n++) lstrcatW(buf, L" + ");
            key_name(kc_from_index(i), name, 64);
            if (wcslen(buf) + wcslen(name) < 480) lstrcatW(buf, name);
        }
    }
    if (!n) lstrcatW(buf, L"–");
    x = text_at(dc, g->plate.left, y, h, buf, C_TEXT) + sep * 2;
    {
        unsigned long held_ms;
        unsigned hung = kt_hung(kt, app_now_ms(), 5000, &held_ms);
        if (hung) {
            WCHAR line[160];
            key_name(hung, name, 64);
            _snwprintf(line, 160, S(S_HUNG), name, held_ms / 1000);
            line[159] = 0;
            x = text_at(dc, x, y, h, line, C_BAD_EDGE) + sep * 2;
        }
    }
    if (kt->tm_id) {
        WCHAR line[256];
        key_name(kt->tm_id, name, 64);
        _snwprintf(line, 256, S(S_TYPEMATIC), name, kt->tm_delay,
                   kt->tm_rate10 / 10, kt->tm_rate10 % 10);
        line[255] = 0;
        if (x < g->plate.left + (g->plate.right - g->plate.left) / 2)
            x = g->plate.left + (g->plate.right - g->plate.left) / 2;
        text_at(dc, x, y, h, line, C_TEXT_DIM);
    }

    /* line 3: keys that are not on the layout, plus LEDs if the layout has no place for them */
    y += h;
    x = text_at(dc, g->plate.left, y, h, S(S_EXTRA), C_TEXT) + SC(8);
    if (!g_nextra) x = text_at(dc, x, y, h, L"–", C_TEXT_DIM);
    SelectObject(dc, s_font_small);
    for (i = 0; i < g_nextra; i++) {
        COLORREF fill, edge, text;
        HBRUSH br;
        HPEN pen;
        SIZE sz;
        RECT r;
        key_name(g_extra[i], name, 64);
        GetTextExtentPoint32W(dc, name, (int)wcslen(name), &sz);
        if (x + sz.cx + SC(12) > g->plate.right - SC(200)) break;
        key_colors(kt_state(kt, g_extra[i]) | KT_TESTED, &fill, &edge, &text);
        if (kt_state(kt, g_extra[i]) & KT_HELD) key_colors(KT_HELD, &fill, &edge, &text);
        br = CreateSolidBrush(fill);
        pen = CreatePen(PS_SOLID, 1, edge);
        SelectObject(dc, pen); SelectObject(dc, br);
        r.left = x; r.top = y + SC(2); r.right = x + sz.cx + SC(10); r.bottom = y + h - SC(2);
        RoundRect(dc, r.left, r.top, r.right, r.bottom, SC(6), SC(6));
        SelectObject(dc, GetStockObject(NULL_PEN));
        DeleteObject(br); DeleteObject(pen);
        SetTextColor(dc, text);
        DrawTextW(dc, name, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        x = r.right + SC(6);
    }
    if (g_layout->geo->led_x == 0xFF) {
        int d = SC(9);
        draw_leds(dc, g->plate.right - SC(190), y + (h - d) / 2, SC(62), d);
    }

    /* line 4: scan rate estimate */
    y += h;
    SelectObject(dc, g_font);
    wizard_scanrate_text(buf, 512, app_scan_dev_ps2());
    text_at(dc, g->plate.left, y, h, buf, C_TEXT_DIM);
    (void)rc;
}

static void draw_banner(HDC dc, const Geo *g)
{
    WzBanner b;
    RECT r = g->banner, tr;
    COLORREF edge, fill;
    HBRUSH br;
    HPEN pen;
    int i, x, bh, pad = SC(10);
    s_nbtn = 0;
    if (IsRectEmpty(&r) || !wizard_banner(&b)) return;
    edge = b.tone == 1 ? B_OK_EDGE : b.tone == 2 ? B_BAD_EDGE : s_accent;
    fill = b.tone == 1 ? B_OK_FILL : b.tone == 2 ? B_BAD_FILL : RGB(229, 241, 251);
    br = CreateSolidBrush(fill);
    pen = CreatePen(PS_SOLID, 1, edge);
    SelectObject(dc, pen); SelectObject(dc, br);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, SC(8), SC(8));
    DeleteObject(br);
    /* accent bar on the left */
    br = CreateSolidBrush(edge);
    tr = r; tr.right = tr.left + SC(5);
    FillRect(dc, &tr, br);
    DeleteObject(br);

    /* buttons from the right */
    SelectObject(dc, g_font);
    bh = g->line_h + SC(4);
    x = r.right - pad;
    for (i = b.nbtn - 1; i >= 0; i--) {
        SIZE sz;
        RECT br2;
        GetTextExtentPoint32W(dc, b.btn[i], (int)wcslen(b.btn[i]), &sz);
        br2.right = x;
        br2.left = x - sz.cx - SC(24);
        br2.top = r.top + (r.bottom - r.top - bh) / 2;
        br2.bottom = br2.top + bh;
        s_btn[i] = br2;
        {
            BOOL primary = (i == 0);
            HBRUSH bb = CreateSolidBrush(primary ? edge : (s_btn_hot == i ? RGB(229, 229, 229) : RGB(255, 255, 255)));
            HPEN bp = CreatePen(PS_SOLID, 1, primary ? edge : RGB(173, 173, 173));
            SelectObject(dc, bp); SelectObject(dc, bb);
            RoundRect(dc, br2.left, br2.top, br2.right, br2.bottom, SC(4), SC(4));
            SelectObject(dc, pen);
            DeleteObject(bb); DeleteObject(bp);
            SetTextColor(dc, primary ? RGB(255, 255, 255) : B_TEXT);
            if (primary && s_btn_hot == i) SetTextColor(dc, RGB(255, 255, 200));
            DrawTextW(dc, b.btn[i], -1, &br2, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
        x = br2.left - SC(8);
    }
    s_nbtn = b.nbtn;
    SelectObject(dc, GetStockObject(NULL_PEN));
    DeleteObject(pen);

    /* title and text */
    tr.left = r.left + pad + SC(4);
    tr.right = x - SC(4);
    tr.top = r.top + SC(4);
    tr.bottom = tr.top + g->line_h;
    {
        LOGFONTW lf;
        HFONT bold;
        GetObjectW(g_font, sizeof(lf), &lf);
        lf.lfWeight = FW_BOLD;
        bold = CreateFontIndirectW(&lf);
        SelectObject(dc, bold);
        SetTextColor(dc, b.tone ? edge : B_TEXT);
        DrawTextW(dc, b.title, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(dc, g_font);
        DeleteObject(bold);
    }
    tr.top = tr.bottom;
    tr.bottom = r.bottom - SC(4);
    SetTextColor(dc, B_TEXT);
    DrawTextW(dc, b.text, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

static int banner_button_at(int x, int y)
{
    POINT pt;
    int i;
    pt.x = x; pt.y = y;
    for (i = 0; i < s_nbtn; i++) if (PtInRect(&s_btn[i], pt)) return i;
    return -1;
}

static void paint(HWND hwnd)
{
    PAINTSTRUCT ps;
    RECT rc;
    HDC dc = BeginPaint(hwnd, &ps), mem;
    HBITMAP bmp;
    HGDIOBJ oldbmp;
    Geo g;
    int i;
    const Geometry *geo = g_layout->geo;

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
    geo_calc(&rc, &g);
    s_geo = g;
    s_geo_valid = 1;
    make_fonts((int)g.unit);

    /* plate */
    {
        HBRUSH br = CreateSolidBrush(C_PLATE);
        HPEN pen = CreatePen(PS_SOLID, 1, C_PLATE_EDGE);
        SelectObject(mem, pen); SelectObject(mem, br);
        RoundRect(mem, g.plate.left, g.plate.top, g.plate.right, g.plate.bottom,
                  (int)(g.unit * s_th->radius / 4), (int)(g.unit * s_th->radius / 4));
        SelectObject(mem, GetStockObject(NULL_PEN));
        DeleteObject(br); DeleteObject(pen);
    }

    for (i = 0; i < geo->count; i++)
        draw_key(mem, &g, &geo->keys[i], kt_state(&g_kt, geo->keys[i].id), wizard_highlight(geo->keys[i].id));

    if (geo->led_x != 0xFF) {
        int d = (int)(g.unit * 1.4);
        int x = g.ox + (int)(geo->led_x * g.unit) + (int)g.unit;
        int y = g.oy + (int)((geo->led_y + 2) * g.unit) - d / 2;
        draw_leds(mem, x, y, (int)(g.unit * 5.3), d);
    }

    draw_info(mem, &g, &rc);
    draw_banner(mem, &g);

    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldbmp);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(hwnd, &ps);
    app_paint_done();
}

/* key under a client point, 0 if none */
unsigned kbdview_key_at(int x, int y)
{
    const Geometry *geo = g_layout->geo;
    int i;
    if (!s_geo_valid) return 0;
    for (i = 0; i < geo->count; i++) {
        const KeyGeo *k = &geo->keys[i];
        double kx = (x - s_geo.ox) / s_geo.unit, ky = (y - s_geo.oy) / s_geo.unit;
        if (kx >= k->x && kx < k->x + k->w && ky >= k->y && ky < k->y + k->h) return k->id;
        if (k->w2 && kx >= k->x2 && kx < k->x2 + k->w2 && ky >= k->y2 && ky < k->y2 + k->h2) return k->id;
    }
    return 0;
}

void kbdview_blink_tick(void)
{
    s_blink = !s_blink;
}

static LRESULT CALLBACK kbd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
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
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS | DLGC_WANTCHARS | DLGC_WANTARROWS | DLGC_WANTTAB;
    case WM_LBUTTONDOWN:
        SetFocus(hwnd);
        return 0;
    case WM_LBUTTONUP: {
        int b = banner_button_at((short)LOWORD(lp), (short)HIWORD(lp));
        if (b >= 0) {
            s_btn_hot = -1;
            wizard_button(b);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_RBUTTONUP: {
        unsigned id = kbdview_key_at((short)LOWORD(lp), (short)HIWORD(lp));
        POINT pt;
        pt.x = (short)LOWORD(lp); pt.y = (short)HIWORD(lp);
        ClientToScreen(hwnd, &pt);
        if (id) key_context_menu(id, pt.x, pt.y);
        return 0;
    }
    case WM_MOUSEMOVE: {
        int b = banner_button_at((short)LOWORD(lp), (short)HIWORD(lp));
        if (b != s_btn_hot) { s_btn_hot = b; InvalidateRect(hwnd, NULL, FALSE); }
        key_hover(kbdview_key_at((short)LOWORD(lp), (short)HIWORD(lp)));
        return 0;
    }
    /* characters produced by the OS layout go into the log */
    case WM_CHAR: case WM_SYSCHAR:
        log_attach_char((WCHAR)wp, 0);
        return 0;
    case WM_DEADCHAR: case WM_SYSDEADCHAR:
        log_attach_char((WCHAR)wp, 1);
        return 0;
    /* swallow all other keyboard messages: no menu activation, no Alt+F4, no beeps */
    case WM_KEYDOWN: case WM_KEYUP: case WM_SYSKEYDOWN: case WM_SYSKEYUP:
    case WM_MOUSEWHEEL:
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

HWND kbdview_create(HWND parent, int id)
{
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = kbd_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.lpszClassName = L"RktKeyboardView";
    RegisterClassW(&wc);
    load_accent();
    kbdview_fonts_changed();
    s_hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                             0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, wc.hInstance, NULL);
    return s_hwnd;
}

void kbdview_refresh(void)
{
    if (s_hwnd) InvalidateRect(s_hwnd, NULL, FALSE);
}

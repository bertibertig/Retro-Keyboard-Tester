/* report.c - save a plain text test report (UTF-8 with BOM, CRLF) */
#include "app.h"
#include <commdlg.h>
#include <wchar.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

typedef struct { WCHAR *p; size_t len, cap; } Buf;

static void put(Buf *b, const WCHAR *s)
{
    size_t n = wcslen(s);
    if (b->len + n + 1 > b->cap) {
        size_t cap = (b->cap + n + 1) * 2;
        WCHAR *np = (WCHAR *)realloc(b->p, cap * sizeof(WCHAR));
        if (!np) return;
        b->p = np;
        b->cap = cap;
    }
    memcpy(b->p + b->len, s, (n + 1) * sizeof(WCHAR));
    b->len += n;
}

static void putf(Buf *b, const WCHAR *fmt, ...)
{
    WCHAR tmp[1024];
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf(tmp, 1024, fmt, ap);
    va_end(ap);
    tmp[1023] = 0;
    put(b, tmp);
}

static void heading(Buf *b, const WCHAR *s)
{
    putf(b, L"\r\n%s\r\n", s);
    put(b, L"----------------------------------------\r\n");
}

typedef LONG (WINAPI *PFN_RtlGetVersion)(OSVERSIONINFOW *);

static void os_version(WCHAR *buf, int n)
{
    OSVERSIONINFOW vi;
    PFN_RtlGetVersion f = (PFN_RtlGetVersion)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
    ZeroMemory(&vi, sizeof(vi));
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (f) f(&vi);
    _snwprintf(buf, n, L"Windows NT %lu.%lu build %lu", vi.dwMajorVersion, vi.dwMinorVersion, vi.dwBuildNumber);
    buf[n - 1] = 0;
}

static void build_text(Buf *b)
{
    WCHAR w[512], name[64];
    SYSTEMTIME st;
    int i, n, tested = 0;
    const Geometry *g = g_layout->geo;

    putf(b, L"%s  (v%s, Windows 7-10)\r\n", S(S_RPT_TITLE), RKT_VERSION_W);
    put(b, L"========================================\r\n");
    GetLocalTime(&st);
    putf(b, L"%s: %04u-%02u-%02u %02u:%02u\r\n", S(S_RPT_DATE), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    os_version(w, 512);
    putf(b, L"%s: %s\r\n", S(S_RPT_OS), w);
    utf8_to_w(g_lang_de ? g_layout->name_de : g_layout->name_en, w, 512);
    putf(b, L"%s: %s\r\n", S(S_RPT_LAYOUT), w);

    heading(b, S(S_RPT_DEVICES));
    for (i = 0; i < g_ndev; i++) {
        dev_long(i, w, 512);
        putf(b, L"%s\r\n    %s\r\n", w, g_dev[i].path);
        if (g_dev[i].adapter[0]) putf(b, L"    %s\r\n", g_dev[i].adapter);
    }

    for (i = 0; i < g->count; i++)
        if (kt_state(&g_kt, g->keys[i].id) & KT_TESTED) tested++;
    heading(b, S(S_RPT_SUMMARY));
    putf(b, S(S_TESTED), tested, g->count); put(b, L"\r\n");
    putf(b, S(S_MAXHELD), g_kt.max_held); put(b, L"\r\n");
    putf(b, S(S_CHATTER), g_kt.chatter_events); put(b, L"\r\n");
    if (g_kt.tm_id) {
        key_name(g_kt.tm_id, name, 64);
        putf(b, S(S_TYPEMATIC), name, g_kt.tm_delay, g_kt.tm_rate10 / 10, g_kt.tm_rate10 % 10);
        put(b, L"\r\n");
    }

    wizard_scanrate_text(w, 512, app_scan_dev_ps2());
    putf(b, L"%s\r\n", w);
    {
        static WCHAR wz[6000];
        wizard_report_text(wz, 6000);
        if (wz[0]) put(b, wz);
    }

    heading(b, S(S_RPT_UNTESTED));
    for (i = 0, n = 0; i < g->count; i++) {
        if (kt_state(&g_kt, g->keys[i].id) & KT_TESTED) continue;
        key_name(g->keys[i].id, name, 64);
        putf(b, L"%s%s", n++ ? L", " : L"", name);
    }
    put(b, n ? L"\r\n" : S(S_RPT_NONE));
    if (!n) put(b, L"\r\n");

    heading(b, S(S_RPT_CHATTERKEYS));
    for (i = 0, n = 0; i < KC_INDEX_COUNT; i++) {
        if (!g_kt.key[i].chatters) continue;
        key_name(kc_from_index(i), name, 64);
        putf(b, L"%s (%u×)\r\n", name, g_kt.key[i].chatters);
        n++;
    }
    if (!n) putf(b, L"%s\r\n", S(S_RPT_NONE));

    heading(b, S(S_RPT_DEFECTS));
    for (i = 0, n = 0; i < KC_INDEX_COUNT; i++) {
        if (!(g_kt.key[i].state & KT_DEFECT)) continue;
        key_name(kc_from_index(i), name, 64);
        putf(b, L"%s%s", n++ ? L", " : L"", name);
    }
    put(b, n ? L"\r\n" : S(S_RPT_NONE));
    if (!n) put(b, L"\r\n");

    heading(b, S(S_RPT_HOLD));
    for (i = 0; i < g->count; i++) {
        const KtKey *k = kt_key(&g_kt, g->keys[i].id);
        if (!k || !k->hold_min) continue;
        key_name(g->keys[i].id, name, 64);
        putf(b, L"%-14s %5lu / %5lu ms  (%u×)\r\n", name, k->hold_min, k->hold_max, k->downs);
    }

    if (g_nextra) {
        heading(b, S(S_EXTRA));
        for (i = 0; i < g_nextra; i++) {
            key_name(g_extra[i], name, 64);
            putf(b, L"%s%s", i ? L", " : L"", name);
        }
        put(b, L"\r\n");
    }

    if (g_ms.moves || g_ms.presses[0] || g_ms.presses[1]) {
        static const WCHAR *bn[MS_BUTTONS] = { L"L", L"R", L"M", L"X1", L"X2" };
        heading(b, S(S_MOUSE));
        put(b, S(S_M_CLICKS));
        for (i = 0; i < MS_BUTTONS; i++)
            putf(b, L" %s %lu%s", bn[i], g_ms.presses[i], g_ms.chatters[i] ? L" (!)" : L"");
        put(b, L"\r\n");
        putf(b, S(S_M_CHATTER), g_ms.chatter_events); put(b, L"\r\n");
        putf(b, S(S_M_WHEEL), g_ms.wheel[0], g_ms.wheel[1], g_ms.wheel[2], g_ms.wheel[3]); put(b, L"\r\n");
        putf(b, S(S_M_REVERSALS), g_ms.reversals); put(b, L"\r\n");
        putf(b, S(S_M_RATE), g_ms.rate_hz, g_ms.rate_max); put(b, L"\r\n");
        putf(b, S(S_M_MOVE), g_ms.sum_x, g_ms.sum_y, g_ms.dist); put(b, L"\r\n");
        putf(b, S(S_M_SENSORSTAT), g_ms.jumps, g_ms.dropouts); put(b, L"\r\n");
        if (g_ms.dpi) { putf(b, S(S_DPI_RESULT), g_ms.dpi, g_ms.dpi_counts, MS_DPI_CM); put(b, L"\r\n"); }
    }

    heading(b, S(S_RPT_LOG));
    for (i = g_log_count - 1; i >= 0; i--) {
        const LogEntry *e = log_get(i);
        WCHAR c[7][128];
        int col;
        for (col = 0; col < 7; col++) log_format(e, col, c[col], 128);
        putf(b, L"%10s  %-14s %-28s %-10s %-14s %-4s %-16s %s\r\n", c[0], c[1], c[2], c[3], c[4], c[5], c[6], e->ch);
    }
}

/* ---- HTML ------------------------------------------------------------ */

static void put_esc(Buf *b, const WCHAR *s, int json)
{
    WCHAR t[2] = { 0, 0 };
    for (; *s; s++) {
        if (json) {
            if (*s == L'"') put(b, L"\\\"");
            else if (*s == L'\\') put(b, L"\\\\");
            else if (*s == L'\n') put(b, L"\\n");
            else if (*s == L'\r') put(b, L"\\r");
            else if (*s == L'\t') put(b, L"\\t");
            else if (*s < 0x20) putf(b, L"\\u%04x", (unsigned)*s);
            else { t[0] = *s; put(b, t); }
        } else {
            if (*s == L'<') put(b, L"&lt;");
            else if (*s == L'>') put(b, L"&gt;");
            else if (*s == L'&') put(b, L"&amp;");
            else if (*s == L'"') put(b, L"&quot;");
            else { t[0] = *s; put(b, t); }
        }
    }
}

static void html_color(WCHAR *buf, COLORREF c)
{
    _snwprintf(buf, 8, L"#%02x%02x%02x", GetRValue(c), GetGValue(c), GetBValue(c));
    buf[7] = 0;
}

/* the keyboard as inline SVG, coloured like the on-screen view */
static void svg_keyboard(Buf *b)
{
    const Geometry *g = g_layout->geo;
    const int U = 10;           /* pixels per quarter key */
    int i;
    putf(b, L"<svg class=\"kbd\" viewBox=\"0 0 %d %d\" xmlns=\"http://www.w3.org/2000/svg\">\r\n",
         (g->w + 2) * U, (g->h + 2) * U);
    putf(b, L"<rect x=\"0\" y=\"0\" width=\"%d\" height=\"%d\" rx=\"24\" fill=\"#e8eaed\" stroke=\"#d0d3d8\"/>\r\n",
         (g->w + 2) * U, (g->h + 2) * U);
    for (i = 0; i < g->count; i++) {
        const KeyGeo *k = &g->keys[i];
        unsigned st = kt_state(&g_kt, k->id) & ~KT_HELD;
        COLORREF fill, edge, text;
        WCHAR cf[8], ce[8], ct[8], label[64], name[64], *nl;
        int x = (k->x + 1) * U + 2, y = (k->y + 1) * U + 2, w = k->w * U - 4, h = k->h * U - 4;
        const KtKey *kk = kt_key(&g_kt, k->id);
        kbdview_state_colors(st, &fill, &edge, &text);
        html_color(cf, fill); html_color(ce, edge); html_color(ct, text);
        key_name(k->id, name, 64);
        put(b, L"<g><title>");
        put_esc(b, name, 0);
        if (kk) putf(b, L": %u×, %u chatter", kk->downs, kk->chatters);
        put(b, L"</title>");
        if (k->w2) {
            int x2 = (k->x2 + 1) * U + 2, y2 = (k->y2 + 1) * U, bot = (k->y2 + k->h2 + 1) * U - 2;
            int right = x + w, step = (k->x2 > k->x) ? y2 - 2 : y2 + 2;
            putf(b, L"<polygon points=\"%d,%d %d,%d %d,%d %d,%d %d,%d %d,%d\" fill=\"%s\" stroke=\"%s\"/>",
                 x, y, right, y, right, bot, x2, bot, x2, step, x, step, cf, ce);
            if (k->x2 > k->x) { x = x2; w = right - x2; h = step - y; }
        } else {
            putf(b, L"<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" rx=\"5\" fill=\"%s\" stroke=\"%s\"/>",
                 x, y, w, h, cf, ce);
        }
        if (st & KT_DEFECT)
            putf(b, L"<path d=\"M%d %dL%d %dM%d %dL%d %d\" stroke=\"#c50f1f\" stroke-width=\"2\"/>",
                 x + 6, y + 6, x + w - 6, y + h - 6, x + w - 6, y + 6, x + 6, y + h - 6);
        key_label(k->id, label, 64);
        nl = wcschr(label, L'\n');
        if (nl) *nl = 0;
        putf(b, L"<text x=\"%d\" y=\"%d\" fill=\"%s\" font-size=\"%d\" text-anchor=\"middle\">",
             x + w / 2, nl ? y + h / 2 - 2 : y + h / 2 + 4, ct, (wcslen(label) <= 2 && !nl) ? 13 : 9);
        put_esc(b, label, 0);
        put(b, L"</text>");
        if (nl) {
            putf(b, L"<text x=\"%d\" y=\"%d\" fill=\"%s\" font-size=\"9\" text-anchor=\"middle\">", x + w / 2, y + h / 2 + 10, ct);
            put_esc(b, nl + 1, 0);
            put(b, L"</text>");
        }
        put(b, L"</g>\r\n");
    }
    put(b, L"</svg>\r\n");
}

static void build_html(Buf *b)
{
    WCHAR w[512], name[64];
    SYSTEMTIME st;
    int i, n, tested = 0;
    const Geometry *g = g_layout->geo;

    put(b, L"<!DOCTYPE html>\r\n<html><head><meta charset=\"utf-8\"><title>");
    put_esc(b, S(S_RPT_TITLE), 0);
    put(b, L"</title>\r\n<style>\r\n"
           L"body{font-family:'Segoe UI',Arial,sans-serif;margin:24px;color:#1a1a1a;max-width:1200px}\r\n"
           L"h1{font-weight:600;font-size:22px}h2{font-weight:600;font-size:16px;border-bottom:1px solid #ddd;padding-bottom:4px;margin-top:28px}\r\n"
           L"table{border-collapse:collapse;font-size:13px}td,th{padding:3px 10px;text-align:left;border-bottom:1px solid #eee}\r\n"
           L"th{background:#f3f3f3}.kbd{width:100%;max-width:1100px;font-family:'Segoe UI',Arial,sans-serif}\r\n"
           L".bad{color:#c50f1f;font-weight:600}.ok{color:#107c10;font-weight:600}.dim{color:#666}\r\n"
           L"pre{font-size:12px;background:#f7f7f7;padding:8px}\r\n</style></head><body>\r\n");
    put(b, L"<h1>");
    put_esc(b, S(S_RPT_TITLE), 0);
    putf(b, L" <span class=\"dim\">v%s</span></h1>\r\n<table>\r\n", RKT_VERSION_W);
    GetLocalTime(&st);
    putf(b, L"<tr><th>%s</th><td>%04u-%02u-%02u %02u:%02u</td></tr>\r\n", S(S_RPT_DATE),
         st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    os_version(w, 512);
    putf(b, L"<tr><th>%s</th><td>%s</td></tr>\r\n", S(S_RPT_OS), w);
    utf8_to_w(g_lang_de ? g_layout->name_de : g_layout->name_en, w, 512);
    putf(b, L"<tr><th>%s</th><td>", S(S_RPT_LAYOUT));
    put_esc(b, w, 0);
    put(b, L"</td></tr>\r\n</table>\r\n");

    for (i = 0; i < g->count; i++)
        if (kt_state(&g_kt, g->keys[i].id) & KT_TESTED) tested++;
    putf(b, L"<h2>%s</h2>\r\n", S(S_RPT_SUMMARY));
    svg_keyboard(b);
    put(b, L"<ul>\r\n<li");
    put(b, tested == g->count ? L" class=\"ok\">" : L" class=\"bad\">");
    putf(b, S(S_TESTED), tested, g->count);
    put(b, L"</li>\r\n<li>");
    putf(b, S(S_MAXHELD), g_kt.max_held);
    put(b, g_kt.chatter_events ? L"</li>\r\n<li class=\"bad\">" : L"</li>\r\n<li>");
    putf(b, S(S_CHATTER), g_kt.chatter_events);
    put(b, L"</li>\r\n");
    if (g_kt.tm_id) {
        key_name(g_kt.tm_id, name, 64);
        put(b, L"<li>");
        putf(b, S(S_TYPEMATIC), name, g_kt.tm_delay, g_kt.tm_rate10 / 10, g_kt.tm_rate10 % 10);
        put(b, L"</li>\r\n");
    }
    wizard_scanrate_text(w, 512, app_scan_dev_ps2());
    put(b, L"<li>");
    put_esc(b, w, 0);
    put(b, L"</li>\r\n</ul>\r\n");
    {
        static WCHAR wz[6000];
        wizard_report_text(wz, 6000);
        if (wz[0]) { put(b, L"<pre>"); put_esc(b, wz, 0); put(b, L"</pre>\r\n"); }
    }

    putf(b, L"<h2>%s</h2>\r\n<table>\r\n", S(S_RPT_DEVICES));
    for (i = 0; i < g_ndev; i++) {
        dev_long(i, w, 512);
        put(b, L"<tr><td>");
        put_esc(b, w, 0);
        put(b, L"<br><span class=\"dim\">");
        put_esc(b, g_dev[i].path, 0);
        put(b, L"</span>");
        if (g_dev[i].adapter[0]) { put(b, L"<br>"); put_esc(b, g_dev[i].adapter, 0); }
        put(b, L"</td></tr>\r\n");
    }
    put(b, L"</table>\r\n");

    putf(b, L"<h2>%s</h2>\r\n<p>", S(S_RPT_UNTESTED));
    for (i = 0, n = 0; i < g->count; i++) {
        if (kt_state(&g_kt, g->keys[i].id) & KT_TESTED) continue;
        key_name(g->keys[i].id, name, 64);
        if (n++) put(b, L", ");
        put_esc(b, name, 0);
    }
    if (!n) put(b, S(S_RPT_NONE));
    put(b, L"</p>\r\n");

    /* per key table */
    putf(b, L"<h2>%s</h2>\r\n<table><tr><th>%s</th><th>Set 1</th><th>Set 2</th><th>×</th><th>%s</th><th>%s</th><th></th></tr>\r\n",
         S(S_RPT_HOLD), S(S_COL_KEY), S(S_LEG_CHATTER), L"ms");
    for (i = 0; i < KC_INDEX_COUNT; i++) {
        const KtKey *k = &g_kt.key[i];
        unsigned id = kc_from_index(i);
        char s1[32], s2[32];
        WCHAR w1[32], w2[32];
        if (!(k->state & (KT_TESTED | KT_DEFECT))) continue;
        key_name(id, name, 64);
        kc_set1_str(id, 1, s1); kc_set2_str(id, 1, s2);
        utf8_to_w(s1, w1, 32); utf8_to_w(s2, w2, 32);
        put(b, (k->chatters || (k->state & KT_DEFECT)) ? L"<tr class=\"bad\"><td>" : L"<tr><td>");
        put_esc(b, name, 0);
        putf(b, L"</td><td>%s</td><td>%s</td><td>%u</td><td>%u</td><td>%lu–%lu</td><td>%s</td></tr>\r\n",
             w1, w2, k->downs, k->chatters, k->hold_min, k->hold_max,
             (k->state & KT_DEFECT) ? S(S_LEG_DEFECT) : L"");
    }
    put(b, L"</table>\r\n");

    if (g_nextra) {
        putf(b, L"<h2>%s</h2>\r\n<p>", S(S_EXTRA));
        for (i = 0; i < g_nextra; i++) {
            key_name(g_extra[i], name, 64);
            if (i) put(b, L", ");
            put_esc(b, name, 0);
        }
        put(b, L"</p>\r\n");
    }

    if (g_ms.moves || g_ms.presses[0] || g_ms.presses[1]) {
        static const WCHAR *bn[MS_BUTTONS] = { L"L", L"R", L"M", L"X1", L"X2" };
        putf(b, L"<h2>%s</h2>\r\n<ul><li>%s", S(S_MOUSE), S(S_M_CLICKS));
        for (i = 0; i < MS_BUTTONS; i++)
            putf(b, L" %s %lu%s", bn[i], g_ms.presses[i], g_ms.chatters[i] ? L" (!)" : L"");
        put(b, L"</li><li>");
        putf(b, S(S_M_CHATTER), g_ms.chatter_events); put(b, L"</li><li>");
        putf(b, S(S_M_WHEEL), g_ms.wheel[0], g_ms.wheel[1], g_ms.wheel[2], g_ms.wheel[3]); put(b, L"</li><li>");
        putf(b, S(S_M_REVERSALS), g_ms.reversals); put(b, L"</li><li>");
        putf(b, S(S_M_RATE), g_ms.rate_hz, g_ms.rate_max); put(b, L"</li><li>");
        putf(b, S(S_M_MOVE), g_ms.sum_x, g_ms.sum_y, g_ms.dist); put(b, L"</li><li>");
        putf(b, S(S_M_SENSORSTAT), g_ms.jumps, g_ms.dropouts); put(b, L"</li>");
        if (g_ms.dpi) { put(b, L"<li>"); putf(b, S(S_DPI_RESULT), g_ms.dpi, g_ms.dpi_counts, MS_DPI_CM); put(b, L"</li>"); }
        put(b, L"</ul>\r\n");
    }

    putf(b, L"<h2>%s</h2>\r\n<table><tr>", S(S_RPT_LOG));
    {
        static const int cols[] = { S_COL_TIME, S_COL_DEV, S_COL_EVENT, S_COL_SET1, S_COL_SET2, S_COL_VK, S_COL_KEY, S_COL_CHAR };
        for (i = 0; i < 8; i++) putf(b, L"<th>%s</th>", S(cols[i]));
    }
    put(b, L"</tr>\r\n");
    for (i = g_log_count - 1; i >= 0; i--) {
        const LogEntry *e = log_get(i);
        WCHAR c[128];
        int col;
        put(b, (e->ev & (KT_EV_CHATTER | MS_EV_REVERSAL)) ? L"<tr class=\"bad\">" : (e->ev & EV_INJECTED) ? L"<tr class=\"dim\">" : L"<tr>");
        for (col = 0; col < 7; col++) {
            log_format(e, col, c, 128);
            put(b, L"<td>");
            put_esc(b, c, 0);
            put(b, L"</td>");
        }
        put(b, L"<td>");
        put_esc(b, e->ch, 0);
        put(b, L"</td></tr>\r\n");
    }
    put(b, L"</table>\r\n</body></html>\r\n");
}

/* ---- JSON (also read back by the report comparison) ------------------- */

static void jstr(Buf *b, const WCHAR *key, const WCHAR *val, int comma)
{
    putf(b, L"\"%s\":\"", key);
    put_esc(b, val, 1);
    put(b, comma ? L"\"," : L"\"");
}

static void build_json(Buf *b)
{
    WCHAR w[512], name[64];
    SYSTEMTIME st;
    int i, tested = 0, first = 1;
    const Geometry *g = g_layout->geo;

    put(b, L"{\r\n");
    put(b, L"\"tool\":\"Retro Keyboard Tester\",\"platform\":\"win7\",");
    jstr(b, L"version", RKT_VERSION_W, 1);
    put(b, L"\r\n");
    GetLocalTime(&st);
    _snwprintf(w, 512, L"%04u-%02u-%02uT%02u:%02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    w[511] = 0;
    jstr(b, L"date", w, 1);
    os_version(w, 512);
    jstr(b, L"os", w, 1);
    utf8_to_w(g_layout->code, w, 512);
    jstr(b, L"layout", w, 1);
    put(b, L"\r\n\"devices\":[\r\n");
    for (i = 0; i < g_ndev; i++) {
        put(b, L"{");
        jstr(b, L"kind", g_dev[i].kind ? L"mouse" : L"keyboard", 1);
        jstr(b, L"type", dev_type_name(g_dev[i].type), 1);
        jstr(b, L"name", g_dev[i].name, 1);
        putf(b, L"\"vid\":\"%04X\",\"pid\":\"%04X\",", g_dev[i].vid, g_dev[i].pid);
        jstr(b, L"adapter", g_dev[i].adapter, 0);
        put(b, i + 1 < g_ndev ? L"},\r\n" : L"}\r\n");
    }
    put(b, L"],\r\n");

    for (i = 0; i < g->count; i++)
        if (kt_state(&g_kt, g->keys[i].id) & KT_TESTED) tested++;
    {
        int defects = 0;
        for (i = 0; i < KC_INDEX_COUNT; i++) if (g_kt.key[i].state & KT_DEFECT) defects++;
        putf(b, L"\"summary\":{\"tested\":%d,\"total\":%d,\"max_held\":%d,\"chatter_events\":%d,\"defects\":%d,"
                L"\"typematic_delay_ms\":%lu,\"typematic_rate10\":%lu,\"scan_rate_hz\":%u,\"scan_gap_us\":%lu,\"verdict\":%d},\r\n",
             tested, g->count, g_kt.max_held, g_kt.chatter_events, defects,
             g_kt.tm_id ? g_kt.tm_delay : 0, g_kt.tm_id ? g_kt.tm_rate10 : 0,
             sr_rate(&g_sr), sr_interval(&g_sr), report_exit_code());
    }
    {
        static WCHAR wz[6000];
        wizard_report_text(wz, 6000);
        jstr(b, L"tests", wz, 1);
        put(b, L"\r\n");
    }

    /* all layout keys plus every other key that was seen; one per line */
    put(b, L"\"keys\":[\r\n");
    for (i = 0; i < KC_INDEX_COUNT; i++) {
        const KtKey *k = &g_kt.key[i];
        unsigned id = kc_from_index(i);
        if (layout_find(g_layout, id) < 0 && !(k->state & KT_TESTED)) continue;
        key_name(id, name, 64);
        if (!first) put(b, L",\r\n");
        first = 0;
        putf(b, L"{\"id\":\"0x%04X\",", id);
        jstr(b, L"name", name, 1);
        putf(b, L"\"tested\":%d,\"downs\":%u,\"chatters\":%u,\"defect\":%d,\"hold_min\":%lu,\"hold_max\":%lu}",
             (k->state & KT_TESTED) != 0, k->downs, k->chatters, (k->state & KT_DEFECT) != 0, k->hold_min, k->hold_max);
    }
    put(b, L"\r\n],\r\n");
    putf(b, L"\"mouse\":{\"presses\":[%lu,%lu,%lu,%lu,%lu],\"chatter_events\":%lu,\"wheel\":[%lu,%lu,%lu,%lu],"
            L"\"reversals\":%lu,\"rate_hz\":%lu,\"rate_max\":%lu,\"jumps\":%lu,\"dropouts\":%lu,\"dpi\":%lu}\r\n}\r\n",
         (unsigned long)g_ms.presses[0], (unsigned long)g_ms.presses[1], (unsigned long)g_ms.presses[2],
         (unsigned long)g_ms.presses[3], (unsigned long)g_ms.presses[4], (unsigned long)g_ms.chatter_events,
         (unsigned long)g_ms.wheel[0], (unsigned long)g_ms.wheel[1], (unsigned long)g_ms.wheel[2], (unsigned long)g_ms.wheel[3],
         (unsigned long)g_ms.reversals, (unsigned long)g_ms.rate_hz, (unsigned long)g_ms.rate_max,
         g_ms.jumps, g_ms.dropouts, (unsigned long)g_ms.dpi);
}

/* ---- writing ---------------------------------------------------------- */

/* 0 every key tested and fine, 1 untested keys, 2 chatter or defective keys */
int report_exit_code(void)
{
    const Geometry *g = g_layout->geo;
    int i;
    for (i = 0; i < KC_INDEX_COUNT; i++)
        if (g_kt.key[i].state & (KT_CHATTER | KT_DEFECT)) return 2;
    if (wizard_verdict() == 2) return 2;
    for (i = 0; i < g->count; i++)
        if (!(kt_state(&g_kt, g->keys[i].id) & KT_TESTED)) return 1;
    return 0;
}

static int file_format(const WCHAR *file)
{
    const WCHAR *dot = wcsrchr(file, L'.');
    if (dot && (!lstrcmpiW(dot, L".html") || !lstrcmpiW(dot, L".htm"))) return 1;
    if (dot && !lstrcmpiW(dot, L".json")) return 2;
    return 0;
}

BOOL write_utf8(const WCHAR *file, const WCHAR *text, size_t len, BOOL bom)
{
    HANDLE h;
    char *utf8;
    int n;
    DWORD wr;
    BOOL ok = FALSE;
    n = WideCharToMultiByte(CP_UTF8, 0, text, (int)len, NULL, 0, NULL, NULL);
    utf8 = (char *)malloc((size_t)n + 3);
    if (!utf8) return FALSE;
    utf8[0] = (char)0xEF; utf8[1] = (char)0xBB; utf8[2] = (char)0xBF;
    WideCharToMultiByte(CP_UTF8, 0, text, (int)len, utf8 + 3, n, NULL, NULL);
    h = CreateFileW(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD want = (DWORD)n + (bom ? 3 : 0);
        ok = WriteFile(h, bom ? utf8 : utf8 + 3, want, &wr, NULL) && wr == want;
        CloseHandle(h);
    }
    free(utf8);
    return ok;
}

BOOL report_write(const WCHAR *file)
{
    Buf b = { NULL, 0, 0 };
    BOOL ok;
    int fmt = file_format(file);
    if (fmt == 1) build_html(&b);
    else if (fmt == 2) build_json(&b);
    else build_text(&b);
    if (!b.p) return FALSE;
    ok = write_utf8(file, b.p, b.len, fmt == 0);
    free(b.p);
    return ok;
}

BOOL report_save(HWND owner, WCHAR *saved_path, int n)
{
    static const WCHAR *ext[] = { L"txt", L"html", L"json" };
    OPENFILENAMEW ofn;
    WCHAR file[MAX_PATH];
    SYSTEMTIME st;
    static DWORD last_filter = 1;

    saved_path[0] = 0;
    GetLocalTime(&st);
    _snwprintf(file, MAX_PATH, L"keyboard-report-%04u%02u%02u-%02u%02u",
               st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    file[MAX_PATH - 1] = 0;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = S(S_REPORT_FILTER);
    ofn.nFilterIndex = last_filter;
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = ext[last_filter >= 1 && last_filter <= 3 ? last_filter - 1 : 0];
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&ofn)) return FALSE;
    last_filter = ofn.nFilterIndex;
    /* no extension typed: take the one of the chosen file type */
    if (!wcsrchr(file, L'.') || wcsrchr(file, L'.') < wcsrchr(file, L'\\')) {
        if (ofn.nFilterIndex >= 1 && ofn.nFilterIndex <= 3 && wcslen(file) + 6 < MAX_PATH) {
            lstrcatW(file, L".");
            lstrcatW(file, ext[ofn.nFilterIndex - 1]);
        }
    }
    lstrcpynW(saved_path, file, n);
    return report_write(file);
}

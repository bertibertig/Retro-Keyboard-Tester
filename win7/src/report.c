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

static void build(Buf *b)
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

BOOL report_write(const WCHAR *file)
{
    Buf b = { NULL, 0, 0 };
    HANDLE h;
    char *utf8;
    int len;
    DWORD wr;
    BOOL ok = FALSE;

    build(&b);
    if (!b.p) return FALSE;
    len = WideCharToMultiByte(CP_UTF8, 0, b.p, (int)b.len, NULL, 0, NULL, NULL);
    utf8 = (char *)malloc((size_t)len + 3);
    if (utf8) {
        utf8[0] = (char)0xEF; utf8[1] = (char)0xBB; utf8[2] = (char)0xBF;
        WideCharToMultiByte(CP_UTF8, 0, b.p, (int)b.len, utf8 + 3, len, NULL, NULL);
        h = CreateFileW(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            ok = WriteFile(h, utf8, (DWORD)len + 3, &wr, NULL) && wr == (DWORD)len + 3;
            CloseHandle(h);
        }
        free(utf8);
    }
    free(b.p);
    return ok;
}

BOOL report_save(HWND owner, WCHAR *saved_path, int n)
{
    OPENFILENAMEW ofn;
    WCHAR file[MAX_PATH];
    SYSTEMTIME st;

    saved_path[0] = 0;
    GetLocalTime(&st);
    _snwprintf(file, MAX_PATH, L"keyboard-report-%04u%02u%02u-%02u%02u.txt",
               st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    file[MAX_PATH - 1] = 0;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = S(S_REPORT_FILTER);
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&ofn)) return FALSE;
    lstrcpynW(saved_path, file, n);
    return report_write(file);
}

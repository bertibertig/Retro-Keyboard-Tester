/* compare.c - compare two JSON reports (e.g. before / after a repair)
 * and show the differences as an HTML page in the browser. */
#include "app.h"
#include <commdlg.h>
#include <shellapi.h>
#include <wchar.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

#define T(en, de) (g_lang_de ? (de) : (en))

typedef struct {
    unsigned id;
    WCHAR name[64];
    int tested, downs, chatters, defect;
} CKey;

typedef struct {
    WCHAR file[MAX_PATH];
    WCHAR date[40], layout[40], version[24];
    long tested, total, chatter, defects, maxheld, rate, verdict;
    CKey *keys;
    int nkeys;
} CRep;

/* ---- tiny reader for the JSON written by report.c --------------------- */

static WCHAR *load_file(const WCHAR *path)
{
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    DWORD sz, rd;
    char *raw;
    WCHAR *w;
    int n, off = 0;
    if (h == INVALID_HANDLE_VALUE) return NULL;
    sz = GetFileSize(h, NULL);
    if (sz == INVALID_FILE_SIZE || sz > 16 * 1024 * 1024) { CloseHandle(h); return NULL; }
    raw = (char *)malloc(sz + 1);
    if (!raw) { CloseHandle(h); return NULL; }
    if (!ReadFile(h, raw, sz, &rd, NULL)) rd = 0;
    CloseHandle(h);
    if (rd >= 3 && (unsigned char)raw[0] == 0xEF && (unsigned char)raw[1] == 0xBB && (unsigned char)raw[2] == 0xBF) off = 3;
    n = MultiByteToWideChar(CP_UTF8, 0, raw + off, (int)rd - off, NULL, 0);
    w = (WCHAR *)malloc(((size_t)n + 1) * sizeof(WCHAR));
    if (w) {
        MultiByteToWideChar(CP_UTF8, 0, raw + off, (int)rd - off, w, n);
        w[n] = 0;
    }
    free(raw);
    return w;
}

/* position right after "key": inside [p, end) */
static const WCHAR *jfind(const WCHAR *p, const WCHAR *end, const WCHAR *key)
{
    WCHAR pat[64];
    const WCHAR *q;
    _snwprintf(pat, 64, L"\"%s\":", key);
    pat[63] = 0;
    q = wcsstr(p, pat);
    if (!q || (end && q >= end)) return NULL;
    return q + wcslen(pat);
}

static long jnum(const WCHAR *p, const WCHAR *end, const WCHAR *key)
{
    const WCHAR *q = jfind(p, end, key);
    return q ? wcstol(q, NULL, 10) : 0;
}

static void jstr(const WCHAR *p, const WCHAR *end, const WCHAR *key, WCHAR *buf, int n)
{
    const WCHAR *q = jfind(p, end, key);
    int i = 0;
    buf[0] = 0;
    if (!q || *q != L'"') return;
    for (q++; *q && *q != L'"' && i < n - 1; q++) {
        if (*q == L'\\' && q[1]) {
            q++;
            buf[i++] = *q == L'n' ? L'\n' : *q == L't' ? L'\t' : *q;
        } else buf[i++] = *q;
    }
    buf[i] = 0;
}

static BOOL parse(const WCHAR *path, CRep *r)
{
    WCHAR *text = load_file(path);
    const WCHAR *p, *sum, *end;
    int cap = 0;
    ZeroMemory(r, sizeof(*r));
    lstrcpynW(r->file, path, MAX_PATH);
    if (!text) return FALSE;
    if (!wcsstr(text, L"\"tool\":\"Retro Keyboard Tester\"") || !(sum = jfind(text, NULL, L"summary"))) {
        free(text);
        return FALSE;
    }
    jstr(text, NULL, L"date", r->date, 40);
    jstr(text, NULL, L"layout", r->layout, 40);
    jstr(text, NULL, L"version", r->version, 24);
    end = wcschr(sum, L'}');
    r->tested = jnum(sum, end, L"tested");
    r->total = jnum(sum, end, L"total");
    r->chatter = jnum(sum, end, L"chatter_events");
    r->defects = jnum(sum, end, L"defects");
    r->maxheld = jnum(sum, end, L"max_held");
    r->rate = jnum(sum, end, L"scan_rate_hz");
    r->verdict = jnum(sum, end, L"verdict");
    for (p = text; (p = wcsstr(p, L"{\"id\":\"0x")) != NULL; p++) {
        CKey *k;
        end = wcschr(p, L'}');
        if (!end) break;
        if (r->nkeys == cap) {
            CKey *nk;
            cap = cap ? cap * 2 : 128;
            nk = (CKey *)realloc(r->keys, (size_t)cap * sizeof(CKey));
            if (!nk) break;
            r->keys = nk;
        }
        k = &r->keys[r->nkeys++];
        k->id = (unsigned)wcstoul(p + 9, NULL, 16);
        jstr(p, end, L"name", k->name, 64);
        k->tested = (int)jnum(p, end, L"tested");
        k->downs = (int)jnum(p, end, L"downs");
        k->chatters = (int)jnum(p, end, L"chatters");
        k->defect = (int)jnum(p, end, L"defect");
    }
    free(text);
    return TRUE;
}

static const CKey *find_key(const CRep *r, unsigned id)
{
    int i;
    for (i = 0; i < r->nkeys; i++) if (r->keys[i].id == id) return &r->keys[i];
    return NULL;
}

/* ---- HTML output ---------------------------------------------------- */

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

static void esc(Buf *b, const WCHAR *s)
{
    WCHAR t[2] = { 0, 0 };
    for (; *s; s++) {
        if (*s == L'<') put(b, L"&lt;");
        else if (*s == L'>') put(b, L"&gt;");
        else if (*s == L'&') put(b, L"&amp;");
        else if (*s == L'"') put(b, L"&quot;");
        else { t[0] = *s; put(b, t); }
    }
}

static void row(Buf *b, const WCHAR *label, long a, long c, int lower_is_better)
{
    const WCHAR *cls = L"";
    if (a != c) cls = ((c < a) == lower_is_better) ? L" class=\"ok\"" : L" class=\"bad\"";
    putf(b, L"<tr%s><th>%s</th><td>%ld</td><td>%ld</td></tr>\r\n", cls, label, a, c);
}

static int key_bad(const CKey *k)
{
    return k && (k->chatters || k->defect);
}

static void build(Buf *b, const CRep *a, const CRep *c)
{
    int i, n = 0, pass;
    put(b, L"<!DOCTYPE html>\r\n<html><head><meta charset=\"utf-8\"><title>Retro Keyboard Tester</title>\r\n<style>\r\n"
           L"body{font-family:'Segoe UI',Arial,sans-serif;margin:24px;color:#1a1a1a;max-width:1100px}\r\n"
           L"h1{font-weight:600;font-size:22px}h2{font-weight:600;font-size:16px;border-bottom:1px solid #ddd;padding-bottom:4px;margin-top:28px}\r\n"
           L"table{border-collapse:collapse;font-size:13px}td,th{padding:3px 12px;text-align:left;border-bottom:1px solid #eee}\r\n"
           L"th{background:#f3f3f3}.bad{color:#c50f1f;font-weight:600}.ok{color:#107c10;font-weight:600}.dim{color:#666}\r\n"
           L"</style></head><body>\r\n");
    putf(b, L"<h1>%s</h1>\r\n<table><tr><th></th><th>A</th><th>B</th></tr>\r\n",
         T(L"Report comparison", L"Berichtsvergleich"));
    put(b, L"<tr><th>"); put(b, T(L"File", L"Datei")); put(b, L"</th><td>"); esc(b, a->file);
    put(b, L"</td><td>"); esc(b, c->file); put(b, L"</td></tr>\r\n");
    put(b, L"<tr><th>"); put(b, S(S_RPT_DATE)); put(b, L"</th><td>"); esc(b, a->date);
    put(b, L"</td><td>"); esc(b, c->date); put(b, L"</td></tr>\r\n");
    put(b, L"<tr><th>"); put(b, S(S_RPT_LAYOUT)); put(b, L"</th><td>"); esc(b, a->layout);
    put(b, L"</td><td>"); esc(b, c->layout); put(b, L"</td></tr>\r\n</table>\r\n");
    if (lstrcmpW(a->layout, c->layout))
        putf(b, L"<p class=\"bad\">%s</p>\r\n", T(L"The reports use different layouts.", L"Die Berichte verwenden unterschiedliche Layouts."));

    putf(b, L"<h2>%s</h2>\r\n<table><tr><th></th><th>A</th><th>B</th></tr>\r\n", S(S_RPT_SUMMARY));
    row(b, T(L"Keys tested", L"Getestete Tasten"), a->tested, c->tested, 0);
    putf(b, L"<tr><th>%s</th><td>%ld</td><td>%ld</td></tr>\r\n", T(L"Keys on the layout", L"Tasten im Layout"), a->total, c->total);
    row(b, T(L"Chatter events", L"Preller"), a->chatter, c->chatter, 1);
    row(b, T(L"Keys marked defective", L"Als defekt markiert"), a->defects, c->defects, 1);
    row(b, T(L"Max. simultaneous keys", L"Max. gleichzeitige Tasten"), a->maxheld, c->maxheld, 0);
    putf(b, L"<tr><th>%s</th><td>%ld</td><td>%ld</td></tr>\r\n</table>\r\n", T(L"Scan rate (Hz, estimate)", L"Scanrate (Hz, Schätzung)"), a->rate, c->rate);

    putf(b, L"<h2>%s</h2>\r\n<table><tr><th>%s</th><th>A</th><th>B</th><th></th></tr>\r\n",
         T(L"Keys that changed", L"Geänderte Tasten"), S(S_COL_KEY));
    /* keys of A, then keys only in B */
    for (pass = 0; pass < 2; pass++) {
        const CRep *r = pass ? c : a;
        for (i = 0; i < r->nkeys; i++) {
            const CKey *ka = pass ? find_key(a, r->keys[i].id) : &r->keys[i];
            const CKey *kb = pass ? &r->keys[i] : find_key(c, r->keys[i].id);
            const WCHAR *verdict, *cls;
            WCHAR sa[80], sb[80];
            if (pass && ka) continue;
            if (key_bad(ka) && kb && kb->tested && !key_bad(kb)) { verdict = T(L"repaired", L"repariert"); cls = L"ok"; }
            else if (!key_bad(ka) && key_bad(kb)) { verdict = T(L"new problem", L"neues Problem"); cls = L"bad"; }
            else if (key_bad(ka) && key_bad(kb)) { verdict = T(L"still faulty", L"weiterhin fehlerhaft"); cls = L"bad"; }
            else if (ka && ka->tested && (!kb || !kb->tested)) { verdict = T(L"not tested in B", L"in B nicht getestet"); cls = L"dim"; }
            else if ((!ka || !ka->tested) && kb && kb->tested) { verdict = T(L"newly tested", L"neu getestet"); cls = L"ok"; }
            else continue;
#define KSTATE(k, s) \
            if (!(k)) lstrcpynW(s, L"–", 80); \
            else if (!(k)->tested && !(k)->defect) lstrcpynW(s, T(L"untested", L"ungetestet"), 80); \
            else { _snwprintf(s, 80, T(L"%d×, %d chatter%s", L"%d×, %d Preller%s"), (k)->downs, (k)->chatters, \
                              (k)->defect ? T(L", defective", L", defekt") : L""); s[79] = 0; }
            KSTATE(ka, sa)
            KSTATE(kb, sb)
#undef KSTATE
            putf(b, L"<tr class=\"%s\"><td>", cls);
            esc(b, ka ? ka->name : kb->name);
            putf(b, L"</td><td>%s</td><td>%s</td><td>%s</td></tr>\r\n", sa, sb, verdict);
            n++;
        }
    }
    put(b, L"</table>\r\n");
    if (!n) putf(b, L"<p>%s</p>\r\n", T(L"No differences.", L"Keine Unterschiede."));
    put(b, L"</body></html>\r\n");
}

static BOOL pick(HWND owner, const WCHAR *title, WCHAR *file)
{
    OPENFILENAMEW ofn;
    file[0] = 0;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = T(L"JSON reports (*.json)\0*.json\0All files\0*.*\0", L"JSON-Berichte (*.json)\0*.json\0Alle Dateien\0*.*\0");
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&ofn);
}

/* writes the comparison of two report files to out; FALSE with a message on error */
BOOL report_compare_files(const WCHAR *fa, const WCHAR *fb, const WCHAR *out, WCHAR *err, int nerr)
{
    CRep a, c;
    Buf b = { NULL, 0, 0 };
    BOOL ok = FALSE;
    BOOL oka, okc;
    err[0] = 0;
    oka = parse(fa, &a);
    okc = parse(fb, &c);
    if (!oka || !okc) {
        _snwprintf(err, nerr, T(L"Not a JSON report of Retro Keyboard Tester:\n%s",
                                L"Kein JSON-Bericht des Retro Keyboard Testers:\n%s"), oka ? fb : fa);
        err[nerr - 1] = 0;
    } else {
        build(&b, &a, &c);
        ok = b.p && write_utf8(out, b.p, b.len, FALSE);
        if (!ok) lstrcpynW(err, S(S_REPORT_FAILED), nerr);
    }
    free(a.keys);
    free(c.keys);
    free(b.p);
    return ok;
}

void report_compare(HWND owner)
{
    WCHAR fa[MAX_PATH], fb[MAX_PATH], out[MAX_PATH], err[600];
    SYSTEMTIME st;
    if (!pick(owner, T(L"Report A (e.g. before the repair)", L"Bericht A (z. B. vor der Reparatur)"), fa)) return;
    if (!pick(owner, T(L"Report B (e.g. after the repair)", L"Bericht B (z. B. nach der Reparatur)"), fb)) return;
    GetTempPathW(MAX_PATH, out);
    GetLocalTime(&st);
    _snwprintf(out + wcslen(out), MAX_PATH - wcslen(out), L"rkt-compare-%04u%02u%02u-%02u%02u%02u.html",
               st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    out[MAX_PATH - 1] = 0;
    if (report_compare_files(fa, fb, out, err, 600))
        ShellExecuteW(owner, L"open", out, NULL, NULL, SW_SHOWNORMAL);
    else
        MessageBoxW(owner, err, S(S_APPTITLE), MB_OK | MB_ICONWARNING);
}

/* wizard.c - rollover assistant, guided test and scan rate estimate.
 *
 * The active task is shown as a banner on top of the keyboard view
 * (kbdview.c draws it from wizard_banner() and forwards button clicks). */
#include "app.h"
#include "rollover.h"
#include <wchar.h>

#define T(en, de) (g_lang_de ? (de) : (en))

SrState g_sr;

/* ---- task state ------------------------------------------------------ */
enum { ST_OFF, ST_KEYS, ST_LEDS, ST_LEDASK, ST_TYPEMATIC, ST_ROLLOVER, ST_SUMMARY };
enum { R_NONE, R_PASS, R_FAIL, R_SKIP };

static int s_kind;          /* WZ_NONE / WZ_ROLLOVER / WZ_GUIDED */
static int s_stage;
static int s_pat;           /* current rollover pattern */
static int s_pat_done;      /* pattern reached, waiting for all keys up */

/* results (kept until reset) */
static int s_ro_res[16], s_ro_best[16];
static int s_ro_ghosts;
static unsigned s_ro_ghost_id;
static int s_ro_ran;
static int s_res_keys, s_res_leds, s_res_tm, s_res_ro;
static int s_keys_tested, s_keys_total;
static unsigned long s_tm_delay, s_tm_rate10;
static int s_guided_ran;

int wizard_active(void)
{
    return s_kind != WZ_NONE;
}

static void changed(void)
{
    app_relayout();
    kbdview_refresh();
}

static int count_tested(int *total)
{
    const Geometry *g = g_layout->geo;
    int i, n = 0;
    for (i = 0; i < g->count; i++)
        if (kt_state(&g_kt, g->keys[i].id) & KT_TESTED) n++;
    if (total) *total = g->count;
    return n;
}

static int bad_keys(void)
{
    int i, n = 0;
    for (i = 0; i < KC_INDEX_COUNT; i++)
        if (g_kt.key[i].state & (KT_CHATTER | KT_DEFECT)) n++;
    return n;
}

static void enter(int stage)
{
    s_stage = stage;
    if (stage == ST_LEDS) app_led_test();
    if (stage == ST_ROLLOVER) {
        int i;
        s_pat = 0;
        s_pat_done = 0;
        s_ro_ghosts = 0;
        s_ro_ghost_id = 0;
        for (i = 0; i < ro_pattern_count; i++) { s_ro_res[i] = R_NONE; s_ro_best[i] = 0; }
        s_ro_ran = 1;
    }
    if (stage == ST_TYPEMATIC) g_kt.tm_id = 0;
    changed();
}

/* highest rollover that was reached, 0 = none */
static int ro_reached(void)
{
    int i, best = 0;
    for (i = 0; i < ro_pattern_count; i++)
        if (s_ro_res[i] == R_PASS && ro_patterns[i].n > best) best = ro_patterns[i].n;
    return best;
}

/* a pattern was tried, but keys got lost */
static int ro_lost(void)
{
    int i;
    for (i = 0; i < ro_pattern_count; i++) if (s_ro_res[i] == R_FAIL) return 1;
    return 0;
}

static int ro_all_passed(void)
{
    int i;
    for (i = 0; i < ro_pattern_count; i++) if (s_ro_res[i] != R_PASS) return 0;
    return 1;
}

/* "6KRO", "NKRO (11+ keys)" ... */
static void ro_rating(WCHAR *buf, int n)
{
    int r = ro_reached(), i, worst = -1, skipped = 0;
    if (!s_ro_ran) { lstrcpynW(buf, T(L"not tested", L"nicht getestet"), n); return; }
    for (i = 0; i < ro_pattern_count; i++) {
        if (s_ro_res[i] == R_FAIL && (worst < 0 || s_ro_best[i] < s_ro_best[worst])) worst = i;
        if (s_ro_res[i] != R_PASS && s_ro_res[i] != R_FAIL) skipped++;
    }
    if (ro_all_passed())
        _snwprintf(buf, n, T(L"NKRO (all patterns, up to %d keys at once)", L"NKRO (alle Muster, bis %d Tasten gleichzeitig)"), r);
    else if (worst >= 0)
        _snwprintf(buf, n, T(L"%dKRO – keys get lost: only %d of %d keys arrive (pattern %d)",
                             L"%dKRO – Tasten gehen verloren: nur %d von %d Tasten kommen an (Muster %d)"),
                   s_ro_best[worst], s_ro_best[worst], ro_patterns[worst].n, worst + 1);
    else if (r)
        _snwprintf(buf, n, T(L"at least %dKRO (%d patterns skipped)", L"mindestens %dKRO (%d Muster übersprungen)"), r, skipped);
    else
        lstrcpynW(buf, T(L"no pattern passed", L"kein Muster bestanden"), n);
    buf[n - 1] = 0;
    if (s_ro_ghosts) {
        WCHAR g[160], name[64];
        key_name(s_ro_ghost_id, name, 64);
        _snwprintf(g, 160, T(L"; ghost keys: %d (e.g. %s)", L"; Geistertasten: %d (z. B. %s)"), s_ro_ghosts, name);
        g[159] = 0;
        if ((int)(wcslen(buf) + wcslen(g)) < n) lstrcatW(buf, g);
    }
}

/* short form for the summary line */
static void ro_short(WCHAR *buf, int n)
{
    int i, worst = -1;
    if (!s_ro_ran) { lstrcpynW(buf, T(L"not tested", L"nicht getestet"), n); return; }
    for (i = 0; i < ro_pattern_count; i++)
        if (s_ro_res[i] == R_FAIL && (worst < 0 || s_ro_best[i] < s_ro_best[worst])) worst = i;
    if (ro_all_passed()) lstrcpynW(buf, L"NKRO", n);
    else if (worst >= 0) _snwprintf(buf, n, T(L"%dKRO (keys lost)", L"%dKRO (Tasten verloren)"), s_ro_best[worst]);
    else _snwprintf(buf, n, L"≥ %dKRO", ro_reached());
    buf[n - 1] = 0;
    if (s_ro_ghosts && (int)wcslen(buf) + 20 < n) lstrcatW(buf, T(L", ghost keys", L", Geistertasten"));
}

static void ro_next(void)
{
    s_pat_done = 0;
    if (++s_pat >= ro_pattern_count) {
        s_res_ro = ro_all_passed() ? R_PASS : ro_lost() ? R_FAIL : R_SKIP;
        enter(ST_SUMMARY);
        return;
    }
    changed();
}

void wizard_start(int kind)
{
    s_kind = kind;
    if (kind == WZ_ROLLOVER) {
        enter(ST_ROLLOVER);
    } else {
        s_guided_ran = 1;
        s_res_keys = s_res_leds = s_res_tm = s_res_ro = R_NONE;
        enter(ST_KEYS);
    }
}

void wizard_cancel(void)
{
    s_kind = WZ_NONE;
    s_stage = ST_OFF;
    changed();
}

void wizard_clear(void)
{
    int i;
    s_ro_ran = s_guided_ran = 0;
    s_res_keys = s_res_leds = s_res_tm = s_res_ro = R_NONE;
    for (i = 0; i < ro_pattern_count; i++) { s_ro_res[i] = R_NONE; s_ro_best[i] = 0; }
    s_ro_ghosts = 0;
    sr_reset(&g_sr);
    if (s_kind) wizard_start(s_kind);
}

/* called after every counted key event */
void wizard_key(unsigned key, int ev)
{
    if (!s_kind) return;
    if (s_stage == ST_ROLLOVER && s_pat < ro_pattern_count) {
        const RoPattern *p = &ro_patterns[s_pat];
        int h = ro_held(&g_kt, p, NULL);
        if (h > s_ro_best[s_pat]) s_ro_best[s_pat] = h;
        if ((ev & KT_EV_DOWN) && !ro_contains(p, key) && h >= 2) {
            s_ro_ghosts++;
            s_ro_ghost_id = key;
        }
        if (!s_pat_done && h == p->n) {
            s_pat_done = 1;
            s_ro_res[s_pat] = R_PASS;
            sound_play(0);
        }
        if (s_pat_done && g_kt.held == 0) ro_next();
        kbdview_refresh();
    } else if (s_stage == ST_KEYS) {
        s_keys_tested = count_tested(&s_keys_total);
        if (s_keys_tested == s_keys_total && g_kt.held == 0) {
            s_res_keys = bad_keys() ? R_FAIL : R_PASS;
            enter(ST_LEDS);
        }
    } else if (s_stage == ST_TYPEMATIC) {
        const KtKey *k = g_kt.tm_id ? kt_key(&g_kt, g_kt.tm_id) : NULL;
        if (k && k->repeats >= 10 && g_kt.tm_rate10) {
            s_tm_delay = g_kt.tm_delay;
            s_tm_rate10 = g_kt.tm_rate10;
            s_res_tm = R_PASS;
        }
        if (s_res_tm == R_PASS && g_kt.held == 0) enter(ST_ROLLOVER);
    }
}

void wizard_tick(void)
{
    if (s_stage == ST_LEDS && !app_led_running()) enter(ST_LEDASK);
}

/* key ids of the current task: 1 = still to press, 0 = not part of it */
int wizard_highlight(unsigned id)
{
    if (s_stage == ST_ROLLOVER && s_pat < ro_pattern_count && !s_pat_done)
        return ro_contains(&ro_patterns[s_pat], id);
    return 0;
}

static const WCHAR *res_text(int r)
{
    switch (r) {
    case R_PASS: return T(L"OK", L"OK");
    case R_FAIL: return T(L"FAILED", L"FEHLER");
    case R_SKIP: return T(L"skipped", L"übersprungen");
    }
    return T(L"not tested", L"nicht getestet");
}

static void keys_text(WCHAR *buf, int n)
{
    int total, t = count_tested(&total), bad = bad_keys();
    _snwprintf(buf, n, T(L"%d / %d keys, %d with chatter/defect", L"%d / %d Tasten, %d prellen/defekt"), t, total, bad);
    buf[n - 1] = 0;
}

static void tm_text(WCHAR *buf, int n)
{
    if (s_res_tm == R_PASS)
        _snwprintf(buf, n, T(L"delay %lu ms, %lu.%lu/s", L"Verzögerung %lu ms, %lu,%lu/s"),
                   s_tm_delay, s_tm_rate10 / 10, s_tm_rate10 % 10);
    else lstrcpynW(buf, res_text(s_res_tm), n);
    buf[n - 1] = 0;
}

static int overall(void)
{
    if (s_res_keys == R_FAIL || s_res_leds == R_FAIL || s_res_ro == R_FAIL) return R_FAIL;
    if (s_res_keys == R_PASS && s_res_leds == R_PASS && s_res_tm == R_PASS) return R_PASS;
    return R_SKIP;
}

BOOL wizard_banner(WzBanner *b)
{
    WCHAR t1[200], t2[200];
    ZeroMemory(b, sizeof(*b));
    if (!s_kind) return FALSE;
    b->tone = 0;
    switch (s_stage) {
    case ST_KEYS:
        lstrcpynW(b->title, T(L"Guided test 1/4: keys", L"Geführter Test 1/4: Tasten"), 120);
        keys_text(t1, 200);
        _snwprintf(b->text, 300, T(L"Press every key once (untested keys blink if enabled). %s.",
                                   L"Jede Taste einmal drücken (ungetestete blinken, falls eingeschaltet). %s."), t1);
        b->btn[0] = T(L"Continue", L"Weiter");
        b->btn[1] = T(L"Cancel", L"Abbrechen");
        b->nbtn = 2;
        break;
    case ST_LEDS:
        lstrcpynW(b->title, T(L"Guided test 2/4: LEDs", L"Geführter Test 2/4: LEDs"), 120);
        lstrcpynW(b->text, T(L"Watch the keyboard: the Num, Caps and Scroll Lock LEDs blink one after another …",
                             L"Auf die Tastatur schauen: die LEDs Num, Caps und Scroll Lock blinken nacheinander …"), 300);
        break;
    case ST_LEDASK:
        lstrcpynW(b->title, T(L"Guided test 2/4: LEDs", L"Geführter Test 2/4: LEDs"), 120);
        lstrcpynW(b->text, T(L"Did all three LEDs on the keyboard light up?",
                             L"Haben alle drei LEDs an der Tastatur geleuchtet?"), 300);
        b->btn[0] = T(L"Yes", L"Ja");
        b->btn[1] = T(L"No", L"Nein");
        b->btn[2] = T(L"Repeat", L"Wiederholen");
        b->nbtn = 3;
        break;
    case ST_TYPEMATIC:
        lstrcpynW(b->title, T(L"Guided test 3/4: auto repeat", L"Geführter Test 3/4: Tastenwiederholung"), 120);
        if (s_res_tm == R_PASS) {
            tm_text(t1, 200);
            _snwprintf(b->text, 300, T(L"Measured: %s. Release the key.", L"Gemessen: %s. Taste loslassen."), t1);
        } else {
            lstrcpynW(b->text, T(L"Hold any key for about two seconds.", L"Eine beliebige Taste etwa zwei Sekunden gedrückt halten."), 300);
        }
        b->btn[0] = T(L"Skip", L"Überspringen");
        b->btn[1] = T(L"Cancel", L"Abbrechen");
        b->nbtn = 2;
        break;
    case ST_ROLLOVER: {
        const RoPattern *p = &ro_patterns[s_pat < ro_pattern_count ? s_pat : 0];
        WCHAR keys[160], name[64];
        int i;
        keys[0] = 0;
        for (i = 0; i < p->n; i++) {
            key_name(p->keys[i], name, 64);
            if (i) lstrcatW(keys, L" + ");
            if (wcslen(keys) + wcslen(name) < 150) lstrcatW(keys, name);
        }
        if (s_kind == WZ_GUIDED)
            _snwprintf(b->title, 120, T(L"Guided test 4/4: rollover %d/%d", L"Geführter Test 4/4: Rollover %d/%d"), s_pat + 1, ro_pattern_count);
        else
            _snwprintf(b->title, 120, T(L"Rollover test %d/%d", L"Rollover-Test %d/%d"), s_pat + 1, ro_pattern_count);
        if (s_pat_done)
            lstrcpynW(b->text, T(L"Reached – release all keys.", L"Geschafft – alle Tasten loslassen."), 300);
        else
            _snwprintf(b->text, 300, T(L"Hold at the same time: %s  (%d / %d held, best %d)",
                                       L"Gleichzeitig halten: %s  (%d / %d gehalten, bestes %d)"),
                       keys, ro_held(&g_kt, p, NULL), p->n, s_ro_best[s_pat]);
        b->btn[0] = T(L"Not possible", L"Geht nicht");
        b->btn[1] = T(L"Cancel", L"Abbrechen");
        b->nbtn = 2;
        break;
    }
    case ST_SUMMARY:
        ro_rating(t2, 200);
        if (s_kind == WZ_ROLLOVER) {
            lstrcpynW(b->title, T(L"Rollover test finished", L"Rollover-Test beendet"), 120);
            _snwprintf(b->text, 300, L"%s", t2);
            b->tone = ro_all_passed() ? 1 : ro_lost() ? 2 : 0;
        } else {
            int o = overall();
            WCHAR tk[120], tt[120];
            keys_text(tk, 120);
            tm_text(tt, 120);
            ro_short(t2, 200);
            _snwprintf(b->title, 120, T(L"Guided test: %s", L"Geführter Test: %s"),
                       o == R_PASS ? T(L"PASSED", L"BESTANDEN") : o == R_FAIL ? T(L"FAILED", L"NICHT BESTANDEN") : T(L"incomplete", L"unvollständig"));
            _snwprintf(b->text, 300, T(L"Keys: %s (%s) · LEDs: %s · Repeat: %s · Rollover: %s",
                                       L"Tasten: %s (%s) · LEDs: %s · Wiederholung: %s · Rollover: %s"),
                       res_text(s_res_keys), tk, res_text(s_res_leds), tt, t2);
            b->tone = o == R_PASS ? 1 : o == R_FAIL ? 2 : 0;
        }
        b->btn[0] = T(L"Save report…", L"Bericht speichern…");
        b->btn[1] = T(L"Close", L"Schließen");
        b->nbtn = 2;
        break;
    }
    b->title[119] = 0;
    b->text[299] = 0;
    return TRUE;
}

void wizard_button(int i)
{
    switch (s_stage) {
    case ST_KEYS:
        if (i == 0) {
            int total, t = count_tested(&total);
            s_res_keys = (t == total && !bad_keys()) ? R_PASS : R_FAIL;
            enter(ST_LEDS);
        } else wizard_cancel();
        break;
    case ST_LEDASK:
        if (i == 2) { enter(ST_LEDS); break; }
        s_res_leds = i == 0 ? R_PASS : R_FAIL;
        enter(ST_TYPEMATIC);
        break;
    case ST_TYPEMATIC:
        if (i == 0) { if (s_res_tm != R_PASS) s_res_tm = R_SKIP; enter(ST_ROLLOVER); }
        else wizard_cancel();
        break;
    case ST_ROLLOVER:
        if (i == 0) { s_ro_res[s_pat] = s_ro_best[s_pat] >= 2 ? R_FAIL : R_SKIP; ro_next(); }
        else wizard_cancel();
        break;
    case ST_SUMMARY:
        if (i == 0) app_save_report();
        else wizard_cancel();
        break;
    }
}

/* ---- scan rate ------------------------------------------------------- */

void wizard_scanrate_text(WCHAR *buf, int n, int ps2)
{
    unsigned long iv = sr_interval(&g_sr);
    unsigned r = sr_rate(&g_sr);
    if (!iv)
        lstrcpynW(buf, T(L"Scan rate: – (roll your fingers quickly over several keys)",
                         L"Scanrate: – (mit den Fingern schnell über mehrere Tasten rollen)"), n);
    else if (ps2)
        _snwprintf(buf, n, T(L"Scan rate: PS/2 sends without polling; shortest gap %lu.%lu ms (%lu samples)",
                             L"Scanrate: PS/2 sendet ohne Polling; kürzester Abstand %lu,%lu ms (%lu Werte)"),
                   iv / 1000, iv % 1000 / 100, g_sr.n);
    else
        _snwprintf(buf, n, T(L"Scan rate ≈ %u Hz (shortest gap %lu.%lu ms, %lu samples; estimate)",
                             L"Scanrate ≈ %u Hz (kürzester Abstand %lu,%lu ms, %lu Werte; Schätzung)"),
                   r, iv / 1000, iv % 1000 / 100, g_sr.n);
    buf[n - 1] = 0;
}

/* lines for the text report, "" if nothing was tested */
void wizard_report_text(WCHAR *buf, int n)
{
    WCHAR t[300];
    buf[0] = 0;
    if (s_ro_ran) {
        int i, j;
        ro_rating(t, 300);
        _snwprintf(buf, n, T(L"Rollover: %s\r\n", L"Rollover: %s\r\n"), t);
        for (i = 0; i < ro_pattern_count; i++) {
            WCHAR line[300], name[64];
            const RoPattern *p = &ro_patterns[i];
            line[0] = 0;
            for (j = 0; j < p->n; j++) {
                key_name(p->keys[j], name, 64);
                if (j) lstrcatW(line, L"+");
                lstrcatW(line, name);
            }
            _snwprintf(t, 300, L"    %-60s %s (%d/%d)\r\n", line, res_text(s_ro_res[i]), s_ro_best[i], p->n);
            t[299] = 0;
            if ((int)(wcslen(buf) + wcslen(t)) < n) lstrcatW(buf, t);
        }
    }
    if (s_guided_ran) {
        WCHAR tk[120], tt[120];
        int o = overall();
        keys_text(tk, 120);
        tm_text(tt, 120);
        _snwprintf(t, 300, T(L"Guided test: %s\r\n    Keys: %s (%s)\r\n    LEDs: %s\r\n    Auto repeat: %s\r\n",
                             L"Geführter Test: %s\r\n    Tasten: %s (%s)\r\n    LEDs: %s\r\n    Tastenwiederholung: %s\r\n"),
                   o == R_PASS ? T(L"PASSED", L"BESTANDEN") : o == R_FAIL ? T(L"FAILED", L"NICHT BESTANDEN") : T(L"incomplete", L"unvollständig"),
                   res_text(s_res_keys), tk, res_text(s_res_leds), tt);
        t[299] = 0;
        if ((int)(wcslen(buf) + wcslen(t)) < n) lstrcatW(buf, t);
    }
}

/* 0 = untested, 1 = passed, 2 = failed (for the exit code / JSON) */
int wizard_verdict(void)
{
    int o;
    if (!s_guided_ran) return 0;
    o = overall();
    return o == R_PASS ? 1 : o == R_FAIL ? 2 : 0;
}

/* layoutfile.c - read keyboard layouts from text files (C89).
 *
 *   # comment
 *   code    xt83                 stable id (letters, digits, - and _)
 *   name    IBM PC/XT 83 keys    English name
 *   name_de IBM PC/XT 83 Tasten  German name (optional)
 *   labels  at                   built-in label set used for missing labels:
 *                                us, uk, de, at (default us)
 *   lang    en-us                optional
 *   leds    none | X Y           LED position (default none)
 *   key  ID X Y W H [label]      key; ID = scan code set 1 in hex (E0xx for
 *                                extended keys, E11D = Pause); X Y W H in
 *                                quarter key units (4 = one key)
 *   lkey ID X Y W H X2 Y2 W2 H2 [label]   L-shaped key (ISO Enter)
 *
 * Labels are UTF-8; \n separates the shifted (top) and unshifted legend.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "keycodes.h"
#include "layouts.h"

static void set_err(char *err, int nerr, int line, const char *msg)
{
    char tmp[200];
    if (!err || nerr <= 0) return;
    if (line) sprintf(tmp, "line %d: ", line); else tmp[0] = 0;
    strncat(tmp, msg, sizeof(tmp) - strlen(tmp) - 1);
    strncpy(err, tmp, (size_t)nerr - 1);
    err[nerr - 1] = 0;
}

static char *dupstr(const char *s, size_t n)
{
    char *d = (char *)malloc(n + 1);
    if (d) { memcpy(d, s, n); d[n] = 0; }
    return d;
}

/* copies a label, turning \n into a line break and \\ into \ */
static char *dup_label(const char *s)
{
    size_t n = strlen(s), i, j;
    char *d = (char *)malloc(n + 1);
    if (!d) return 0;
    for (i = j = 0; i < n; i++) {
        if (s[i] == '\\' && s[i + 1] == 'n') { d[j++] = '\n'; i++; }
        else if (s[i] == '\\' && s[i + 1] == '\\') { d[j++] = '\\'; i++; }
        else d[j++] = s[i];
    }
    d[j] = 0;
    return d;
}

static const char *skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t') p++;
    return p;
}

/* next whitespace separated word into buf */
static const char *word(const char *p, char *buf, int n)
{
    int i = 0;
    p = skip_ws(p);
    while (*p && *p != ' ' && *p != '\t') {
        if (i < n - 1) buf[i++] = *p;
        p++;
    }
    buf[i] = 0;
    return p;
}

LayoutDef *layout_parse(const char *text, char *err, int nerr)
{
    LayoutDef *l = 0;
    Geometry *g = 0;
    LabelSet *ls = 0;
    KeyGeo *keys = 0;
    KeyLabel *labels = 0;
    int nkeys = 0, capk = 0, nlab = 0, line = 0, i;
    char *code = 0, *name = 0, *name_de = 0, *lang = 0;
    const LabelSet *base = labelset_by_code("us");
    int led_x = 0xFF, led_y = 0xFF;
    const char *p = text;

    if (err && nerr > 0) err[0] = 0;
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;

    while (*p) {
        char ln[512], kw[32], tmp[64];
        const char *q;
        size_t n = strcspn(p, "\r\n");
        line++;
        if (n >= sizeof(ln)) { set_err(err, nerr, line, "line too long"); goto fail; }
        memcpy(ln, p, n);
        ln[n] = 0;
        p += n;
        if (*p == '\r') p++;
        if (*p == '\n') p++;
        /* strip comments (# at the start or after whitespace) and trailing blanks */
        for (i = 0; ln[i]; i++)
            if (ln[i] == '#' && (i == 0 || ln[i - 1] == ' ' || ln[i - 1] == '\t')) { ln[i] = 0; break; }
        n = strlen(ln);
        while (n && (ln[n - 1] == ' ' || ln[n - 1] == '\t')) ln[--n] = 0;
        q = word(ln, kw, sizeof(kw));
        if (!kw[0]) continue;
        q = skip_ws(q);

        if (!strcmp(kw, "code")) {
            for (i = 0; q[i]; i++)
                if (!((q[i] >= 'a' && q[i] <= 'z') || (q[i] >= 'A' && q[i] <= 'Z') ||
                      (q[i] >= '0' && q[i] <= '9') || q[i] == '-' || q[i] == '_')) {
                    set_err(err, nerr, line, "code: only letters, digits, - and _");
                    goto fail;
                }
            if (!q[0] || strlen(q) > 31) { set_err(err, nerr, line, "code: 1 to 31 characters"); goto fail; }
            free(code); code = dupstr(q, strlen(q));
        } else if (!strcmp(kw, "name")) {
            free(name); name = dupstr(q, strlen(q));
        } else if (!strcmp(kw, "name_de")) {
            free(name_de); name_de = dupstr(q, strlen(q));
        } else if (!strcmp(kw, "lang")) {
            free(lang); lang = dupstr(q, strlen(q));
        } else if (!strcmp(kw, "labels")) {
            base = labelset_by_code(q);
            if (!base) { set_err(err, nerr, line, "labels: use us, uk, de or at"); goto fail; }
        } else if (!strcmp(kw, "leds")) {
            if (!strcmp(q, "none")) led_x = led_y = 0xFF;
            else if (sscanf(q, "%d %d", &led_x, &led_y) != 2 || led_x < 0 || led_x > 250 || led_y < 0 || led_y > 250) {
                set_err(err, nerr, line, "leds: \"none\" or X Y");
                goto fail;
            }
        } else if (!strcmp(kw, "key") || !strcmp(kw, "lkey")) {
            int lshape = kw[0] == 'l', v[9], nv = lshape ? 9 : 5;
            unsigned long id;
            char *end;
            KeyGeo *k;
            q = word(q, tmp, sizeof(tmp));
            id = strtoul(tmp, &end, 16);
            if (!tmp[0] || *end || kc_index((unsigned)id) < 0) {
                set_err(err, nerr, line, "unknown key id (scan code set 1 in hex, e.g. 1E, E01C, E11D)");
                goto fail;
            }
            for (i = 1; i < nv; i++) {
                q = word(q, tmp, sizeof(tmp));
                v[i] = (int)strtol(tmp, &end, 10);
                if (!tmp[0] || *end || v[i] < 0 || v[i] > 250) {
                    set_err(err, nerr, line, lshape ? "expected: lkey ID X Y W H X2 Y2 W2 H2 [label]"
                                                     : "expected: key ID X Y W H [label]");
                    goto fail;
                }
            }
            if (v[3] == 0 || v[4] == 0 || (lshape && (v[7] == 0 || v[8] == 0))) {
                set_err(err, nerr, line, "width and height must not be 0");
                goto fail;
            }
            for (i = 0; i < nkeys; i++)
                if (keys[i].id == (unsigned short)id) { set_err(err, nerr, line, "key id used twice"); goto fail; }
            if (nkeys == capk) {
                KeyGeo *nk;
                KeyLabel *nl;
                capk = capk ? capk * 2 : 64;
                nk = (KeyGeo *)realloc(keys, (size_t)capk * sizeof(KeyGeo));
                if (!nk) { set_err(err, nerr, line, "out of memory"); goto fail; }
                keys = nk;
                nl = (KeyLabel *)realloc(labels, (size_t)capk * sizeof(KeyLabel));
                if (!nl) { set_err(err, nerr, line, "out of memory"); goto fail; }
                labels = nl;
            }
            k = &keys[nkeys++];
            memset(k, 0, sizeof(*k));
            k->id = (unsigned short)id;
            k->x = (unsigned char)v[1]; k->y = (unsigned char)v[2];
            k->w = (unsigned char)v[3]; k->h = (unsigned char)v[4];
            if (lshape) {
                k->x2 = (unsigned char)v[5]; k->y2 = (unsigned char)v[6];
                k->w2 = (unsigned char)v[7]; k->h2 = (unsigned char)v[8];
            }
            q = skip_ws(q);
            if (*q) {
                labels[nlab].id = k->id;
                labels[nlab].label = dup_label(q);
                if (!labels[nlab].label) { set_err(err, nerr, line, "out of memory"); goto fail; }
                nlab++;
            }
        } else {
            sprintf(tmp, "unknown keyword \"%.20s\"", kw);
            set_err(err, nerr, line, tmp);
            goto fail;
        }
    }

    if (!code || !name) { set_err(err, nerr, 0, "\"code\" and \"name\" are required"); goto fail; }
    if (!nkeys) { set_err(err, nerr, 0, "no keys"); goto fail; }

    l = (LayoutDef *)malloc(sizeof(LayoutDef));
    g = (Geometry *)malloc(sizeof(Geometry));
    ls = (LabelSet *)malloc(sizeof(LabelSet));
    if (!l || !g || !ls) { set_err(err, nerr, 0, "out of memory"); goto fail; }
    g->code = code;
    g->keys = keys;
    g->count = nkeys;
    g->w = g->h = 0;
    for (i = 0; i < nkeys; i++) {
        const KeyGeo *k = &keys[i];
        int r = k->x + k->w, b = k->y + k->h;
        if (k->w2) {
            if (k->x2 + k->w2 > r) r = k->x2 + k->w2;
            if (k->y2 + k->h2 > b) b = k->y2 + k->h2;
        }
        if (r > g->w) g->w = (unsigned char)(r > 250 ? 250 : r);
        if (b > g->h) g->h = (unsigned char)(b > 250 ? 250 : b);
    }
    if (led_x != 0xFF && led_x + 16 > g->w) g->w = (unsigned char)(led_x + 16);
    g->led_x = (unsigned char)led_x;
    g->led_y = (unsigned char)led_y;
    ls->code = code;
    ls->labels = labels;
    ls->count = nlab;
    ls->parent = base;
    l->code = code;
    l->name_en = name;
    l->name_de = name_de ? name_de : name;
    l->geo = g;
    l->labels = ls;
    l->lang = lang ? lang : "";
    return l;

fail:
    for (i = 0; i < nlab; i++) free((void *)labels[i].label);
    free(labels); free(keys); free(code); free(name); free(name_de); free(lang);
    free(l); free(g); free(ls);
    return 0;
}

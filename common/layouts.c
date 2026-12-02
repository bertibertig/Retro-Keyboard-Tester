/* layouts.c - keyboard geometries and label sets (C89, UTF-8 source) */
#include <string.h>
#include "keycodes.h"
#include "layouts.h"

#define K(id, x, y, w)                   { id, x, y, w, 4, 0, 0, 0, 0 }
#define KH(id, x, y, w, h)               { id, x, y, w, h, 0, 0, 0, 0 }
#define KL(id, x, y, w, h, x2, y2, w2, h2) { id, x, y, w, h, x2, y2, w2, h2 }

/* ---- building blocks of the 101/102/104/105 key layouts ------------- */

#define ROW_FUNCTION \
    K(0x01, 0, 0, 4), \
    K(0x3B, 8, 0, 4), K(0x3C, 12, 0, 4), K(0x3D, 16, 0, 4), K(0x3E, 20, 0, 4), \
    K(0x3F, 26, 0, 4), K(0x40, 30, 0, 4), K(0x41, 34, 0, 4), K(0x42, 38, 0, 4), \
    K(0x43, 44, 0, 4), K(0x44, 48, 0, 4), K(0x57, 52, 0, 4), K(0x58, 56, 0, 4), \
    K(0xE037, 61, 0, 4), K(0x46, 65, 0, 4), K(KC_PAUSE, 69, 0, 4)

#define BLOCK_NAV \
    K(0xE052, 61, 6, 4), K(0xE047, 65, 6, 4), K(0xE049, 69, 6, 4), \
    K(0xE053, 61, 10, 4), K(0xE04F, 65, 10, 4), K(0xE051, 69, 10, 4), \
    K(0xE048, 65, 18, 4), \
    K(0xE04B, 61, 22, 4), K(0xE050, 65, 22, 4), K(0xE04D, 69, 22, 4)

#define BLOCK_NUMPAD \
    K(0x45, 74, 6, 4), K(0xE035, 78, 6, 4), K(0x37, 82, 6, 4), K(0x4A, 86, 6, 4), \
    K(0x47, 74, 10, 4), K(0x48, 78, 10, 4), K(0x49, 82, 10, 4), KH(0x4E, 86, 10, 4, 8), \
    K(0x4B, 74, 14, 4), K(0x4C, 78, 14, 4), K(0x4D, 82, 14, 4), \
    K(0x4F, 74, 18, 4), K(0x50, 78, 18, 4), K(0x51, 82, 18, 4), KH(0xE01C, 86, 18, 4, 8), \
    K(0x52, 74, 22, 8), K(0x53, 82, 22, 4)

#define ROW_NUMBER(ox, y) \
    K(0x29, ox + 0, y, 4), K(0x02, ox + 4, y, 4), K(0x03, ox + 8, y, 4), \
    K(0x04, ox + 12, y, 4), K(0x05, ox + 16, y, 4), K(0x06, ox + 20, y, 4), \
    K(0x07, ox + 24, y, 4), K(0x08, ox + 28, y, 4), K(0x09, ox + 32, y, 4), \
    K(0x0A, ox + 36, y, 4), K(0x0B, ox + 40, y, 4), K(0x0C, ox + 44, y, 4), \
    K(0x0D, ox + 48, y, 4)

/* Q..] starting at ox */
#define ROW_QWERTY(ox, y) \
    K(0x10, ox + 0, y, 4), K(0x11, ox + 4, y, 4), K(0x12, ox + 8, y, 4), \
    K(0x13, ox + 12, y, 4), K(0x14, ox + 16, y, 4), K(0x15, ox + 20, y, 4), \
    K(0x16, ox + 24, y, 4), K(0x17, ox + 28, y, 4), K(0x18, ox + 32, y, 4), \
    K(0x19, ox + 36, y, 4), K(0x1A, ox + 40, y, 4), K(0x1B, ox + 44, y, 4)

/* A..' starting at ox */
#define ROW_HOME(ox, y) \
    K(0x1E, ox + 0, y, 4), K(0x1F, ox + 4, y, 4), K(0x20, ox + 8, y, 4), \
    K(0x21, ox + 12, y, 4), K(0x22, ox + 16, y, 4), K(0x23, ox + 20, y, 4), \
    K(0x24, ox + 24, y, 4), K(0x25, ox + 28, y, 4), K(0x26, ox + 32, y, 4), \
    K(0x27, ox + 36, y, 4), K(0x28, ox + 40, y, 4)

/* Z../ starting at ox */
#define ROW_BOTTOM(ox, y) \
    K(0x2C, ox + 0, y, 4), K(0x2D, ox + 4, y, 4), K(0x2E, ox + 8, y, 4), \
    K(0x2F, ox + 12, y, 4), K(0x30, ox + 16, y, 4), K(0x31, ox + 20, y, 4), \
    K(0x32, ox + 24, y, 4), K(0x33, ox + 28, y, 4), K(0x34, ox + 32, y, 4), \
    K(0x35, ox + 36, y, 4)

#define ANSI_ALPHA \
    ROW_NUMBER(0, 6), K(0x0E, 52, 6, 8), \
    K(0x0F, 0, 10, 6), ROW_QWERTY(6, 10), K(0x2B, 54, 10, 6), \
    K(0x3A, 0, 14, 7), ROW_HOME(7, 14), K(0x1C, 51, 14, 9), \
    K(0x2A, 0, 18, 9), ROW_BOTTOM(9, 18), K(0x36, 49, 18, 11)

#define ISO_ALPHA \
    ROW_NUMBER(0, 6), K(0x0E, 52, 6, 8), \
    K(0x0F, 0, 10, 6), ROW_QWERTY(6, 10), KL(0x1C, 54, 10, 6, 4, 55, 14, 5, 4), \
    K(0x3A, 0, 14, 7), ROW_HOME(7, 14), K(0x2B, 51, 14, 4), \
    K(0x2A, 0, 18, 5), K(0x56, 5, 18, 4), ROW_BOTTOM(9, 18), K(0x36, 49, 18, 11)

#define ROW_SPACE_104 \
    K(0x1D, 0, 22, 5), K(0xE05B, 5, 22, 5), K(0x38, 10, 22, 5), K(0x39, 15, 22, 25), \
    K(0xE038, 40, 22, 5), K(0xE05C, 45, 22, 5), K(0xE05D, 50, 22, 5), K(0xE01D, 55, 22, 5)

#define ROW_SPACE_101 \
    K(0x1D, 0, 22, 6), K(0x38, 10, 22, 6), K(0x39, 16, 22, 28), \
    K(0xE038, 44, 22, 6), K(0xE01D, 54, 22, 6)

static const KeyGeo keys_ansi104[] = {
    ROW_FUNCTION, ANSI_ALPHA, ROW_SPACE_104, BLOCK_NAV, BLOCK_NUMPAD
};
static const KeyGeo keys_ansi101[] = {
    ROW_FUNCTION, ANSI_ALPHA, ROW_SPACE_101, BLOCK_NAV, BLOCK_NUMPAD
};
static const KeyGeo keys_iso105[] = {
    ROW_FUNCTION, ISO_ALPHA, ROW_SPACE_104, BLOCK_NAV, BLOCK_NUMPAD
};
static const KeyGeo keys_iso102[] = {
    ROW_FUNCTION, ISO_ALPHA, ROW_SPACE_101, BLOCK_NAV, BLOCK_NUMPAD
};

/* IBM PC/AT 84 keys (1984): function keys in two columns on the left,
   Esc on the numeric keypad, separate SysRq key. Main block starts at 9,
   keypad at 70. */
static const KeyGeo keys_at84[] = {
    K(0x3B, 0, 0, 4), K(0x3C, 4, 0, 4), K(0x3D, 0, 4, 4), K(0x3E, 4, 4, 4),
    K(0x3F, 0, 8, 4), K(0x40, 4, 8, 4), K(0x41, 0, 12, 4), K(0x42, 4, 12, 4),
    K(0x43, 0, 16, 4), K(0x44, 4, 16, 4),
    ROW_NUMBER(9, 0), K(0x2B, 61, 0, 4), K(0x0E, 65, 0, 4),
    K(0x0F, 9, 4, 6), ROW_QWERTY(15, 4), KL(0x1C, 63, 4, 6, 4, 60, 8, 9, 4),
    K(0x1D, 9, 8, 7), ROW_HOME(16, 8),
    K(0x2A, 9, 12, 9), ROW_BOTTOM(18, 12), K(0x36, 58, 12, 7), K(0x37, 65, 12, 4),
    K(0x38, 9, 16, 6), K(0x39, 17, 16, 40), K(0x3A, 59, 16, 10),
    K(0x01, 70, 0, 4), K(0x45, 74, 0, 4), K(0x46, 78, 0, 4), K(0x54, 82, 0, 4),
    K(0x47, 70, 4, 4), K(0x48, 74, 4, 4), K(0x49, 78, 4, 4), K(0x4A, 82, 4, 4),
    K(0x4B, 70, 8, 4), K(0x4C, 74, 8, 4), K(0x4D, 78, 8, 4), KH(0x4E, 82, 8, 4, 12),
    K(0x4F, 70, 12, 4), K(0x50, 74, 12, 4), K(0x51, 78, 12, 4),
    K(0x52, 70, 16, 8), K(0x53, 78, 16, 4)
};

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static const Geometry geo_ansi104 = { "ansi104", keys_ansi104, COUNT(keys_ansi104), 90, 26, 74, 0 };
static const Geometry geo_ansi101 = { "ansi101", keys_ansi101, COUNT(keys_ansi101), 90, 26, 74, 0 };
static const Geometry geo_iso105  = { "iso105",  keys_iso105,  COUNT(keys_iso105),  90, 26, 74, 0 };
static const Geometry geo_iso102  = { "iso102",  keys_iso102,  COUNT(keys_iso102),  90, 26, 74, 0 };
static const Geometry geo_at84    = { "at84",    keys_at84,    COUNT(keys_at84),    86, 20, 0xFF, 0xFF };

/* ---- label sets ------------------------------------------------------ */

/* language independent / English defaults */
static const KeyLabel lbl_us[] = {
    {0x01, "Esc"}, {0x3B, "F1"}, {0x3C, "F2"}, {0x3D, "F3"}, {0x3E, "F4"},
    {0x3F, "F5"}, {0x40, "F6"}, {0x41, "F7"}, {0x42, "F8"}, {0x43, "F9"},
    {0x44, "F10"}, {0x57, "F11"}, {0x58, "F12"},
    {0xE037, "Print\nScreen"}, {0x46, "Scroll\nLock"}, {KC_PAUSE, "Pause\nBreak"},
    {0x29, "~\n`"}, {0x02, "!\n1"}, {0x03, "@\n2"}, {0x04, "#\n3"}, {0x05, "$\n4"},
    {0x06, "%\n5"}, {0x07, "^\n6"}, {0x08, "&\n7"}, {0x09, "*\n8"}, {0x0A, "(\n9"},
    {0x0B, ")\n0"}, {0x0C, "_\n-"}, {0x0D, "+\n="}, {0x0E, "Backspace"},
    {0x0F, "Tab"}, {0x10, "Q"}, {0x11, "W"}, {0x12, "E"}, {0x13, "R"}, {0x14, "T"},
    {0x15, "Y"}, {0x16, "U"}, {0x17, "I"}, {0x18, "O"}, {0x19, "P"},
    {0x1A, "{\n["}, {0x1B, "}\n]"}, {0x2B, "|\n\\"},
    {0x3A, "Caps Lock"}, {0x1E, "A"}, {0x1F, "S"}, {0x20, "D"}, {0x21, "F"},
    {0x22, "G"}, {0x23, "H"}, {0x24, "J"}, {0x25, "K"}, {0x26, "L"},
    {0x27, ":\n;"}, {0x28, "\"\n'"}, {0x1C, "Enter"},
    {0x2A, "Shift"}, {0x56, "|\n\\"}, {0x2C, "Z"}, {0x2D, "X"}, {0x2E, "C"},
    {0x2F, "V"}, {0x30, "B"}, {0x31, "N"}, {0x32, "M"}, {0x33, "<\n,"},
    {0x34, ">\n."}, {0x35, "?\n/"}, {0x36, "Shift"},
    {0x1D, "Ctrl"}, {0xE05B, "Win"}, {0x38, "Alt"}, {0x39, ""},
    {0xE038, "Alt"}, {0xE05C, "Win"}, {0xE05D, "Menu"}, {0xE01D, "Ctrl"},
    {0xE052, "Insert"}, {0xE047, "Home"}, {0xE049, "Page\nUp"},
    {0xE053, "Delete"}, {0xE04F, "End"}, {0xE051, "Page\nDown"},
    {0xE048, "\xE2\x86\x91"}, {0xE04B, "\xE2\x86\x90"},
    {0xE050, "\xE2\x86\x93"}, {0xE04D, "\xE2\x86\x92"},
    {0x45, "Num\nLock"}, {0xE035, "/"}, {0x37, "*"}, {0x4A, "-"},
    {0x47, "7"}, {0x48, "8"}, {0x49, "9"}, {0x4E, "+"},
    {0x4B, "4"}, {0x4C, "5"}, {0x4D, "6"},
    {0x4F, "1"}, {0x50, "2"}, {0x51, "3"}, {0xE01C, "Enter"},
    {0x52, "0"}, {0x53, "."}, {0x54, "Sys\nRq"}
};

/* IBM PC/AT: PrtSc shares the keypad * key */
static const KeyLabel lbl_at[] = {
    {0x37, "PrtSc\n*"}, {0x1D, "Ctrl"}, {0x45, "Num\nLock"}, {0x46, "Scroll\nLock"}
};

static const KeyLabel lbl_uk[] = {
    {0x29, "\xC2\xAC\n`"}, {0x03, "\"\n2"}, {0x04, "\xC2\xA3\n3"},
    {0x28, "@\n'"}, {0x2B, "~\n#"}, {0x56, "|\n\\"}, {0xE038, "Alt Gr"}
};

static const KeyLabel lbl_de[] = {
    {0x01, "Esc"}, {0xE037, "Druck"}, {0x46, "Rollen"}, {KC_PAUSE, "Pause"},
    {0x29, "\xC2\xB0\n^"}, {0x02, "!\n1"}, {0x03, "\"\n2"}, {0x04, "\xC2\xA7\n3"},
    {0x05, "$\n4"}, {0x06, "%\n5"}, {0x07, "&\n6"}, {0x08, "/\n7"},
    {0x09, "(\n8"}, {0x0A, ")\n9"}, {0x0B, "=\n0"}, {0x0C, "?\n\xC3\x9F"},
    {0x0D, "`\n\xC2\xB4"}, {0x0E, "\xE2\x86\x90"},
    {0x15, "Z"}, {0x1A, "\xC3\x9C"}, {0x1B, "*\n+"},
    {0x3A, "Feststell"}, {0x27, "\xC3\x96"}, {0x28, "\xC3\x84"}, {0x2B, "'\n#"},
    {0x2A, "Umsch"}, {0x56, ">\n<"}, {0x2C, "Y"}, {0x33, ";\n,"},
    {0x34, ":\n."}, {0x35, "_\n-"}, {0x36, "Umschalt"},
    {0x1D, "Strg"}, {0xE038, "Alt Gr"}, {0xE05D, "Men\xC3\xBC"}, {0xE01D, "Strg"},
    {0xE052, "Einfg"}, {0xE047, "Pos1"}, {0xE049, "Bild\n\xE2\x86\x91"},
    {0xE053, "Entf"}, {0xE04F, "Ende"}, {0xE051, "Bild\n\xE2\x86\x93"},
    {0x45, "Num"}, {0x53, ","}, {0x54, "S-Abf"}
};

static const LabelSet ls_us = { "us", lbl_us, COUNT(lbl_us), 0 };
static const LabelSet ls_at = { "at", lbl_at, COUNT(lbl_at), &ls_us };
static const LabelSet ls_uk = { "uk", lbl_uk, COUNT(lbl_uk), &ls_us };
static const LabelSet ls_de = { "de", lbl_de, COUNT(lbl_de), &ls_us };

const LayoutDef rkt_layouts[] = {
    { "de-iso105", "German - ISO 105 (QWERTZ)", "Deutsch - ISO 105 (QWERTZ)",
      &geo_iso105, &ls_de, "de" },
    { "de-iso102", "German - ISO 102 (no Win keys)", "Deutsch - ISO 102 (ohne Win-Tasten)",
      &geo_iso102, &ls_de, "de" },
    { "us-ansi104", "English (US) - ANSI 104", "Englisch (US) - ANSI 104",
      &geo_ansi104, &ls_us, "en-us" },
    { "us-ansi101", "English (US) - ANSI 101 (no Win keys)", "Englisch (US) - ANSI 101 (ohne Win-Tasten)",
      &geo_ansi101, &ls_us, "en-us" },
    { "uk-iso105", "English (UK) - ISO 105", "Englisch (UK) - ISO 105",
      &geo_iso105, &ls_uk, "en-gb" },
    { "us-at84", "IBM PC/AT 84 (US)", "IBM PC/AT 84 (US)",
      &geo_at84, &ls_at, "en-us" }
};
const int rkt_layout_count = COUNT(rkt_layouts);

const char *layout_label(const LayoutDef *l, unsigned id)
{
    const LabelSet *s;
    const char *n;
    int i;
    for (s = l->labels; s; s = s->parent)
        for (i = 0; i < s->count; i++)
            if (s->labels[i].id == id) return s->labels[i].label;
    n = kc_name(id);
    return n ? n : "?";
}

int layout_find(const LayoutDef *l, unsigned id)
{
    int i, pass;
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < l->geo->count; i++)
            if (l->geo->keys[i].id == id) return i;
        id = kc_alias(id);
        if (!id) break;
    }
    return -1;
}

/* ---- registry: built-in layouts plus layouts loaded from files ---- */

#define MAX_LAYOUTS 64
static const LayoutDef *reg[MAX_LAYOUTS];
static int nreg;

static void reg_init(void)
{
    int i;
    if (nreg) return;
    for (i = 0; i < rkt_layout_count && i < MAX_LAYOUTS; i++) reg[nreg++] = &rkt_layouts[i];
}

int layout_total(void)
{
    reg_init();
    return nreg;
}

const LayoutDef *layout_get(int i)
{
    reg_init();
    return (i >= 0 && i < nreg) ? reg[i] : reg[0];
}

int layout_index(const LayoutDef *l)
{
    int i;
    reg_init();
    for (i = 0; i < nreg; i++) if (reg[i] == l) return i;
    return -1;
}

int layout_by_code(const char *code)
{
    int i;
    reg_init();
    for (i = 0; i < nreg; i++)
        if (strcmp(reg[i]->code, code) == 0) return i;
    return -1;
}

int layout_register(const LayoutDef *l)
{
    int i = layout_by_code(l->code);
    if (i >= 0) {
        if (i < rkt_layout_count) return -1;    /* built-in codes are reserved */
        reg[i] = l;
        return i;
    }
    if (nreg >= MAX_LAYOUTS) return -1;
    reg[nreg] = l;
    return nreg++;
}

const LabelSet *labelset_by_code(const char *code)
{
    if (strcmp(code, "us") == 0) return &ls_us;
    if (strcmp(code, "at") == 0) return &ls_at;
    if (strcmp(code, "uk") == 0) return &ls_uk;
    if (strcmp(code, "de") == 0) return &ls_de;
    return 0;
}

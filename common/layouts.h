/*
 * layouts.h - physical keyboard geometries and label sets (C89).
 *
 * Geometry is in quarter key units (1u = 4). A layout is a geometry
 * plus a label set. Labels are UTF-8; frontends convert them
 * (Windows: UTF-16, DOS: code page 437/850). A '\n' in a label separates
 * the shifted (top) from the unshifted (bottom) legend.
 */
#ifndef RKT_LAYOUTS_H
#define RKT_LAYOUTS_H

typedef struct {
    unsigned short id;              /* key id, see keycodes.h */
    unsigned char x, y, w, h;       /* main rectangle */
    unsigned char x2, y2, w2, h2;   /* second rectangle of L-shaped keys, w2 == 0: none */
} KeyGeo;

typedef struct {
    const char *code;               /* "iso105", ... */
    const KeyGeo *keys;
    int count;
    unsigned char w, h;             /* total size */
    unsigned char led_x, led_y;     /* position of the 3 LEDs (16x4), 0xFF: none */
} Geometry;

typedef struct { unsigned short id; const char *label; } KeyLabel;

typedef struct LabelSet {
    const char *code;               /* "us", "uk", "de" */
    const KeyLabel *labels;
    int count;
    const struct LabelSet *parent;  /* fallback */
} LabelSet;

typedef struct {
    const char *code;               /* stable id, e.g. "de-iso105" */
    const char *name_en;
    const char *name_de;
    const Geometry *geo;
    const LabelSet *labels;
    const char *lang;               /* "de", "en-us", "en-gb" */
} LayoutDef;

extern const LayoutDef rkt_layouts[];
extern const int rkt_layout_count;

/* label of a key in a layout (UTF-8), falls back to kc_name, never 0 */
const char *layout_label(const LayoutDef *l, unsigned id);

/* index of the key in the geometry, or -1. Also tries kc_alias. */
int layout_find(const LayoutDef *l, unsigned id);

/* All layouts (built-in first, then loaded ones). g_layout pointers stay valid. */
int layout_total(void);
const LayoutDef *layout_get(int i);
int layout_index(const LayoutDef *l);

/* index of the layout with the given code, or -1 */
int layout_by_code(const char *code);

/* adds a loaded layout (replaces a loaded one with the same code);
   returns its index, -1 if full or the code belongs to a built-in layout */
int layout_register(const LayoutDef *l);

/* built-in label set "us", "uk", "de", "at" or 0 */
const LabelSet *labelset_by_code(const char *code);

/* ---- layoutfile.c: layouts from text files -------------------------- */

/* Parses a layout description (format: see docs/LAYOUTS.md). Returns a
   malloc'ed layout or 0 with a message in err ("line 12: ..."). */
LayoutDef *layout_parse(const char *text, char *err, int nerr);

#endif

/* rollover.c - rollover test patterns (C89) */
#include "rollover.h"

const RoPattern ro_patterns[] = {
    /* S D F */
    { { 0x1F, 0x20, 0x21 }, 3 },
    /* A S D F */
    { { 0x1E, 0x1F, 0x20, 0x21 }, 4 },
    /* W A S D + Shift + Space (games) */
    { { 0x11, 0x1E, 0x1F, 0x20, 0x2A, 0x39 }, 6 },
    /* Ctrl + Shift + Alt + W A S D */
    { { 0x1D, 0x2A, 0x38, 0x11, 0x1E, 0x1F, 0x20 }, 7 },
    /* Q W E R T + A S D F G */
    { { 0x10, 0x11, 0x12, 0x13, 0x14, 0x1E, 0x1F, 0x20, 0x21, 0x22 }, 10 },
    /* 1 2 3 4 5 6 7 8 9 0 */
    { { 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B }, 10 },
    /* home row A..L + Shift + Space */
    { { 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x2A, 0x39 }, 11 }
};
const int ro_pattern_count = (int)(sizeof(ro_patterns) / sizeof(ro_patterns[0]));

int ro_contains(const RoPattern *p, unsigned id)
{
    int i;
    for (i = 0; i < p->n; i++) if (p->keys[i] == id) return 1;
    return 0;
}

int ro_held(const KtState *s, const RoPattern *p, unsigned *missing)
{
    int i, n = 0;
    if (missing) *missing = 0;
    for (i = 0; i < p->n; i++) {
        if (kt_state(s, p->keys[i]) & KT_HELD) n++;
        else if (missing && !*missing) *missing = p->keys[i];
    }
    return n;
}

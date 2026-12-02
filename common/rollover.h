/*
 * rollover.h - key rollover / ghosting test patterns (C89).
 * Patterns use physical key ids (scan code set 1), so they work with
 * every layout.
 */
#ifndef RKT_ROLLOVER_H
#define RKT_ROLLOVER_H

#include "kbtest.h"

#define RO_MAX_KEYS 12

typedef struct {
    unsigned short keys[RO_MAX_KEYS];
    int n;
} RoPattern;

extern const RoPattern ro_patterns[];
extern const int ro_pattern_count;

/* number of pattern keys currently held; *missing gets the first key
   that is not held (0 if all are) */
int ro_held(const KtState *s, const RoPattern *p, unsigned *missing);

/* 1 if id belongs to the pattern */
int ro_contains(const RoPattern *p, unsigned id);

#endif

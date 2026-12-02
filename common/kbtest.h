/*
 * kbtest.h - platform independent key test logic (C89).
 *
 * Feed every make/break event with a millisecond timestamp into kt_event().
 * The state tracks held/tested keys, chatter (bounce), rollover and the
 * typematic (auto repeat) delay and rate.
 */
#ifndef RKT_KBTEST_H
#define RKT_KBTEST_H

#include "keycodes.h"

/* KtKey.state flags */
#define KT_HELD     0x01
#define KT_TESTED   0x02
#define KT_CHATTER  0x04
#define KT_HADUP    0x08

/* kt_event() result flags */
#define KT_EV_DOWN    0x01
#define KT_EV_UP      0x02
#define KT_EV_REPEAT  0x04
#define KT_EV_CHATTER 0x08
#define KT_EV_STRAY   0x10   /* break without make */

#define KT_DEFAULT_CHATTER_MS 30UL

typedef struct {
    unsigned char state;
    unsigned short downs, repeats, chatters;
    unsigned long t_down, t_up, t_first_rep;
} KtKey;

typedef struct {
    KtKey key[KC_INDEX_COUNT];
    int held;                   /* keys currently held */
    int max_held;               /* maximum simultaneously held keys (rollover) */
    int chatter_events;
    unsigned long chatter_ms;   /* make within this time after break = chatter */
    unsigned tm_id;             /* key of the last typematic measurement, 0 = none */
    unsigned long tm_delay;     /* ms from make to first repeat */
    unsigned long tm_rate10;    /* repeats per second * 10 */
} KtState;

void kt_init(KtState *s, unsigned long chatter_ms);
void kt_reset(KtState *s);

/* gap_ms receives the make-after-break gap for chatter events (may be 0) */
int kt_event(KtState *s, unsigned id, int down, unsigned long ms, unsigned long *gap_ms);

/* forget held keys without counting (e.g. focus lost) */
void kt_release_all(KtState *s);

/* state flags of a key, 0 for untrackable ids */
unsigned kt_state(const KtState *s, unsigned id);

#endif

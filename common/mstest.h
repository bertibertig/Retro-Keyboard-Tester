/*
 * mstest.h - platform independent mouse test logic (C89).
 *
 * Buttons: 0 left, 1 right, 2 middle, 3 X1 (back), 4 X2 (forward).
 * Wheel directions: 0 up, 1 down, 2 left, 3 right.
 * Uses the KT_* state and event flags from kbtest.h.
 */
#ifndef RKT_MSTEST_H
#define RKT_MSTEST_H

#include "kbtest.h"

#define MS_BUTTONS 5
#define MS_WHEEL_UP    0
#define MS_WHEEL_DOWN  1
#define MS_WHEEL_LEFT  2
#define MS_WHEEL_RIGHT 3

/* extra event flags (besides KT_EV_*) */
#define MS_EV_WHEEL    0x20
#define MS_EV_REVERSAL 0x40   /* wheel jumped against the scroll direction */
#define MS_EV_JUMP     0x100  /* sensor: implausible jump in one report */
#define MS_EV_DROPOUT  0x200  /* sensor: reports stopped in the middle of a movement */
#define MS_EV_DPI      0x400  /* DPI measurement finished */

#define MS_ID_MOVE     0xF120u

#define MS_DPI_CM      10     /* distance of the DPI measurement */

/* key ids for the event log (outside the keyboard range) */
#define MS_ID_BUTTON(b) (0xF100u | (unsigned)(b))
#define MS_ID_WHEEL(d)  (0xF110u | (unsigned)(d))
#define MS_IS_ID(id)    (((id) & 0xFF00u) == 0xF100u)

#define MS_DEFAULT_CHATTER_MS  40UL
#define MS_DEFAULT_REVERSAL_MS 100UL
#define MS_RATE_WINDOW_MS      250UL

typedef struct {
    unsigned char state[MS_BUTTONS];        /* KT_HELD, KT_TESTED, KT_CHATTER, KT_HADUP */
    unsigned long presses[MS_BUTTONS];
    unsigned long chatters[MS_BUTTONS];
    unsigned long t_up[MS_BUTTONS], t_down[MS_BUTTONS];
    unsigned long wheel[4];                 /* notches per direction */
    long wheel_rest[2];                     /* partial notches (high resolution wheels) */
    unsigned long reversals;
    int last_wdir;                          /* -1 none */
    unsigned long t_wheel;
    long sum_x, sum_y;                      /* net movement in counts */
    unsigned long dist;                     /* travelled distance (|dx|+|dy|) */
    long pos_x, pos_y;                      /* position for the trail view */
    unsigned long chatter_ms, reversal_ms;
    unsigned long moves;                    /* number of movement reports */
    unsigned long win_t0, win_n;            /* polling rate window */
    unsigned rate_hz, rate_max;
    int chatter_events;
    /* sensor checks */
    unsigned long t_move;                   /* time of the last movement report */
    unsigned long last_mag;                 /* size of the last report */
    unsigned long avg_mag16;                /* running average * 16 */
    unsigned long jumps, dropouts;
    /* DPI measurement: 0 off, 1 armed (waiting for the left button), 2 measuring */
    int dpi_state;
    long dpi_x, dpi_y;
    unsigned long dpi_counts;               /* counts of the last measurement */
    unsigned dpi;                           /* result, 0 = none */
} MsState;

void ms_init(MsState *s);
void ms_reset(MsState *s);

/* returns KT_EV_* flags; gap_ms receives the release->press gap on chatter */
int ms_button(MsState *s, int b, int down, unsigned long ms, unsigned long *gap_ms);

/* delta in 1/120 notches (Windows WHEEL_DELTA units), vertical: positive = up,
   horizontal: positive = right. Returns 0 if no full notch yet, otherwise
   MS_EV_WHEEL (| MS_EV_REVERSAL); *dir and *notches are set. */
int ms_wheel(MsState *s, int horizontal, long delta, unsigned long ms, int *dir, int *notches);

/* returns 0, MS_EV_JUMP or MS_EV_DROPOUT */
int ms_move(MsState *s, long dx, long dy, unsigned long ms);

/* DPI measurement: hold the left button, move MS_DPI_CM centimetres, release.
   ms_button() returns MS_EV_DPI on release when s->dpi is set. */
void ms_dpi_arm(MsState *s, int on);

/* movement from the pointer position (fallback without raw motion data,
   e.g. under Wine): updates distance and trail but not the polling rate */
void ms_move_cursor(MsState *s, long dx, long dy);

/* forget held buttons (focus lost) */
void ms_release_all(MsState *s);

#endif

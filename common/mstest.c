/* mstest.c - mouse test logic (C89) */
#include <string.h>
#include "mstest.h"

static unsigned long isqrt(unsigned long v)
{
    unsigned long r = 0, bit = 1UL << 30;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; }
        else r >>= 1;
        bit >>= 2;
    }
    return r;
}

#define LABS(v) ((unsigned long)((v) < 0 ? -(v) : (v)))

void ms_init(MsState *s)
{
    memset(s, 0, sizeof(*s));
    s->chatter_ms = MS_DEFAULT_CHATTER_MS;
    s->reversal_ms = MS_DEFAULT_REVERSAL_MS;
    s->last_wdir = -1;
}

void ms_reset(MsState *s)
{
    unsigned long c = s->chatter_ms, r = s->reversal_ms;
    ms_init(s);
    s->chatter_ms = c;
    s->reversal_ms = r;
}

int ms_button(MsState *s, int b, int down, unsigned long ms, unsigned long *gap_ms)
{
    int ev;
    if (gap_ms) *gap_ms = 0;
    if (b < 0 || b >= MS_BUTTONS) return 0;
    if (down) {
        if (s->state[b] & KT_HELD) return KT_EV_REPEAT;
        ev = KT_EV_DOWN;
        if ((s->state[b] & KT_HADUP) && ms - s->t_up[b] < s->chatter_ms) {
            /* a single click that arrives as a double click: worn switch */
            ev |= KT_EV_CHATTER;
            s->chatters[b]++;
            s->chatter_events++;
            s->state[b] |= KT_CHATTER;
            if (gap_ms) *gap_ms = ms - s->t_up[b];
        }
        s->state[b] |= KT_HELD | KT_TESTED;
        s->presses[b]++;
        s->t_down[b] = ms;
        if (b == 0 && s->dpi_state == 1) { s->dpi_state = 2; s->dpi_x = s->dpi_y = 0; }
        return ev;
    }
    s->t_up[b] = ms;
    if (!(s->state[b] & KT_HELD)) {
        s->state[b] |= KT_HADUP;
        return KT_EV_UP | KT_EV_STRAY;
    }
    s->state[b] &= ~KT_HELD;
    s->state[b] |= KT_HADUP;
    if (b == 0 && s->dpi_state == 2) {
        unsigned long x = LABS(s->dpi_x), y = LABS(s->dpi_y);
        /* avoid overflow of x*x+y*y for huge values */
        unsigned long c = (x > 40000UL || y > 40000UL) ? x + y : isqrt(x * x + y * y);
        s->dpi_state = 0;
        if (c >= 50) {
            s->dpi_counts = c;
            /* counts per inch: 1 inch = 2.54 cm */
            s->dpi = (unsigned)((c * 254UL + MS_DPI_CM * 50UL) / (MS_DPI_CM * 100UL));
            return KT_EV_UP | MS_EV_DPI;
        }
    }
    return KT_EV_UP;
}

int ms_wheel(MsState *s, int horizontal, long delta, unsigned long ms, int *dir, int *notches)
{
    int axis = horizontal ? 1 : 0, d, ev = MS_EV_WHEEL;
    long n;
    s->wheel_rest[axis] += delta;
    n = s->wheel_rest[axis] / 120;
    if (n == 0) return 0;
    s->wheel_rest[axis] -= n * 120;
    if (horizontal) d = n > 0 ? MS_WHEEL_RIGHT : MS_WHEEL_LEFT;
    else d = n > 0 ? MS_WHEEL_UP : MS_WHEEL_DOWN;
    if (n < 0) n = -n;
    s->wheel[d] += (unsigned long)n;
    if (s->last_wdir >= 0 && s->last_wdir != d && (s->last_wdir >> 1) == (d >> 1) &&
        ms - s->t_wheel < s->reversal_ms) {
        ev |= MS_EV_REVERSAL;
        s->reversals++;
    }
    s->last_wdir = d;
    s->t_wheel = ms;
    *dir = d;
    *notches = (int)n;
    return ev;
}


int ms_move(MsState *s, long dx, long dy, unsigned long ms)
{
    unsigned long mag = LABS(dx) > LABS(dy) ? LABS(dx) : LABS(dy);
    int ev = 0;
    s->sum_x += dx;
    s->sum_y += dy;
    s->pos_x += dx;
    s->pos_y += dy;
    s->dist += LABS(dx) + LABS(dy);
    s->moves++;
    if (s->dpi_state == 2) { s->dpi_x += dx; s->dpi_y += dy; }

    /* sensor checks, only during a steady movement */
    if (s->moves > 1) {
        unsigned long gap = ms - s->t_move;
        if (gap > 80 && gap < 600 && s->last_mag >= 10 && mag >= 10) {
            ev = MS_EV_DROPOUT;
            s->dropouts++;
        } else if (gap < 60 && s->avg_mag16 >= 16 * 2 && mag > 120 && mag * 16 > s->avg_mag16 * 10) {
            ev = MS_EV_JUMP;
            s->jumps++;
        }
        if (gap > 300) s->avg_mag16 = mag * 16;
        else s->avg_mag16 = (s->avg_mag16 * 7 + mag * 16) / 8;
    } else {
        s->avg_mag16 = mag * 16;
    }
    s->t_move = ms;
    s->last_mag = mag;

    /* polling rate: reports per fixed window, only while moving continuously */
    if (s->win_n == 0 || ms - s->win_t0 > 4 * MS_RATE_WINDOW_MS) {
        s->win_t0 = ms;
        s->win_n = 1;
        return ev;
    }
    s->win_n++;
    if (ms - s->win_t0 >= MS_RATE_WINDOW_MS) {
        s->rate_hz = (unsigned)((s->win_n - 1) * 1000UL / (ms - s->win_t0));
        if (s->win_n > 8 && s->rate_hz > s->rate_max) s->rate_max = s->rate_hz;
        s->win_t0 = ms;
        s->win_n = 1;
    }
    return ev;
}

void ms_dpi_arm(MsState *s, int on)
{
    s->dpi_state = on ? 1 : 0;
    s->dpi_x = s->dpi_y = 0;
}

void ms_move_cursor(MsState *s, long dx, long dy)
{
    s->sum_x += dx;
    s->sum_y += dy;
    s->pos_x += dx;
    s->pos_y += dy;
    s->dist += (unsigned long)(dx < 0 ? -dx : dx) + (unsigned long)(dy < 0 ? -dy : dy);
}

void ms_release_all(MsState *s)
{
    int i;
    for (i = 0; i < MS_BUTTONS; i++) s->state[i] &= ~KT_HELD;
}

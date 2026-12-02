/* mstest.c - mouse test logic (C89) */
#include <string.h>
#include "mstest.h"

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
        return ev;
    }
    s->t_up[b] = ms;
    if (!(s->state[b] & KT_HELD)) {
        s->state[b] |= KT_HADUP;
        return KT_EV_UP | KT_EV_STRAY;
    }
    s->state[b] &= ~KT_HELD;
    s->state[b] |= KT_HADUP;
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

void ms_move(MsState *s, long dx, long dy, unsigned long ms)
{
    s->sum_x += dx;
    s->sum_y += dy;
    s->pos_x += dx;
    s->pos_y += dy;
    s->dist += (unsigned long)(dx < 0 ? -dx : dx) + (unsigned long)(dy < 0 ? -dy : dy);
    s->moves++;
    /* polling rate: reports per fixed window, only while moving continuously */
    if (s->win_n == 0 || ms - s->win_t0 > 4 * MS_RATE_WINDOW_MS) {
        s->win_t0 = ms;
        s->win_n = 1;
        return;
    }
    s->win_n++;
    if (ms - s->win_t0 >= MS_RATE_WINDOW_MS) {
        s->rate_hz = (unsigned)((s->win_n - 1) * 1000UL / (ms - s->win_t0));
        if (s->win_n > 8 && s->rate_hz > s->rate_max) s->rate_max = s->rate_hz;
        s->win_t0 = ms;
        s->win_n = 1;
    }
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

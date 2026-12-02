/* kbtest.c - key test logic (C89) */
#include <string.h>
#include "kbtest.h"

void kt_init(KtState *s, unsigned long chatter_ms)
{
    memset(s, 0, sizeof(*s));
    s->chatter_ms = chatter_ms;
}

void kt_reset(KtState *s)
{
    /* keep the configured per key thresholds */
    unsigned short thr[KC_INDEX_COUNT];
    int i;
    for (i = 0; i < KC_INDEX_COUNT; i++) thr[i] = s->key[i].chatter_ms;
    kt_init(s, s->chatter_ms);
    for (i = 0; i < KC_INDEX_COUNT; i++) s->key[i].chatter_ms = thr[i];
}

int kt_event(KtState *s, unsigned id, int down, unsigned long ms, unsigned long *gap_ms)
{
    int i = kc_index(id);
    KtKey *k;
    int ev;

    if (gap_ms) *gap_ms = 0;
    if (i < 0) return down ? KT_EV_DOWN : KT_EV_UP;
    k = &s->key[i];

    if (down) {
        if (k->state & KT_HELD) {
            /* auto repeat */
            k->repeats++;
            s->tm_id = id;
            if (k->repeats == 1) {
                k->t_first_rep = ms;
                s->tm_delay = ms - k->t_down;
                s->tm_rate10 = 0;
            } else if (ms != k->t_first_rep) {
                s->tm_rate10 = (unsigned long)(k->repeats - 1) * 10000UL / (ms - k->t_first_rep);
            }
            return KT_EV_REPEAT;
        }
        ev = KT_EV_DOWN;
        if ((k->state & KT_HADUP) && ms - k->t_up < (k->chatter_ms ? k->chatter_ms : s->chatter_ms)) {
            ev |= KT_EV_CHATTER;
            k->chatters++;
            k->state |= KT_CHATTER;
            s->chatter_events++;
            if (gap_ms) *gap_ms = ms - k->t_up;
        }
        k->state |= KT_HELD | KT_TESTED;
        k->downs++;
        k->repeats = 0;
        k->t_down = ms;
        s->held++;
        if (s->held > s->max_held) s->max_held = s->held;
        return ev;
    }

    k->t_up = ms;
    if (!(k->state & KT_HELD)) {
        k->state |= KT_TESTED | KT_HADUP;
        return KT_EV_UP | KT_EV_STRAY;
    }
    k->state &= ~KT_HELD;
    k->state |= KT_HADUP;
    k->hold_last = ms - k->t_down;
    if (k->hold_min == 0 || k->hold_last < k->hold_min) k->hold_min = k->hold_last ? k->hold_last : 1;
    if (k->hold_last > k->hold_max) k->hold_max = k->hold_last;
    if (s->held > 0) s->held--;
    return KT_EV_UP;
}

void kt_set_defect(KtState *s, unsigned id, int defect)
{
    int i = kc_index(id);
    if (i < 0) return;
    if (defect) s->key[i].state |= KT_DEFECT;
    else s->key[i].state &= ~KT_DEFECT;
}

void kt_set_key_chatter(KtState *s, unsigned id, unsigned ms)
{
    int i = kc_index(id);
    if (i >= 0) s->key[i].chatter_ms = (unsigned short)ms;
}

unsigned long kt_key_chatter(const KtState *s, unsigned id)
{
    int i = kc_index(id);
    if (i < 0 || !s->key[i].chatter_ms) return s->chatter_ms;
    return s->key[i].chatter_ms;
}

unsigned kt_hung(const KtState *s, unsigned long now, unsigned long limit_ms, unsigned long *held_ms)
{
    int i;
    unsigned best = 0;
    unsigned long longest = 0;
    for (i = 0; i < KC_INDEX_COUNT; i++) {
        const KtKey *k = &s->key[i];
        if ((k->state & KT_HELD) && now - k->t_down > limit_ms && now - k->t_down > longest) {
            longest = now - k->t_down;
            best = kc_from_index(i);
        }
    }
    if (held_ms) *held_ms = longest;
    return best;
}

const KtKey *kt_key(const KtState *s, unsigned id)
{
    int i = kc_index(id);
    return i < 0 ? 0 : &s->key[i];
}

void kt_release_all(KtState *s)
{
    int i;
    for (i = 0; i < KC_INDEX_COUNT; i++)
        s->key[i].state &= ~KT_HELD;
    s->held = 0;
}

unsigned kt_state(const KtState *s, unsigned id)
{
    int i = kc_index(id);
    return i < 0 ? 0u : s->key[i].state;
}

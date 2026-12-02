/* scanrate.c - scan / polling rate estimate (C89) */
#include <string.h>
#include "scanrate.h"

void sr_reset(SrState *s)
{
    memset(s, 0, sizeof(*s));
}

void sr_add(SrState *s, unsigned long dev, unsigned long us, int reliable)
{
    if (s->have && dev == s->last_dev && reliable) {
        unsigned long d = us - s->last_us;
        if (d >= SR_SAME_US && d < SR_MAX_US) {
            int i;
            s->n++;
            if (s->ngap == SR_KEEP) {
                if (d >= s->gap[SR_KEEP - 1]) goto done;    /* not among the shortest */
                i = SR_KEEP - 1;
            } else {
                i = s->ngap++;
            }
            while (i > 0 && s->gap[i - 1] > d) { s->gap[i] = s->gap[i - 1]; i--; }
            s->gap[i] = d;
        }
    }
done:
    s->have = 1;
    s->last_dev = dev;
    s->last_us = us;
}

unsigned long sr_interval(const SrState *s)
{
    /* the second shortest gap: one outlier does not count */
    if (s->ngap < 3) return 0;
    return s->gap[1];
}

unsigned sr_rate(const SrState *s)
{
    static const unsigned rates[] = { 8000, 4000, 2000, 1000, 500, 250, 125 };
    unsigned long iv = sr_interval(s);
    unsigned best = 0;
    unsigned long bestq = 0;
    int i;
    if (!iv) return 0;
    for (i = 0; i < 7; i++) {
        unsigned long p = 1000000UL / rates[i];
        /* ratio distance, scaled by 1000 */
        unsigned long q = p > iv ? p * 1000UL / iv : iv * 1000UL / p;
        if (!best || q < bestq) { best = rates[i]; bestq = q; }
    }
    return best;
}

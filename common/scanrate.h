/*
 * scanrate.h - estimate the keyboard scan / USB polling rate (C89).
 *
 * Feed the arrival time (microseconds) of every make/break report.
 * Reports of one USB device arrive in multiples of its polling interval,
 * so the shortest gaps between separate reports reveal the rate.
 * Several key changes inside one report arrive (almost) at once and are
 * ignored.  Auto repeat events must not be fed (they come from the OS).
 */
#ifndef RKT_SCANRATE_H
#define RKT_SCANRATE_H

#define SR_KEEP      8          /* shortest gaps kept */
#define SR_SAME_US   80UL       /* closer than this: same report */
#define SR_MAX_US    20000UL    /* longer gaps say nothing */

typedef struct {
    unsigned long last_us;
    unsigned long last_dev;
    int have;
    unsigned long n;            /* usable gaps */
    unsigned long gap[SR_KEEP]; /* shortest gaps, ascending */
    int ngap;
} SrState;

void sr_reset(SrState *s);

/* reliable = 0 if the gap to the previous report is not trustworthy
   (e.g. the event waited in a queue) */
void sr_add(SrState *s, unsigned long dev, unsigned long us, int reliable);

/* estimated interval in microseconds (0 = not enough data) and the
   matching standard rate in Hz (125, 250, 500, 1000, 2000, 4000, 8000) */
unsigned long sr_interval(const SrState *s);
unsigned sr_rate(const SrState *s);

#endif

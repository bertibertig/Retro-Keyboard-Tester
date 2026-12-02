/* sound.c - short click and alarm sounds, generated in memory */
#include "app.h"
#include <mmsystem.h>
#include <string.h>

#define RATE 22050

static BYTE *s_wav[2];

static BYTE *make_wav(int kind)
{
    int n = kind ? RATE / 8 : RATE / 60, i;     /* alarm 125 ms, click ~17 ms */
    BYTE *b = (BYTE *)HeapAlloc(GetProcessHeap(), 0, 44 + n);
    DWORD v;
    unsigned seed = 12345;
    if (!b) return NULL;
    memcpy(b, "RIFF", 4); v = 36 + n; memcpy(b + 4, &v, 4);
    memcpy(b + 8, "WAVEfmt ", 8); v = 16; memcpy(b + 16, &v, 4);
    b[20] = 1; b[21] = 0; b[22] = 1; b[23] = 0;               /* PCM, mono */
    v = RATE; memcpy(b + 24, &v, 4); memcpy(b + 28, &v, 4);   /* 8 bit: byte rate = rate */
    b[32] = 1; b[33] = 0; b[34] = 8; b[35] = 0;
    memcpy(b + 36, "data", 4); v = n; memcpy(b + 40, &v, 4);
    for (i = 0; i < n; i++) {
        int env = 127 - i * 127 / n, s;
        if (kind) {
            /* square wave beep, 1.5 kHz */
            s = ((i * 1500 * 2 / RATE) & 1) ? env / 2 : -env / 2;
        } else {
            /* decaying noise burst = mechanical click */
            seed = seed * 1103515245u + 12345u;
            s = (int)((seed >> 16) & 0xFF) - 128;
            s = s * env * env / (127 * 127);
        }
        b[44 + i] = (BYTE)(128 + s);
    }
    return b;
}

void sound_play(int kind)
{
    if (kind < 0 || kind > 1) return;
    if (!s_wav[kind]) s_wav[kind] = make_wav(kind);
    if (s_wav[kind]) PlaySoundW((LPCWSTR)s_wav[kind], NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

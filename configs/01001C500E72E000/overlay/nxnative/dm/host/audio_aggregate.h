// Aggregate-only diagnostic build: never retains or writes PCM. Single producer per state.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
// A fixed 480,000-frame window bounds squares to 480000 * 32768^2 < 2^49.
// Flush inside the loop, even for a synthetic oversized callback. No heap allocation.
typedef struct { uint64_t n, sq[2], nz[2], windows; uint32_t peak[2]; } dm_audio_aggregate;
static inline void dm_audio_aggregate_add(dm_audio_aggregate *a, const void *pcm, size_t frames, const char *stage) {
    const unsigned char *p = pcm;
    if (!p) return;
    for (size_t i = 0; i < frames; i++) {
        for (unsigned c = 0; c < 2; c++) {
            int16_t v; memcpy(&v, p, 2); p += 2;
            int32_t x = v; uint32_t mag = x < 0 ? (uint32_t)-x : (uint32_t)x;
            a->sq[c] += (uint64_t)mag * mag; a->nz[c] += mag != 0;
            if (mag > a->peak[c]) a->peak[c] = mag;
        }
        if (++a->n == 480000) {
            a->windows++;
            LOG("audio aggregate %s window %llu frames %llu L peak %u rms %.6f nonzero %llu R peak %u rms %.6f nonzero %llu (PCM16 full scale 32768)",
                stage, (unsigned long long)a->windows, (unsigned long long)a->n,
                a->peak[0], sqrt((double)a->sq[0] / a->n) / 32768.0, (unsigned long long)a->nz[0],
                a->peak[1], sqrt((double)a->sq[1] / a->n) / 32768.0, (unsigned long long)a->nz[1]);
            a->n = 0; memset(a->sq, 0, sizeof a->sq); memset(a->nz, 0, sizeof a->nz); memset(a->peak, 0, sizeof a->peak);
        }
    }
}

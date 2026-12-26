#pragma once
#include "motion.h"

typedef struct {
    Key prev, next;
    bool hidden, blocked;
    int index;
    unsigned taps;
    int64_t last_ms, together_ms;
} Gallery;

// A = GPIO00, B = BOOT. Keep the latest eight non-overlapping taps.
#define GALLERY_CODE "AAAABBBB"

static inline bool gallery_input(Gallery *g, bool a, bool b, int64_t now,
                                 int primary, int total)
{
    bool left = pressed(&g->prev, a, now);
    bool right = pressed(&g->next, b, now);
    if (g->prev.stable && g->next.stable) {
        if (!g->blocked) g->together_ms = now;
        g->blocked = true;
        g->taps = 0;
        if (g->hidden && now - g->together_ms >= 800) {
            g->hidden = false;
            g->index = 0;
            return true;
        }
        return false;
    }
    if (g->blocked) {
        g->together_ms = now;
        if (!g->prev.stable && !g->next.stable) g->blocked = false;
        return false;
    }
    if (left == right) return false;
    if (!g->hidden) {
        if (now - g->last_ms > 1500) g->taps = 0;
        g->last_ms = now;
        // Sentinel bit distinguishes a full sequence from leading zeroes.
        if (!g->taps) g->taps = 1;
        g->taps = (g->taps << 1) | (unsigned)right;
        unsigned length = sizeof(GALLERY_CODE)-1;
        unsigned mask = (1u << length) - 1;
        unsigned code = 0;
        for (unsigned i=0; i<length; ++i)
            code = (code << 1) | (GALLERY_CODE[i] == 'B');
        if (g->taps > mask) {
            g->taps = (1u << length) | (g->taps & mask);
            if ((g->taps & mask) == code) {
                g->taps = 0;
                g->hidden = true;
                g->index = primary;
                return true;
            }
        }
    }
    int first = g->hidden ? primary : 0;
    int n = g->hidden ? total-primary : primary;
    g->index = first + (g->index-first+n+(right?1:-1))%n;
    return true;
}

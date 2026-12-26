#pragma once
#include <stdint.h>
#include <stdbool.h>

// One second at each edge, then travel at about 20 pixels per second.
// Ease in and out over the first and last 500 ms of each pass.
static inline int position(int span, int64_t ms)
{
    if (!span) return 0;
    int64_t travel = span * 50LL + 500;
    int64_t leg = travel + 1000;
    int64_t t = ms % leg - 1000;
    int64_t left = travel - t;
    int x;
    if (t <= 0) x = 0;
    else if (travel < 1000) x = (int)((t*span + travel/2)/travel);
    else if (t < 500) x = (int)((t*t + 25000)/50000);
    else if (left < 500) x = span - (int)((left*left + 25000)/50000);
    else x = (int)((t - 250 + 25)/50);
    return (ms/leg)%2 ? span-x : x;
}

typedef struct { bool last, stable; int64_t changed; } Key;
static inline bool pressed(Key *key, bool down, int64_t now)
{
    if (key->last != down) {
        key->last = down;
        key->changed = now;
    }
    if (key->stable == down || now - key->changed < 30) return false;
    key->stable = down;
    return down;
}

// deburn3 web build (wb4): qsort and rand as the native build's C library (VS 2022's UCRT) behaves, written from the
// documented behaviour and checked against it (tools/x86approx.py --qsort: identical permutations over random arrays
// full of equal keys; rand / srand: the same sequence).
//
// Why: qsort is not stable and the order it leaves equal keys in is the library's own. The game sorts with equal keys
// (EntityBankUpdate's sweep of the physics bounds by x, the AI's sort entries, the effects' particle lists, the
// vehicles by distance): musl's smoothsort left another order than MSVC's quicksort, so collision pairs were visited
// in another order and the effects lists differed. rand(): musl's generator is another sequence than MSVC's LCG (the
// breaker / crash audio picks, audio/trafficaudio).
//
// Plain C so tools/x86approx/qsortcheck.c can compile it natively next to the real CRT.
#ifndef B3_MSVCSORT_H
#define B3_MSVCSORT_H

#include <stddef.h>

typedef int (*b3_qsort_cmp)(const void *, const void *);

static void b3_qsort_swap(char *a, char *b, size_t width)
{
    if (a != b)
        while (width--) {
            char t = *a;
            *a++ = *b;
            *b++ = t;
        }
}

// partitions of up to 8 elements: selection of the maximum, moved to the end
static void b3_qsort_short(char *lo, char *hi, size_t width, b3_qsort_cmp cmp)
{
    while (hi > lo) {
        char *max = lo;
        for (char *p = lo + width; p <= hi; p += width)
            if (cmp(p, max) > 0)
                max = p;
        b3_qsort_swap(max, hi, width);
        hi -= width;
    }
}

// median of three (first, middle, last) quicksort with an explicit stack, the smaller partition first
static void b3_msvc_qsort(void *base, size_t num, size_t width, b3_qsort_cmp cmp)
{
    char *lostk[8 * sizeof(void *) - 2], *histk[8 * sizeof(void *) - 2];
    int stkptr = 0;
    if (num < 2 || !base || !width)
        return;
    char *lo = (char *)base, *hi = (char *)base + width * (num - 1);
recurse:;
    size_t size = (size_t)(hi - lo) / width + 1;
    if (size <= 8) {
        b3_qsort_short(lo, hi, width, cmp);
    } else {
        char *mid = lo + (size / 2) * width;
        if (cmp(lo, mid) > 0)
            b3_qsort_swap(lo, mid, width);
        if (cmp(lo, hi) > 0)
            b3_qsort_swap(lo, hi, width);
        if (cmp(mid, hi) > 0)
            b3_qsort_swap(mid, hi, width);
        char *loguy = lo, *higuy = hi;
        for (;;) {
            if (mid > loguy) {
                do
                    loguy += width;
                while (loguy < mid && cmp(loguy, mid) <= 0);
            }
            if (mid <= loguy) {
                do
                    loguy += width;
                while (loguy <= hi && cmp(loguy, mid) <= 0);
            }
            do
                higuy -= width;
            while (higuy > mid && cmp(higuy, mid) > 0);
            if (higuy < loguy)
                break;
            b3_qsort_swap(loguy, higuy, width);
            if (mid == higuy)
                mid = loguy;
        }
        higuy += width;
        if (mid < higuy) {
            do
                higuy -= width;
            while (higuy > mid && cmp(higuy, mid) == 0);
        }
        if (mid >= higuy) {
            do
                higuy -= width;
            while (higuy > lo && cmp(higuy, mid) == 0);
        }
        if (higuy - lo >= hi - loguy) {
            if (lo < higuy) {
                lostk[stkptr] = lo;
                histk[stkptr] = higuy;
                ++stkptr;
            }
            if (loguy < hi) {
                lo = loguy;
                goto recurse;
            }
        } else {
            if (loguy < hi) {
                lostk[stkptr] = loguy;
                histk[stkptr] = hi;
                ++stkptr;
            }
            if (lo < higuy) {
                hi = higuy;
                goto recurse;
            }
        }
    }
    --stkptr;
    if (stkptr >= 0) {
        lo = lostk[stkptr];
        hi = histk[stkptr];
        goto recurse;
    }
}

// rand: the per-thread LCG (seed 1 until srand)
static unsigned b3_msvc_rand_step(unsigned *seed)
{
    *seed = *seed * 214013u + 2531011u;
    return (*seed >> 16) & 0x7FFF;
}

#endif

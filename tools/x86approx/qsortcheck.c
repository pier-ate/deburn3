// tools/x86approx/qsortcheck.c (wb4): port/web/platform/msvcsort.h against the native CRT: qsort leaves the same
// permutation (random arrays of 0..300 elements, element sizes 4 / 8 / 12, few distinct keys so most compare equal),
// rand / srand give the same sequence. Exit 0 if all agree.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../port/web/platform/msvcsort.h"

typedef struct { int key, id, pad; } E;
static int CmpKey(const void *a, const void *b) { return ((const E *)a)->key - ((const E *)b)->key; }
static int CmpKeyDesc(const void *a, const void *b) { return ((const E *)b)->key - ((const E *)a)->key; }
static int CmpInt(const void *a, const void *b) { return (*(const int *)a & 7) - (*(const int *)b & 7); }

static unsigned s_rng = 12345;
static unsigned Next(void) { s_rng = s_rng * 1103515245u + 12345u; return s_rng >> 8; }

int main(void)
{
    int bad = 0;
    static E a[400], b[400];
    for (int trial = 0; trial < 200000; trial++) {
        int n = (int)(Next() % 300), distinct = 1 + (int)(Next() % 12), mode = trial % 3;
        for (int i = 0; i < n; i++) {
            a[i].key = (int)(Next() % (unsigned)distinct);
            a[i].id = i;
            a[i].pad = (int)Next();
        }
        memcpy(b, a, sizeof(E) * (size_t)n);
        if (mode == 0) {
            qsort(a, (size_t)n, sizeof(E), CmpKey);
            b3_msvc_qsort(b, (size_t)n, sizeof(E), CmpKey);
        } else if (mode == 1) {
            qsort(a, (size_t)n, 8, CmpKeyDesc);          // 8-byte elements (the physics sweep's size)
            b3_msvc_qsort(b, (size_t)n, 8, CmpKeyDesc);
        } else {
            qsort(a, (size_t)n * 3, 4, CmpInt);
            b3_msvc_qsort(b, (size_t)n * 3, 4, CmpInt);
        }
        if (memcmp(a, b, sizeof(E) * (size_t)n)) {
            if (bad < 5)
                printf("qsort differs: trial %d n %d distinct %d mode %d\n", trial, n, distinct, mode);
            bad++;
        }
    }
    printf("qsort: %d of 200000 arrays differ\n", bad);
    int rbad = 0;
    unsigned seed = 1;
    for (int i = 0; i < 1000; i++)
        rbad += rand() != (int)b3_msvc_rand_step(&seed);
    srand(777);
    seed = 777;
    for (int i = 0; i < 100000; i++)
        rbad += rand() != (int)b3_msvc_rand_step(&seed);
    printf("rand: %d of 101000 values differ\n", rbad);
    return bad || rbad;
}

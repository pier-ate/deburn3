// deburn3 web build (wb4): qsort, rand and srand with the native build's (VS 2022 UCRT) results in place of musl's
// (msvcsort.h has the reasons and the check). These definitions take the place of the libc archive's.
#include "msvcsort.h"

extern "C" {
void qsort(void *base, size_t num, size_t width, int (*cmp)(const void *, const void *))
{
    b3_msvc_qsort(base, num, width, cmp);
}

static thread_local unsigned t_seed = 1;   // per thread, 1 until srand (the UCRT's per-thread data)

int rand(void)
{
    return (int)b3_msvc_rand_step(&t_seed);
}

void srand(unsigned seed)
{
    t_seed = seed;
}
}

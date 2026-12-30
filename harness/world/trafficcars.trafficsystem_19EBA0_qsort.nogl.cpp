// qsort (CRT, 0x2434C0) compiled without /GL: an opaque cdecl callee that reads and writes the array it is given.
extern "C" void __cdecl qsort(void *base, unsigned num, unsigned width, int (__cdecl *cmp)(const void *, const void *))
{
    static void *volatile g_keep;
    g_keep = base;
    g_keep = (void *)cmp;
    for (unsigned i = 0; i < num * width; i++)
        ((volatile char *)base)[i] = ((volatile char *)base)[i];
}

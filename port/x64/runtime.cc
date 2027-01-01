// 64-bit trial of the PC port: what converted code (port/x64/convert.py) calls. Itself not converted; B3_BASE as in ir32.py.
#include <stdint.h>
#include <windows.h>
#include <stdlib.h>

// The game's threads. Their procedures take a 4-byte pointer, which is the low half of the register the system passes. The exe is not
// large-address-aware, so their stacks lie in the low 2 GB like everything else.
extern "C" void *CreateThread32(void *security, unsigned long long stack, void *proc, void *param, unsigned long flags, void *id)
{
    return CreateThread((LPSECURITY_ATTRIBUTES)security, stack, (LPTHREAD_START_ROUTINE)proc, param, flags, (LPDWORD)id);
}

extern "C" int DuplicateHandle32(void *fromProcess, void *handle, void *toProcess, void *to, unsigned long access, int inherit, unsigned long options)
{
    HANDLE h = 0;
    int ok = DuplicateHandle(fromProcess, handle, toProcess, to ? &h : 0, access, inherit, options);
    if (ok && to)
        *(unsigned *)to = (unsigned)(size_t)h;
    return ok;
}

typedef int (*Compare32)(uint32_t a, uint32_t b);       // a comparison function of the game: its parameters are 4 bytes wide

static int __cdecl Call32(void *compare, const void *a, const void *b)
{
    return ((Compare32)compare)((uint32_t)(uintptr_t)a, (uint32_t)(uintptr_t)b);
}

// The C library's own sort, so that equal elements end up in the same order as with its qsort.
extern "C" void qsort_32(void *base, unsigned long long count, unsigned long long size, Compare32 compare)
{
    qsort_s(base, (size_t)count, (size_t)size, Call32, (void *)compare);
}

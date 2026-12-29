/*
 * RenderWare Audio, core: memory functions, the application's or the C library's. The second are never used: when the application gives
 * none, as the game does, RwaOpen takes RenderWare Graphics' (ModuleOpened, rwacore.c).
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <stdlib.h>
#include "renderware/audio/rwabase.h"

/* not static and not initialized: the linker put them in the common area at the end of .bss */
// GLOBAL: 0x007593D4
void *(*_rwaMallocFn)(size_t size, RwUInt32 hint);
// GLOBAL: 0x007593D8
void (*_rwaFreeFn)(void *mem);
// GLOBAL: 0x007593DC
void *(*_rwaReallocFn)(void *mem, size_t newSize, RwUInt32 hint);
// GLOBAL: 0x007593E0
void *(*_rwaCallocFn)(size_t numObj, size_t sizeObj, RwUInt32 hint);

// FUNCTION: 0x001FED80
void *RwaMalloc(size_t size, RwUInt32 hint)
{
    return _rwaMallocFn(size, hint);
}

// FUNCTION: 0x001FED90
void *RwaMallocAligned(size_t size, RwUInt32 hint)
{
    RwUInt32  mem = (RwUInt32)_rwaMallocFn(size + 8, hint);
    RwUInt32 *aligned;

    if (mem > 0) {
        aligned = (RwUInt32 *)((mem + 8) / 8 * 8);
        aligned[-1] = mem;
        return aligned;
    }
    return NULL;
}

// FUNCTION: 0x001FEDC0
void RwaFree(void *mem)
{
    _rwaFreeFn(mem);
}

// FUNCTION: 0x001FEDD0
void *RwaCalloc(size_t numObj, size_t sizeObj, RwUInt32 hint)
{
    return _rwaCallocFn(numObj, sizeObj, hint);
}

// FUNCTION: 0x001FEDE0
static void *MallocNoHint(size_t size, RwUInt32 hint)
{
    return malloc(size);
}

// FUNCTION: 0x001FEDF0
static void *RwaCallocNoHint(size_t numObj, size_t sizeObj, RwUInt32 hint)
{
    size_t size = numObj * sizeObj;
    void  *mem = malloc(size);

    if (mem) {
        memset(mem, 0, size);
    }
    return mem;
}

/* the linker kept RenderWare Graphics' equal function for this one */
// EXTERN: 0x001E0DC0
static void *ReallocNoHint(void *mem, size_t newSize, RwUInt32 hint)
{
    return realloc(mem, newSize);
}

// FUNCTION: 0x001FEE30
RwBool _rwaMemoryOpen(const RwMemoryFunctions *memFuncs)
{
    if (memFuncs) {
        _rwaMallocFn = memFuncs->rwmalloc;
        _rwaFreeFn = memFuncs->rwfree;
        _rwaReallocFn = memFuncs->rwrealloc;
        _rwaCallocFn = memFuncs->rwcalloc;
    } else {
        _rwaMallocFn = MallocNoHint;
        _rwaFreeFn = free;
        _rwaReallocFn = ReallocNoHint;
        _rwaCallocFn = RwaCallocNoHint;
    }
    return TRUE;
}

// FUNCTION: 0x001FEE90
void RwaFreeAligned(void *mem)
{
    _rwaFreeFn(((void **)mem)[-1]);
}

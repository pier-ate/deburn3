/*
 * PC port: RenderWare's memory functions (partial override: the original with one function replaced).
 */
#include <malloc.h>

#define _rwMemoryOpen _rwMemoryOpen_original
#include PORT_ORIGINAL_TU
#undef _rwMemoryOpen

/*
 * What the console's malloc does and the PC's does not:
 * - Addresses are multiples of 16. RenderWare's matrix product reads frames with instructions that need it, and with the free
 *   lists off, as the game has them, every frame comes from here.
 * - The memory is fresh, so it is 0. The game reads members of its audio voices that it never set (CStreamVoice +0x190, the
 *   number of layers); used blocks with their old contents crashed the title screen.
 */
#define ALIGNMENT 16

static void *PcMalloc(size_t size, RwUInt32 hint)
{
    return _aligned_recalloc(NULL, 1, size ? size : 1, ALIGNMENT);
}

static void PcFree(void *mem)
{
    _aligned_free(mem);
}

static void *PcRealloc(void *mem, size_t newSize, RwUInt32 hint)
{
    return _aligned_realloc(mem, newSize, ALIGNMENT);
}

static void *PcCalloc(size_t numObj, size_t sizeObj, RwUInt32 hint)
{
    return PcMalloc(numObj * sizeObj, hint);
}

/* Replaced for the four functions above; the original puts in the C library's. */
RwBool _rwMemoryOpen(const RwMemoryFunctions *memFuncs)
{
    static const RwMemoryFunctions pcFunctions = {PcMalloc, PcFree, PcRealloc, PcCalloc};

    return _rwMemoryOpen_original(memFuncs ? memFuncs : &pcFunctions);
}

// PC port: RenderWare src/baimage.c -- the image module: image free lists, the image search path buffer, and the
// gamma tables RwImageGammaCorrect uses.
#include "rwport.h"

#include <math.h>

// imageTKList (RW 0x003C0B30): rwport.h

struct RwImageGlobals {                   // 0x220
    RwFreeList *imageFreeList;            // +0x000
    RwChar *imagePath;                    // +0x004
    RwInt32 imagePathSize;                // +0x008
    RwUInt8 gammaTable[256];              // +0x00C
    RwUInt8 invGammaTable[256];           // +0x10C
    RwReal gammaVal;                      // +0x20C
    RwChar *scratchMem;                   // +0x210
    RwInt32 scratchMemSize;               // +0x214
    RwFreeList *imageFormatFreeList;      // +0x218 registered image file formats
    void *imageFormats;                   // +0x21C list of them (next at +0x30)
};
static_assert(sizeof(RwImageGlobals) == 0x220, "RwImageGlobals size");

extern RwModuleInfo imageModule;                // RW 0x0041ABB4
extern RwFreeList s_imageFreeListSpace;         // RW 0x0041ABBC
extern RwFreeList s_imageFormatFreeListSpace;   // RW 0x0041ABE0
// RwImageSetFreeListCreateParams' values (.data): entries per block (both lists), blocks to preallocate
extern RwInt32 s_imageFreeListBlockSize;        // RW 0x003C0B48
extern RwInt32 s_imageFreeListPrealloc;         // RW 0x003C0B4C
extern RwInt32 s_imageFormatFreeListPrealloc;   // RW 0x003C0B54

static RwImageGlobals *Globals() { return RwEngineGlobal<RwImageGlobals>(imageModule.globalsOffset); }

// RW 0x001DFA20 _rwImageSetGamma: table[i] = 255 * (i/255)^(1/gamma) + 0.5, the inverse with gamma
RwBool _rwImageSetGamma(RwReal gamma)
{
    RwImageGlobals *g = Globals();
    g->gammaVal = gamma;
    RwReal inv = 1.0f / gamma;
    g->gammaTable[0] = 0;
    g->invGammaTable[0] = 0;
    for (int i = 1; i < 256; i++) {
        RwReal v = (RwReal)i * (1.0f / 255.0f);
        g->gammaTable[i] = (RwUInt8)(int)(powf(v, inv) * 255.0f + 0.5f);
        g->invGammaTable[i] = (RwUInt8)(int)(powf(v, gamma) * 255.0f + 0.5f);
    }
    return 1;
}

// RW 0x001DFAD0 _rwImageOpen
void *_rwImageOpen(void *instance, RwInt32 offset, RwInt32)
{
    imageModule.globalsOffset = offset;
    RwImageGlobals *g = Globals();
    g->imageFreeList = RwFreeListCreateAndPreallocateSpace(imageTKList.sizeOfStruct, s_imageFreeListBlockSize, 4,
                                                           s_imageFreeListPrealloc,
                                                           &s_imageFreeListSpace, rwMEMHINTDUR_GLOBAL | 0x18);
    if (!g->imageFreeList)
        return 0;
    g->imageFormatFreeList = RwFreeListCreateAndPreallocateSpace(0x34, s_imageFreeListBlockSize, 4,
                                                                 s_imageFormatFreeListPrealloc,
                                                                 &s_imageFormatFreeListSpace,
                                                                 rwMEMHINTDUR_GLOBAL | 0x406);
    if (!g->imageFormatFreeList) {
        RwFreeListDestroy(g->imageFreeList);
        g->imageFreeList = 0;
        return 0;
    }
    g->imagePathSize = 256;
    g->imagePath = (RwChar *)RwMalloc(256, 0x1040406);
    if (!g->imagePath) {
        RwFreeListDestroy(g->imageFormatFreeList);
        g->imageFormatFreeList = 0;
        RwFreeListDestroy(g->imageFreeList);
        g->imageFreeList = 0;
        return 0;
    }
    imageModule.numInstances++;
    g->imagePath[0] = 0;
    _rwImageSetGamma(1.0f);
    g->imageFormats = 0;
    g->scratchMemSize = 256;
    g->scratchMem = (RwChar *)RwMalloc(256, 0x1040018);
    if (!g->scratchMem) {
        RwFree(g->imagePath);
        g->imagePath = 0;
        g->imagePathSize = 0;
        RwFreeListDestroy(g->imageFormatFreeList);
        g->imageFormatFreeList = 0;
        RwFreeListDestroy(g->imageFreeList);
        g->imageFreeList = 0;
        return 0;
    }
    return instance;
}

// RW 0x001DF030 _rwImageClose
void *_rwImageClose(void *instance, RwInt32, RwInt32)
{
    RwImageGlobals *g = Globals();
    if (g->scratchMem) {
        RwFree(g->scratchMem);
        g->scratchMem = 0;
        g->scratchMemSize = 0;
    }
    if (g->imagePath) {
        RwFree(g->imagePath);
        g->imagePath = 0;
        g->imagePathSize = 0;
    }
    while (g->imageFormats) {
        void *format = g->imageFormats;
        g->imageFormats = *(void **)((RwUInt8 *)format + 0x30);
        RwFreeListFree(g->imageFormatFreeList, format);
    }
    if (g->imageFormatFreeList) {
        RwFreeListDestroy(g->imageFormatFreeList);
        g->imageFormatFreeList = 0;
    }
    if (g->imageFreeList) {
        RwFreeListDestroy(g->imageFreeList);
        g->imageFreeList = 0;
    }
    imageModule.numInstances--;
    return instance;
}

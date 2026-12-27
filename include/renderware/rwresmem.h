/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: the heap inside the resource arena (src/plcore/resmem.c).
 */
#ifndef RENDERWARE_RWRESMEM_H
#define RENDERWARE_RWRESMEM_H

#include "rwplcore.h"

typedef struct RwResHeap RwResHeap;

RwBool _rwResHeapInit(RwResHeap *heap, RwUInt32 size);
RwBool _rwResHeapClose(RwResHeap *heap);
void   _rwResHeapFree(void *memory);
void  *_rwResHeapAlloc(RwResHeap *heap, RwUInt32 size);

#endif

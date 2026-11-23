// PC port: RenderWare src/pipe/p2/baim3d.c -- the Im3D module (engine plugin 0x40A).
//
// PORT REPLACEMENT, not a decompilation: the Xbox module (RW 0x001E2210) builds the Im3D transform and render
// pipelines (0x001E8B10 / 0x001E8C10) on PowerPipe, which the port does not provide (see bapipe.cpp). The game
// makes no Im3D calls; the module only keeps its globals cleared, as the original's open does first.
#include "../../rwport.h"

static RwModuleInfo im3DModule;   // RW 0x007591C8 (offset), 0x007591CC (instances)

void *_rwIm3DOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    im3DModule.numInstances++;
    memset((RwUInt8 *)instance + offset, 0, size);
    im3DModule.globalsOffset = offset;
    return instance;
}

void *_rwIm3DClose(void *instance, RwInt32, RwInt32)
{
    im3DModule.numInstances--;
    return instance;
}

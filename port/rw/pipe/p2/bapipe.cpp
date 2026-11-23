// PC port: RenderWare src/pipe/p2/bapipe.c -- the PowerPipe pipeline module (engine plugin 0x409).
//
// PORT REPLACEMENT, not a decompilation: the Xbox module (RW 0x001E1420 -> _rwPipeInitForCore 0x001E82F0) creates
// the pipeline heap and the generic / default pipelines. The game never renders through RenderWare pipelines
// (no RpWorld / RpAtomic / Im3D use in src/: docs/research/pc-port.md "Census"), so the port opens the module
// without them. Anything that asks for a pipeline must be ported first.
#include "../../rwport.h"

extern RwInt32 pipeModuleGlobalsOffset;   // RW 0x007591D8 (the Xbox module keeps no instance count beside it)
static RwInt32 s_pipeModuleInstances;     // port-only

void *_rwPipeOpen(void *instance, RwInt32 offset, RwInt32)
{
    pipeModuleGlobalsOffset = offset;
    s_pipeModuleInstances++;
    return instance;
}

void *_rwPipeClose(void *instance, RwInt32, RwInt32)
{
    s_pipeModuleInstances--;
    return instance;
}

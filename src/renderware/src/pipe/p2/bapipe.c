/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/bapipe.c: the pipeline module of the core.
 */
#include "renderware/rwcore.h"
#include "renderware/rxpipe.h"

// GLOBAL: 0x0036CAA0
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/pipe/p2/bapipe.c#1 $";

// GLOBAL: 0x007591D8
RwInt32 _rxPipelineGlobalsOffset;

// FUNCTION: 0x001E1420
void *_rwRenderPipelineOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    _rxPipelineGlobalsOffset = offset;
    return _rxPipelineOpen() ? instance : NULL;
}

// FUNCTION: 0x001E1440
void *_rwRenderPipelineClose(void *instance, RwInt32 offset, RwInt32 size)
{
    _rxPipelineClose();
    return instance;
}

/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/bapipew.c: the pipelines of world sectors, atomics and materials.
 */
#include "renderware/rpworld.h"

// GLOBAL: 0x0036D538
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/pipe/p2/bapipew.c#1 $";

/* materials have no pipeline of their own on Xbox; the linker folded both into functions with the same code */
// EXTERN: 0x001E8760
RwBool _rpCreatePlatformMaterialPipelines(void);
// EXTERN: 0x0020CD0
void _rpDestroyPlatformMaterialPipelines(void);

/* NULL: the platform's */
// FUNCTION: 0x001F06D0
RxPipeline *RpWorldSetDefaultSectorPipeline(RxPipeline *pipeline)
{
    if (pipeline == NULL) {
        pipeline = RXPIPELINEGLOBAL(platformWorldSectorPipeline);
    }
    RXPIPELINEGLOBAL(currentWorldSectorPipeline) = pipeline;
    return pipeline;
}

// FUNCTION: 0x001F06F0
RxPipeline *RpAtomicSetDefaultPipeline(RxPipeline *pipeline)
{
    if (pipeline == NULL) {
        pipeline = RXPIPELINEGLOBAL(platformAtomicPipeline);
    }
    RXPIPELINEGLOBAL(currentAtomicPipeline) = pipeline;
    return pipeline;
}

// FUNCTION: 0x001F0710
void _rpWorldPipelineClose(void)
{
    _rpDestroyPlatformWorldSectorPipelines();
    _rpDestroyPlatformAtomicPipelines();
    _rpDestroyPlatformMaterialPipelines();
}

// FUNCTION: 0x001F0720
RwBool _rpWorldPipelineOpen(void)
{
    if (_rpCreatePlatformMaterialPipelines() && _rpCreatePlatformAtomicPipelines() && _rpCreatePlatformWorldSectorPipelines()) {
        return TRUE;
    }
    _rpDestroyPlatformWorldSectorPipelines();
    _rpDestroyPlatformAtomicPipelines();
    _rpDestroyPlatformMaterialPipelines();
    return FALSE;
}

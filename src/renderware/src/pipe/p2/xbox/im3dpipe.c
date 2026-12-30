/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/xbox/im3dpipe.c: the platform's immediate mode pipelines.
 */
#include "renderware/rxpipe.h"

// GLOBAL: 0x0036D1F8
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/pipe/p2/xbox/im3dpipe.c#1 $";

// FUNCTION: 0x001E8B10
RwBool _rwIm3DCreatePlatformTransformPipeline(RxPipeline **globalPipe)
{
    RxPipeline *pipe = RxPipelineCreate();

    if (pipe != NULL) {
        RxLockedPipe *lpipe;

        pipe->pluginId = rwID_COREPLUGIN;
        lpipe = RxPipelineLock(pipe);
        if (lpipe != NULL) {
            lpipe = RxLockedPipeAddFragment(lpipe, NULL, RxNodeDefinitionGetXboxImmInstance(), NULL);
            pipe = RxLockedPipeUnlock(lpipe);
            if (pipe != NULL) {
                *globalPipe = pipe;
                RwIm3DSetTransformPipeline(pipe);
                return TRUE;
            }
        }
        _rxPipelineDestroy(pipe);
    }
    return FALSE;
}

// FUNCTION: 0x001E8B80
void _rwIm3DDestroyPlatformTransformPipeline(RxPipeline **globalPipe)
{
    RwIm3DSetTransformPipeline(NULL);
    if (*globalPipe != NULL) {
        _rxPipelineDestroy(*globalPipe);
        *globalPipe = NULL;
    }
}

// FUNCTION: 0x001E8BB0
void _rwIm3DDestroyPlatformRenderPipelines(RwIm3DRenderPipelines *globalPipes)
{
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPETRILIST);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPETRIFAN);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPETRISTRIP);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPELINELIST);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPEPOLYLINE);

    /* all five are the same pipeline */
    if (globalPipes->triList != NULL) {
        _rxPipelineDestroy(globalPipes->triList);
    }
    globalPipes->triList = NULL;
    globalPipes->triFan = NULL;
    globalPipes->triStrip = NULL;
    globalPipes->lineList = NULL;
    globalPipes->polyLine = NULL;
}

/* one pipeline for all types but the point list, which gets none */
// FUNCTION: 0x001E8C10
RwBool _rwIm3DCreatePlatformRenderPipelines(RwIm3DRenderPipelines *globalPipes)
{
    RxPipeline *pipe = RxPipelineCreate();

    if (pipe != NULL) {
        RxLockedPipe *lpipe;

        pipe->pluginId = rwID_COREPLUGIN;
        lpipe = RxPipelineLock(pipe);
        if (lpipe != NULL) {
            lpipe = RxLockedPipeAddFragment(lpipe, NULL, RxNodeDefinitionGetXboxSubmitNoLight(), NULL);
            pipe = RxLockedPipeUnlock(lpipe);
            if (pipe != NULL) {
                globalPipes->triList = pipe;
                globalPipes->triFan = pipe;
                globalPipes->triStrip = pipe;
                globalPipes->lineList = pipe;
                globalPipes->polyLine = pipe;
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPETRILIST);
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPETRIFAN);
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPETRISTRIP);
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPELINELIST);
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPEPOLYLINE);
                return TRUE;
            }
        }
        _rxPipelineDestroy(pipe);
    }
    return FALSE;
}

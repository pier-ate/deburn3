/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/batypehf.c: objects that sit on a frame.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036C99C
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/batypehf.c#1 $";

// FUNCTION: 0x001E0900
void _rwObjectHasFrameSetFrame(void *object, RwFrame *frame)
{
    RwObjectHasFrame *objectHasFrame = (RwObjectHasFrame *)object;

    if (rwObjectGetParent(objectHasFrame)) {
        rwLinkListRemoveLLLink(&objectHasFrame->lFrame);
    }
    rwObjectSetParent(objectHasFrame, frame);
    if (frame) {
        rwLinkListAddLLLink(&frame->objectList, &objectHasFrame->lFrame);
        RwFrameUpdateObjects(frame);
    }
}

// FUNCTION: 0x001E0950
void _rwObjectHasFrameReleaseFrame(void *object)
{
    RwObjectHasFrame *objectHasFrame = (RwObjectHasFrame *)object;

    if (rwObjectGetParent(objectHasFrame)) {
        rwLinkListRemoveLLLink(&objectHasFrame->lFrame);
    }
}

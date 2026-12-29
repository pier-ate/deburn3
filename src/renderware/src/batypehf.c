/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/batypehf.c: objects that sit on a frame.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036C99C
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/batypehf.c#1 $";

/* frame may be NULL. The new frame counts as moved, so that the object is brought up to date at the next sync */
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

/* for an object that is being destroyed: its pointer to the frame stays as it is */
// FUNCTION: 0x001E0950
void _rwObjectHasFrameReleaseFrame(void *object)
{
    RwObjectHasFrame *objectHasFrame = (RwObjectHasFrame *)object;

    if (rwObjectGetParent(objectHasFrame)) {
        rwLinkListRemoveLLLink(&objectHasFrame->lFrame);
    }
}

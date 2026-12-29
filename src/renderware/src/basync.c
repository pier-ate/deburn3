/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/basync.c: bringing dirty frame hierarchies up to date.
 *
 * Three walks exist: one that calculates the matrices (LTM) and tells the objects on the frames (0x001E1450), one that only tells the
 * objects (0x001E14D0) and one for the matrices alone (0x001E1630).
 *
 * Matrices are calculated only at and below frames that moved, but every object in a dirty hierarchy is told, moved or not:
 * rwFRAMEPRIVATESUBTREESYNCOBJ is set and cleared and never tested. A walk for the matrices alone leaves the hierarchy on the list, so
 * the objects are told at the next _rwFrameSyncDirty.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036CAE4
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/basync.c#1 $";

/* tell every object on the frame that the frame has moved */
#define rwFrameSyncObjects(frame)                                                                   \
    do {                                                                                            \
        if (!rwLinkListEmpty(&(frame)->objectList)) {                                               \
            RwLLLink *cur = rwLinkListGetFirstLLLink(&(frame)->objectList);                         \
            const RwLLLink *end = rwLinkListGetTerminator(&(frame)->objectList);                    \
                                                                                                    \
            while (cur != end) {                                                                    \
                RwObjectHasFrame *object = rwLLLinkGetData(cur, RwObjectHasFrame, lFrame);          \
                                                                                                    \
                object->sync(object);                                                               \
                cur = rwLLLinkGetNext(cur);                                                         \
            }                                                                                       \
        }                                                                                           \
    } while (0)

// FUNCTION: 0x001E1450
void FrameSyncHierarchyRecurse(RwFrame *frame, RwUInt32 inheritedFlags)
{
    while (frame) {
        RwUInt32 flags = inheritedFlags | rwObjectGetPrivateFlags(frame);

        if (flags & rwFRAMEPRIVATESUBTREESYNCLTM) {
            _rwMatrixMultiply(&frame->ltm, &frame->modelling, &rwFrameGetParent(frame)->ltm);
        }
        rwFrameSyncObjects(frame);
        frame->object.privateFlags &= ~(rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ);
        FrameSyncHierarchyRecurse(frame->child, flags);
        frame = frame->next;
    }
}

// FUNCTION: 0x001E14D0
void FrameSyncHierarchyRecurseNoLTM(RwFrame *frame)
{
    while (frame) {
        rwFrameSyncObjects(frame);
        frame->object.privateFlags &= ~rwFRAMEPRIVATESUBTREESYNCOBJ;
        FrameSyncHierarchyRecurseNoLTM(frame->child);
        frame = frame->next;
    }
}

// FUNCTION: 0x001E1530
void FrameSyncHierarchy(RwFrame *root)
{
    RwUInt32 flags = rwObjectGetPrivateFlags(root);

    if (flags & rwFRAMEPRIVATEHIERARCHYSYNCLTM) {
        if (flags & rwFRAMEPRIVATESUBTREESYNCLTM) {
            root->ltm = root->modelling;
        }
        rwFrameSyncObjects(root);
        FrameSyncHierarchyRecurse(root->child, flags & rwFRAMEPRIVATESUBTREESYNCLTM);
    } else {
        rwFrameSyncObjects(root);
        FrameSyncHierarchyRecurseNoLTM(root->child);
    }
    root->object.privateFlags =
        (RwUInt8)(flags & ~(rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ | rwFRAMEPRIVATESUBTREESYNCLTM |
                            rwFRAMEPRIVATESUBTREESYNCOBJ));
}

// FUNCTION: 0x001E15E0
RwBool _rwFrameSyncDirty(void)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&RWSRCGLOBAL(dirtyFrameList));
    const RwLLLink *end = rwLinkListGetTerminator(&RWSRCGLOBAL(dirtyFrameList));

    while (cur != end) {
        FrameSyncHierarchy(rwLLLinkGetData(cur, RwFrame, inDirtyListLink));
        cur = rwLLLinkGetNext(cur);
    }
    rwLinkListInitialize(&RWSRCGLOBAL(dirtyFrameList));
    return TRUE;
}

// FUNCTION: 0x001E1630
void FrameSyncHierarchyLTMRecurse(RwFrame *frame, RwUInt32 inheritedFlags)
{
    while (frame) {
        RwUInt32 flags = inheritedFlags | rwObjectGetPrivateFlags(frame);

        if (flags & rwFRAMEPRIVATESUBTREESYNCLTM) {
            _rwMatrixMultiply(&frame->ltm, &frame->modelling, &rwFrameGetParent(frame)->ltm);
            frame->object.privateFlags &= ~rwFRAMEPRIVATESUBTREESYNCLTM;
        }
        FrameSyncHierarchyLTMRecurse(frame->child, flags);
        frame = frame->next;
    }
}

// FUNCTION: 0x001E1690
void _rwFrameSyncHierarchyLTM(RwFrame *root)
{
    RwUInt32 flags = rwObjectGetPrivateFlags(root);

    if (flags & rwFRAMEPRIVATESUBTREESYNCLTM) {
        root->ltm = root->modelling;
    }
    FrameSyncHierarchyLTMRecurse(root->child, flags);
    root->object.privateFlags = (RwUInt8)(flags & ~(rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATESUBTREESYNCLTM));
}

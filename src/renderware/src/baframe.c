/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/baframe.c: the frame hierarchy.
 *
 * The root of a hierarchy holds the link in the engine's list of dirty hierarchies. RwFrameUpdateObjects marks a frame's own
 * subtree and queues the root the first time; _rwFrameSyncDirty (basync.c) works the list off.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036C748
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/baframe.c#1 $";

// GLOBAL: 0x003C0A24
RwPluginRegistry frameTKList = {sizeof(RwFrame), sizeof(RwFrame), 0, 0, NULL, NULL};
// GLOBAL: 0x003C0A3C
static RwInt32 frameFreeListBlockSize = 50;
// GLOBAL: 0x003C0A40
static RwInt32 frameFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041AAE0
static RwFreeList frameFreeListStorage;
// GLOBAL: 0x0041AB04
static RwModuleInfo frameModule;

#define FRAMEFREELIST (*RWPLUGINOFFSET(RwFreeList *, RwEngineInstance, frameModule.globalsOffset))

// FUNCTION: 0x001DCF80
void *_rwFrameOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    frameModule.globalsOffset = offset;
    FRAMEFREELIST = RwFreeListCreateAndPreallocateSpace(frameTKList.sizeOfStruct, frameFreeListBlockSize, 16,
                                                        frameFreeListPreallocBlocks, &frameFreeListStorage,
                                                        rwMEMHINTDUR_GLOBAL | rwID_FRAMEMODULE);
    if (!FRAMEFREELIST) {
        return NULL;
    }
    rwLinkListInitialize(&RWSRCGLOBAL(dirtyFrameList));
    frameModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001DCFE0
void *_rwFrameClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (FRAMEFREELIST) {
        RwFreeListDestroy(FRAMEFREELIST);
        FRAMEFREELIST = NULL;
    }
    frameModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001DD020
void rwSetHierarchyRoot(RwFrame *frame, RwFrame *root)
{
    frame->root = root;
    for (frame = frame->child; frame; frame = frame->next) {
        rwSetHierarchyRoot(frame, root);
    }
}

/* true when any frame of the hierarchy has moved, not only this one */
// FUNCTION: 0x001DD060
RwBool RwFrameDirty(const RwFrame *frame)
{
    return rwObjectTestPrivateFlags(frame->root, rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ);
}

// FUNCTION: 0x001DD080
void _rwFrameInit(RwFrame *frame)
{
    rwObjectInitialize(frame, rwFRAME, 0);
    rwLinkListInitialize(&frame->objectList);
    rwMatrixSetFlags(&frame->modelling, rwMATRIXTYPEORTHONORMAL);
    RwMatrixSetIdentity(&frame->modelling);
    rwMatrixSetFlags(&frame->ltm, rwMATRIXTYPEORTHONORMAL);
    RwMatrixSetIdentity(&frame->ltm);
    frame->child = NULL;
    frame->next = NULL;
    frame->root = frame;
    _rwPluginRegistryInitObject(&frameTKList, frame);
}

// FUNCTION: 0x001DD160
RwFrame *RwFrameCreate(void)
{
    RwFrame *frame = (RwFrame *)RwFreeListAlloc(FRAMEFREELIST, rwMEMHINTDUR_EVENT | rwID_FRAMEMODULE);

    if (!frame) {
        return NULL;
    }
    _rwFrameInit(frame);
    return frame;
}

// FUNCTION: 0x001DD190
void rwFrameDestroyRecurse(RwFrame *frame)
{
    if (frame) {
        RwFrame *child = frame->child;

        while (child) {
            RwFrame *next = child->next;

            rwFrameDestroyRecurse(child);
            child = next;
        }
        _rwPluginRegistryDeInitObject(&frameTKList, frame);
        if (rwObjectTestPrivateFlags(frame, rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ)) {
            rwLinkListRemoveLLLink(&frame->inDirtyListLink);
        }
        RwFreeListFree(FRAMEFREELIST, frame);
    }
}

// FUNCTION: 0x001DD200
RwBool RwFrameDestroyHierarchy(RwFrame *frame)
{
    rwFrameDestroyRecurse(frame);
    return TRUE;
}

// FUNCTION: 0x001DD220
RwFrame *RwFrameUpdateObjects(RwFrame *frame)
{
    RwUInt32 oldFlags =rwObjectGetPrivateFlags(frame->root);

    if (!(oldFlags & (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ))) {
        rwLinkListAddLLLink(&RWSRCGLOBAL(dirtyFrameList), &frame->root->inDirtyListLink);
    }
    rwObjectSetPrivateFlags(frame->root, oldFlags | rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ);
    rwObjectSetPrivateFlags(frame, rwObjectGetPrivateFlags(frame) | rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ);
    return frame;
}

// FUNCTION: 0x001DD280
RwMatrix *RwFrameGetLTM(RwFrame *frame)
{
    if (rwObjectTestPrivateFlags(frame->root, rwFRAMEPRIVATEHIERARCHYSYNCLTM)) {
        _rwFrameSyncHierarchyLTM(frame->root);
    }
    return &frame->ltm;
}

// FUNCTION: 0x001DD2A0
RwFrame *RwFrameRemoveChild(RwFrame *child)
{
    RwFrame *parent = rwFrameGetParent(child);
    RwFrame *curFrame = parent->child;

    if (curFrame == child) {
        parent->child = child->next;
    } else {
        while (curFrame->next != child) {
            curFrame = curFrame->next;
        }
        curFrame->next = child->next;
    }
    rwObjectSetParent(child, NULL);
    child->next = NULL;
    rwSetHierarchyRoot(child, child);       /* it is the root of its own hierarchy now */
    RwFrameUpdateObjects(child);
    return child;
}

/* a limit for the plugins' data in each frame; the game sets it to 0, so no plugin can extend the frames */
// FUNCTION: 0x001DD310
RwBool RwFrameSetStaticPluginsSize(RwInt32 size)
{
    size = (size + 15) & ~15;               /* the matrices are aligned */
    return _rwPluginRegistrySetStaticPluginsSize(&frameTKList, size);
}

/* The children lose their parent, but their root stays this frame (RwFrameRemoveChild made it one, if it was none before), which the caller
   then frees */
// FUNCTION: 0x001DD330
void _rwFrameDeInit(RwFrame *frame)
{
    RwFrame *child;

    _rwPluginRegistryDeInitObject(&frameTKList, frame);
    if (rwFrameGetParent(frame)) {
        RwFrameRemoveChild(frame);
    }
    if (rwObjectTestPrivateFlags(frame, rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ)) {
        rwLinkListRemoveLLLink(&frame->inDirtyListLink);
    }
    for (child = frame->child; child; child = child->next) {
        rwObjectSetParent(child, NULL);
    }
}

// FUNCTION: 0x001DD3A0
RwBool RwFrameDestroy(RwFrame *frame)
{
    _rwFrameDeInit(frame);
    RwFreeListFree(FRAMEFREELIST, frame);
    return TRUE;
}

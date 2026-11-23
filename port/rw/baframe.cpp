// PC port: RenderWare src/baframe.c -- frames: the frame module, RwFrameCreate, attaching objects to frames, and
// marking frame hierarchies dirty (RwFrameUpdateObjects).
#include "rwport.h"

// frameTKList (RW 0x003C0A24): rwport.h

extern RwModuleInfo frameModule;          // RW 0x0041AB04
extern RwFreeList s_frameFreeListSpace;   // RW 0x0041AAE0
// RwFrameSetFreeListCreateParams' values (.data): entries per block, blocks to preallocate
extern RwInt32 s_frameFreeListBlockSize;  // RW 0x003C0A3C
extern RwInt32 s_frameFreeListPrealloc;   // RW 0x003C0A40

static RwFreeList *&FrameFreeList() { return *RwEngineGlobal<RwFreeList *>(frameModule.globalsOffset); }

enum { rwFRAMEPRIVATEHIERARCHYSYNCLTM = 1, rwFRAMEPRIVATEHIERARCHYSYNCOBJ = 2,
       rwFRAMEPRIVATESUBTREESYNCLTM = 4, rwFRAMEPRIVATESUBTREESYNCOBJ = 8 };
enum { rwMATRIXTYPEORTHONORMAL_IDENTITY = 0x20003 };   // rwMATRIXTYPEORTHONORMAL | rwMATRIXINTERNALIDENTITY

// RW 0x001DCF80 _rwFrameOpen
void *_rwFrameOpen(void *instance, RwInt32 offset, RwInt32)
{
    frameModule.globalsOffset = offset;
    RwFreeList *fl = RwFreeListCreateAndPreallocateSpace(frameTKList.sizeOfStruct, s_frameFreeListBlockSize, 16,
                                                         s_frameFreeListPrealloc,
                                                         &s_frameFreeListSpace, rwMEMHINTDUR_GLOBAL | 0xE);
    FrameFreeList() = fl;
    if (!fl)
        return 0;
    rwLinkListInitialize(&RWSRCGLOBAL(dirtyFrameList));
    frameModule.numInstances++;
    return instance;
}

// RW 0x001DCFE0 _rwFrameClose
void *_rwFrameClose(void *instance, RwInt32, RwInt32)
{
    if (FrameFreeList()) {
        RwFreeListDestroy(FrameFreeList());
        FrameFreeList() = 0;
    }
    frameModule.numInstances--;
    return instance;
}

static void MatrixSetIdentity(RwMatrix *m)
{
    memset(m, 0, sizeof(*m));
    m->right.x = m->up.y = m->at.z = 1.0f;
    m->flags = rwMATRIXTYPEORTHONORMAL_IDENTITY;
}

// RW 0x001DD080 (RwFrameCreate's initialisation): an identity root frame with no children or objects
static void FrameInit(RwFrameFull *f)
{
    rwLinkListInitialize(&f->objectList);
    f->object.type = 0;   // rwFRAME
    f->object.subType = f->object.flags = f->object.privateFlags = 0;
    f->object.parent = 0;
    MatrixSetIdentity(&f->modelling);
    MatrixSetIdentity(&f->ltm);
    f->child = 0;
    f->next = 0;
    f->root = f;
    _rwPluginRegistryInitObject(&frameTKList, f);
}

// RW 0x001DD160 RwFrameCreate
extern "C" RwFrame *RwFrameCreate(void)
{
    RwFrameFull *f = (RwFrameFull *)RwFreeListAlloc(FrameFreeList(), rwMEMHINTDUR_EVENT | 0xE);
    if (!f)
        return 0;
    FrameInit(f);
    return (RwFrame *)f;
}

// RW 0x001DD220 RwFrameUpdateObjects: queue the hierarchy's root on the dirty list, mark the frame's subtree
extern "C" RwFrame *RwFrameUpdateObjects(RwFrame *frame)
{
    RwFrameFull *f = (RwFrameFull *)frame;
    RwFrameFull *root = f->root;
    RwUInt8 old = root->object.privateFlags;
    if (!(old & (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ)))
        rwLinkListAddLLLink(&RWSRCGLOBAL(dirtyFrameList), &root->inDirtyListLink);
    root->object.privateFlags = old | rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ;
    f->object.privateFlags |= rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ;
    return frame;
}

// RW 0x001E0900 _rwObjectHasFrameSetFrame: move an object (camera, light ..) onto another frame's object list
extern "C" void *_rwObjectHasFrameSetFrame(void *object, RwFrame *frame)
{
    RwObjectHasFrame *o = (RwObjectHasFrame *)object;
    if (o->object.parent)
        rwLLLinkRemove(&o->lFrame);
    o->object.parent = frame;
    if (frame) {
        rwLinkListAddLLLink(&((RwFrameFull *)frame)->objectList, &o->lFrame);
        RwFrameUpdateObjects(frame);
    }
    return object;
}

// RW 0x001DD020: a subtree's root pointer
static void FrameSetRoot(RwFrameFull *f, RwFrameFull *root)
{
    f->root = root;
    for (RwFrameFull *c = f->child; c; c = c->next)
        FrameSetRoot(c, root);
}

// RW 0x001DD2A0 RwFrameRemoveChild: the frame becomes the root of its own hierarchy
extern "C" RwFrame *RwFrameRemoveChild(RwFrame *child)
{
    RwFrameFull *f = (RwFrameFull *)child;
    RwFrameFull *parent = (RwFrameFull *)f->object.parent;
    if (parent->child == f) {
        parent->child = f->next;
    } else {
        RwFrameFull *prev = parent->child;
        while (prev->next != f)
            prev = prev->next;
        prev->next = f->next;
    }
    f->object.parent = 0;
    f->next = 0;
    FrameSetRoot(f, f);
    RwFrameUpdateObjects(child);
    return child;
}

// RW 0x001DD330: destroy one frame (its children become orphans, its objects stay)
static void FrameDeInit(RwFrameFull *f)
{
    _rwPluginRegistryDeInitObject(&frameTKList, f);
    if (f->object.parent)
        RwFrameRemoveChild((RwFrame *)f);
    if (f->object.privateFlags & (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ))
        rwLLLinkRemove(&f->inDirtyListLink);
    for (RwFrameFull *c = f->child; c; c = c->next)
        c->object.parent = 0;
}

extern "C" RwMatrix *_rwMatrixMultiply(RwMatrix *dst, const RwMatrix *a, const RwMatrix *b);   // plcore/bamatrix.cpp

// the sync callback of every object on a frame (cameras: the frustum, lights, atomics: their bounds)
static void FrameSyncObjects(RwFrameFull *f)
{
    RwLLLink *end = rwLinkListGetTerminator(&f->objectList);
    for (RwLLLink *l = rwLinkListGetFirstLLLink(&f->objectList); l != end; l = rwLLLinkGetNext(l)) {
        RwObjectHasFrame *o = (RwObjectHasFrame *)((char *)l - 8);
        o->sync(o);
    }
}

// RW 0x001E14D0: objects only, for a sibling chain and its subtrees
static void FrameSyncChildrenObjects(RwFrameFull *f)
{
    for (; f; f = f->next) {
        FrameSyncObjects(f);
        f->object.privateFlags &= ~rwFRAMEPRIVATESUBTREESYNCOBJ;
        FrameSyncChildrenObjects(f->child);
    }
}

// RW 0x001E1450: LTMs (ltm = modelling * parent ltm where this frame or an ancestor changed) and objects
static void FrameSyncChildrenLTM(RwFrameFull *f, RwUInt32 dirty)
{
    for (; f; f = f->next) {
        RwUInt32 d = f->object.privateFlags | dirty;
        if (d & rwFRAMEPRIVATESUBTREESYNCLTM)
            _rwMatrixMultiply(&f->ltm, &f->modelling, &((RwFrameFull *)f->object.parent)->ltm);
        FrameSyncObjects(f);
        f->object.privateFlags &= ~(rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ);
        FrameSyncChildrenLTM(f->child, d);
    }
}

// RW 0x001E1530: one dirty hierarchy from its root
static void FrameSyncHierarchy(RwFrameFull *root)
{
    RwUInt8 flags = root->object.privateFlags;
    if (!(flags & rwFRAMEPRIVATEHIERARCHYSYNCLTM)) {
        FrameSyncObjects(root);
        FrameSyncChildrenObjects(root->child);
    } else {
        if (flags & rwFRAMEPRIVATESUBTREESYNCLTM)
            root->ltm = root->modelling;
        FrameSyncObjects(root);
        FrameSyncChildrenLTM(root->child, flags & rwFRAMEPRIVATESUBTREESYNCLTM);
    }
    root->object.privateFlags = flags & 0xF0;
}

// RW 0x001E15E0 _rwFrameSyncDirty: every hierarchy on the dirty list, then the list is empty
extern "C" RwBool _rwFrameSyncDirty(void)
{
    RwLinkList *dirty = &RWSRCGLOBAL(dirtyFrameList);
    RwLLLink *end = rwLinkListGetTerminator(dirty);
    for (RwLLLink *l = rwLinkListGetFirstLLLink(dirty); l != end; l = rwLLLinkGetNext(l))
        FrameSyncHierarchy((RwFrameFull *)((char *)l - 8));
    rwLinkListInitialize(dirty);
    return 1;
}

// RW 0x001DD3A0 RwFrameDestroy
extern "C" RwInt32 RwFrameDestroy(RwFrame *frame)
{
    FrameDeInit((RwFrameFull *)frame);
    RwFreeListFree(FrameFreeList(), frame);
    return 1;
}

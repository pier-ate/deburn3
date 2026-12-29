/*
 * RenderWare Audio, core: references to objects as seen through one interface.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwasound.h"

/* calls the slot's function and returns the reference, or NULL if the function did */
static __inline RwaObjectRef *SlotSet(RwaObjectRef *ref, RwUInt32 slot, void *value)
{
    RwaObject     *object = ref->object;
    const RwaSlot *s = &ref->implementation->setSlots[slot];
    RwInt32        index = s->index;

    return s->function(object, index, value) ? ref : NULL;
}
static __inline RwaObjectRef *SlotGet(RwaObjectRef *ref, RwUInt32 slot, void *value)
{
    const RwaSlot *s = &ref->implementation->getSlots[slot];
    RwInt32        index = s->index;

    return s->function(ref->object, index, value) ? ref : NULL;
}

/* the object's count of references, behind its private data */
#define OBJECTREFCOUNT(object) ((RwUInt32 *)RwaObjectGetEnd(object))

// GLOBAL: 0x0041B820
static RwLinkList objectRefs = {0};
// GLOBAL: 0x0041B828
static RwaFreeList objectRefFreeList = {0};
// GLOBAL: 0x0041B84C
static RwBool objectRefOpen = 0;

// FUNCTION: 0x001FB9E0
RwBool _rwaObjectRefOpen(void)
{
    rwLinkListInitialize(&objectRefs);
    if (!RwaFreeListCreate(sizeof(RwaObjectRef), 64, 8, 0, &objectRefFreeList, rwMEMHINTDUR_GLOBAL | rwaID_OBJECT)) {
        return FALSE;
    }
    objectRefOpen = TRUE;
    return TRUE;
}

// FUNCTION: 0x001FBA20
void RwaObjectRefDestroy(RwaObjectRef *ref, RwaObjectRefMemory *memory)
{
    RwaObjectRefMemory none;
    RwaObject         *object;

    none.callBack = NULL;
    none.data = NULL;
    none.ref = NULL;
    none.implementation = NULL;
    if (!memory) {
        memory = &none;
    }
    if (ref->refCount > 0) {
        ref->refCount--;
        return;
    }
    if (ref->implementation) {
        if (RwaImplementationRelease(ref->implementation) == TRUE) {
            memory->implementation = ref->implementation;
        }
    }
    object = ref->object;
    if (--*OBJECTREFCOUNT(object) == 0) {
        if (!(ref->flags & rwaOBJECTREFFLAGKEEPOBJECT)) {
            RwaObjectDestroy(object, memory->callBack, memory->data);
        }
    }
    rwLinkListRemoveLLLink(&ref->link);
    if (!(ref->flags & rwaOBJECTREFFLAGUSERMEMORY)) {
        RwaFreeListFree(&objectRefFreeList, ref);
    }
    memory->ref = ref;
}

// FUNCTION: 0x001FBAE0
RwaObjectRef *RwaObjectRefSet(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, void *value)
{
    return SlotSet(ref, slot, value);
}

// FUNCTION: 0x001FBB10
RwaObjectRef *RwaObjectRefGet(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, void *value)
{
    return SlotGet(ref, slot, value);
}

// FUNCTION: 0x001FBB40
RwaObjectRef *RwaObjectRefSetReal(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, RwReal value)
{
    if (!ref) {
        return NULL;
    }
    return RwaObjectRefSet(ref, slot, table, &value);
}

/* the linker folds it with RwaObjectRefSetReal */
// EXTERN: 0x001FBB40
RwaObjectRef *RwaObjectRefSetUInt32(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, RwUInt32 value)
{
    if (!ref) {
        return NULL;
    }
    return RwaObjectRefSet(ref, slot, table, &value);
}

// FUNCTION: 0x001FBB70
RwaObjectRef *RwaObjectRefSetPointer(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, void *value)
{
    if (!ref) {
        return NULL;
    }
    return SlotSet(ref, slot, value);
}

// FUNCTION: 0x001FBBB0
RwUInt32 RwaObjectRefGetUInt32(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, RwBool *ok)
{
    /* the parameter is used again for the result */
    RwUInt32     *value = &slot;
    RwaObjectRef *result = RwaObjectRefGet(ref, slot, table, value);

    if (ok) {
        *ok = result != NULL;
    }
    return slot;
}

// FUNCTION: 0x001FBBF0
void *RwaObjectRefGetPointer(RwaObjectRef *ref, RwUInt32 slot, RwUInt32 table, RwBool *ok)
{
    void         *value;
    RwaObjectRef *result = SlotGet(ref, slot, &value);

    if (ok) {
        *ok = result != NULL;
    }
    return value;
}

// FUNCTION: 0x001FBC40
void _rwaObjectRefClose(void)
{
    while (!rwLinkListEmpty(&objectRefs)) {
        RwaObjectRefDestroy(rwLLLinkGetData(rwLinkListGetFirstLLLink(&objectRefs), RwaObjectRef, link), NULL);
    }
    RwaFreeListDestroy(&objectRefFreeList);
    objectRefOpen = FALSE;
}

// FUNCTION: 0x001FBC90
RwaObjectRef *RwaObjectRefCreate(RwaObject *object, RwaInterface *interfaceDef, const RwaObjectRefParams *params)
{
    RwaObjectRefParams defaults;
    RwaObjectRef      *ref;

    if (!params) {
        defaults.hint = 0;
        defaults.mallocFn = NULL;
        defaults.pad08 = NULL;
        defaults.pad04 = NULL;
        defaults.objectFlags = rwaOBJECTFLAGREFCOUNT;
        defaults.inPlace = NULL;
        params = &defaults;
    }
    ref = params->inPlace;
    if (ref) {
        ref->flags = rwaOBJECTREFFLAGUSERMEMORY;
    } else {
        ref = (RwaObjectRef *)RwaFreeListAlloc(&objectRefFreeList, rwMEMHINTDUR_EVENT | rwaID_OBJECT);
        ref->flags = 0;
    }
    ref->flags |= rwaOBJECTREFFLAGKEEPOBJECT;
    ref->object = object;
    ref->implementation = NULL;
    ref->refCount = 0;
    if (!interfaceDef) {
        interfaceDef = (RwaInterface *)object->cls->attributes->interfaceDef;
    }
    if (interfaceDef) {
        ref->implementation = RwaImplementationCreate(interfaceDef, object->cls, params->mallocFn, params->hint);
        if (!ref->implementation) {
            if (!(ref->flags & rwaOBJECTREFFLAGUSERMEMORY)) {
                RwaFreeListFree(&objectRefFreeList, ref);
            }
            return NULL;
        }
    }
    ++*OBJECTREFCOUNT(ref->object);
    rwLLLinkInitialize(&ref->link);
    rwLinkListAddLLLink(&objectRefs, &ref->link);
    return ref;
}

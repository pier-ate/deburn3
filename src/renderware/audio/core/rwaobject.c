/*
 * RenderWare Audio, core: objects.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwaobject.h"

#define rwaOBJECTPARAMSBUFFER 0x200

/* what the search callbacks take */
typedef struct FlagsQuery {
    RwaClass *cls;
    RwUInt32  flags;
} FlagsQuery;

typedef struct ObjectQuery {
    RwaObject *object;
    RwaClass  *cls;
} ObjectQuery;

// GLOBAL: 0x0041B424
static RwaObject rootObjectMemory = {0};
// GLOBAL: 0x0041B44C
static RwLinkList objectList = {0};
// GLOBAL: 0x0041B454
static RwBool objectsClosing = 0;
// GLOBAL: 0x0041B458
static RwaFreeList connectionFreeList = {0};
// GLOBAL: 0x0041B47C
static RwaObject *rootObject = 0;
// GLOBAL: 0x0041B480
static RwBool objectsOpen = 0;

/* only rwaclass.c uses it, but its place, in front of rwawavedict.c's data, is not that file's */
// GLOBAL: 0x003C113C
RwUUID _rwaRootClassUUID = {0x55AD338C, 0x145E, 0x457E, {0xA7, 0x5B, 0x1F, 0x55, 0xDD, 0x97, 0xB7, 0xEF}};

// FUNCTION: 0x001F5AD0
static RwaObject *RootObjectAlloc(RwaClass *cls, void *data, void *params, RwUInt32 size)
{
    return &rootObjectMemory;
}

// FUNCTION: 0x001F5AE0
static RwBool ObjectFlagsCallBack(RwaObject *object, void *data)
{
    FlagsQuery *query = (FlagsQuery *)data;

    if (object->cls == query->cls && (object->flags & rwaOBJECTFLAG4)) {
        query->flags = object->flags;
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001F5B10
static void ObjectInitialize(RwaObject *object, RwaClass *cls, RwUInt32 flags, RwUInt32 offset)
{
    object->cls = cls;
    object->flags = flags;
    object->data = (RwUInt8 *)object + offset;
    if (object->flags & rwaOBJECTFLAGPINS) {
        RwaPins   *pins = RwaObjectGetPins(object);
        RwaSetPin *setPin = (RwaSetPin *)(pins + 1);
        RwaGetPin *getPin;
        RwUInt16   i, n;

        pins->setPins = setPin;
        pins->getPins = (RwaGetPin *)&setPin[cls->attributes->numSet];
        n = cls->attributes->numSet;
        for (i = 0; i < n; i++) {
            setPin->connections.link.next = (RwLLLink *)setPin;
            setPin->connections.link.prev = (RwLLLink *)setPin;
            setPin->pad08 = setPin;
            setPin++;
        }
        getPin = pins->getPins;
        n = cls->attributes->numGet;
        for (i = 0; i < n; i++) {
            rwLinkListInitialize(&getPin[i].connections);
        }
    }
    if (object->flags & rwaOBJECTFLAGREFCOUNT) {
        *(RwUInt32 *)RwaObjectGetEnd(object) = 0;
    }
    rwLinkListInitialize(&object->children);
    rwLLLinkInitialize(&object->sibling);
}

// FUNCTION: 0x001F5BE0
RwBool _rwaObjectFindByClassCallBack(RwaObject *object, void *data)
{
    ObjectQuery *query = (ObjectQuery *)data;

    if (object->cls == query->cls) {
        query->object = object;
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001F5C00
void RwaObjectForAll(RwaObjectCallBack callBack, void *data)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&objectList);

    while (cur != rwLinkListGetTerminator(&objectList)) {
        if (!callBack(rwLLLinkGetData(cur, RwaObject, link), data)) {
            break;
        }
        cur = rwLLLinkGetNext(cur);
    }
}

// FUNCTION: 0x001F5C40
RwaObject *_rwaObjectForAllBeginFrame(RwaObject *object, RwBool skipSelf)
{
    RwaObject *result = object;
    RwaObject *r;       /* read without a value if the first class has no function; the compiler takes the parameter's place for it */
    RwLLLink  *cur;

    if (!skipSelf) {
        if (object->cls->beginFrame) {
            r = object->cls->beginFrame(object);
        }
        if (!r) {
            result = NULL;
        }
    }
    cur = rwLinkListGetFirstLLLink(&object->children);
    while (cur != rwLinkListGetTerminator(&object->children)) {
        RwaObject *child = rwLLLinkGetData(cur, RwaObject, sibling);

        cur = rwLLLinkGetNext(cur);
        if (child->cls->beginFrame) {
            r = child->cls->beginFrame(child);
        }
        if (!r) {
            result = NULL;
        }
    }
    return result;
}

// FUNCTION: 0x001F5CB0
RwaObject *_rwaObjectForAllEndFrame(RwaObject *object, RwBool skipSelf)
{
    RwaObject *result = object;
    RwaObject *r;       /* the same as in _rwaObjectForAllBeginFrame */
    RwLLLink  *cur;

    if (!skipSelf) {
        if (object->cls->endFrame) {
            r = object->cls->endFrame(object);
        }
        if (!r) {
            result = NULL;
        }
    }
    cur = rwLinkListGetFirstLLLink(&object->children);
    while (cur != rwLinkListGetTerminator(&object->children)) {
        RwaObject *child = rwLLLinkGetData(cur, RwaObject, sibling);

        cur = rwLLLinkGetNext(cur);
        if (child->cls->endFrame) {
            r = child->cls->endFrame(child);
        }
        if (!r) {
            result = NULL;
        }
    }
    return result;
}

// FUNCTION: 0x001F5D20
static void *ObjectIsOfClass(RwLLLink *link, void *data)
{
    return rwLLLinkGetData(link, RwaObject, link)->cls == (RwaClass *)data ? link : NULL;
}

// FUNCTION: 0x001F5D40
RwaObject *_rwaObjectDisconnect(RwaObject *object, RwUInt32 index, RwInt32 kind)
{
    RwaPins       *pins = RwaObjectGetPins(object);
    RwaConnection *connection;
    RwLLLink      *cur, *last;

    /* the last connection of a list stays: the loops end at it, not at the terminator */
    if (kind == rwaATTRIBUTESET) {
        RwaSetPin *pin = &pins->setPins[index];

        cur = pin->connections.link.next;
        last = pin->connections.link.prev;
        while (cur != last) {
            connection = rwLLLinkGetData(cur, RwaConnection, sink);
            cur = rwLLLinkGetNext(cur);
            rwLinkListRemoveLLLink(&connection->source);
            rwLinkListRemoveLLLink(&connection->sink);
            RwaFreeListFree(&connectionFreeList, connection);
        }
    } else {
        RwaGetPin *pin = &pins->getPins[index];

        cur = pin->connections.link.next;
        last = pin->connections.link.prev;
        while (cur != last) {
            connection = rwLLLinkGetData(cur, RwaConnection, source);
            cur = rwLLLinkGetNext(cur);
            rwLinkListRemoveLLLink(&connection->source);
            rwLinkListRemoveLLLink(&connection->sink);
            RwaFreeListFree(&connectionFreeList, connection);
        }
    }
    return object;
}

// FUNCTION: 0x001F5E30
RwaObject *_rwaObjectGetRoot(void)
{
    return rootObject;
}

// FUNCTION: 0x001F5E40
RwUInt32 _rwaObjectGetSize(RwaClass *cls, RwUInt32 flags, RwUInt32 *offset)
{
    RwUInt32 size;
    RwUInt32 dummy;

    if (!offset) {
        offset = &dummy;
    }
    size = sizeof(RwaObject);
    if (RwaClassGetDataSize(cls) > 0) {
        if (!RwaLinkListCount(&objectList, ObjectIsOfClass, cls)) {
            if (RwaClassGetAlignment(cls) == 1) {
                cls->size &= rwaCLASSSIZEMASK;
                cls->size |= rwaLOG2(4) << rwaCLASSALIGNSHIFT;
            }
        }
        *offset = (sizeof(RwaObject) + RwaClassGetAlignment(cls) - 1) & ~(RwaClassGetAlignment(cls) - 1);
        size = *offset + RwaClassGetDataSize(cls);
    } else {
        *offset = 0;
    }
    if (flags & rwaOBJECTFLAGREFCOUNT) {
        size += sizeof(RwUInt32);
    }
    if (flags & rwaOBJECTFLAGPINS) {
        size += sizeof(RwaPins) + cls->attributes->numSet * sizeof(RwaSetPin) + cls->attributes->numGet * sizeof(RwaGetPin);
    }
    return size;
}

// FUNCTION: 0x001F5F00
RwUInt32 _rwaClassGetObjectFlags(RwaClass *cls)
{
    FlagsQuery query;

    query.cls = cls;
    query.flags = 0;
    RwaObjectForAll(ObjectFlagsCallBack, &query);
    return query.flags;
}

// FUNCTION: 0x001F5F30
void RwaObjectDestroy(RwaObject *object, void *callBack, void *data)
{
    RwLLLink *cur, *next;
    RwUInt32  i, n;

    if (object->cls->destruct) {
        object->cls->destruct(object, callBack, data);
    }
    if (rwLLLinkAttached(&object->sibling)) {
        rwLinkListRemoveLLLink(&object->sibling);
        rwLLLinkInitialize(&object->sibling);
    }
    /* The children stay, and leave the list. But their own links and parent pointers still lead to the old places. */
    cur = rwLinkListGetFirstLLLink(&object->children);
    while (cur != rwLinkListGetTerminator(&object->children)) {
        next = rwLLLinkGetNext(cur);
        rwLinkListRemoveLLLink(cur);
        cur = next;
    }
    if (object->flags & rwaOBJECTFLAGPINS) {
        n = object->cls->attributes->numSet;
        for (i = 0; i < n; i++) {
            _rwaObjectDisconnect(object, i, rwaATTRIBUTESET);
        }
        n = object->cls->attributes->numGet;
        for (i = 0; i < n; i++) {
            _rwaObjectDisconnect(object, i, rwaATTRIBUTEGET);
        }
    }
    rwLinkListRemoveLLLink(&object->link);
    _rwaClassFreeObject(object, callBack, data);
}

// FUNCTION: 0x001F6010
void _rwaObjectClose(void)
{
    objectsClosing = TRUE;
    RwaObjectDestroy(rootObject, NULL, NULL);
    rootObject = NULL;
    RwaFreeListDestroy(&connectionFreeList);
    objectsOpen = FALSE;
}

/* Makes an object of a class under a parent (NULL: the root object), which must be of a class that may have such children. params NULL: the
   class's defaults. The memory comes from alloc, or from the class if there is no alloc or it gives NULL. */
// FUNCTION: 0x001F6050
RwaObject *RwaObjectCreate(RwaClass *cls, RwaObject *parent, RwUInt32 flags, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaObject *object;
    void      *paramsMemory;
    RwUInt32   offset;
    RwUInt32   size;
    RwUInt8    buffer[rwaOBJECTPARAMSBUFFER];

    flags &= rwaOBJECTFLAGPINS | rwaOBJECTFLAGREFCOUNT | rwaOBJECTFLAG4;
    if (rootObject) {
        if (!parent) {
            parent = rootObject;
        }
        if (!_rwaClassIsParent(parent->cls, cls)) {
            return NULL;
        }
    }
    paramsMemory = NULL;
    if (!params) {
        params = buffer;
        if (cls->paramsSize > sizeof(buffer)) {
            paramsMemory = RwaMalloc(cls->paramsSize, rwMEMHINTDUR_FUNCTION | rwaID_OBJECT);
            if (!paramsMemory) {
                return NULL;
            }
            params = paramsMemory;
        }
        if (cls->defaultParams) {
            cls->defaultParams(NULL, params);
        } else {
            params = NULL;
        }
    }
    size = _rwaObjectGetSize(cls, flags, &offset);
    if (RwaClassGetAlignment(cls) > 8) {
        size += RwaClassGetAlignment(cls);
    }
    if (alloc && (object = alloc(cls, data, params, size)) != NULL) {
        flags |= rwaOBJECTFLAGUSERALLOC;
    } else {
        if ((!cls->heap && !_rwaClassCreateHeap(cls, size, (flags & rwaOBJECTFLAG4) != 0))
            || !(object = _rwaClassAllocObject(cls, size))) {
            if (paramsMemory) {
                RwaFree(paramsMemory);
            }
            return NULL;
        }
    }
    object->parent = parent;
    ObjectInitialize(object, cls, flags, offset);
    if (rootObject) {
        rwLinkListAddLLLink(&parent->children, &object->sibling);
    }
    if (object->cls->construct && !object->cls->construct(object, parent, params, alloc, data)) {
        if (paramsMemory) {
            RwaFree(paramsMemory);
        }
        if (rootObject) {
            rwLinkListRemoveLLLink(&object->sibling);
        }
        _rwaClassFreeObject(object, NULL, NULL);
        return NULL;
    }
    if (paramsMemory) {
        RwaFree(paramsMemory);
    }
    rwLinkListAddLLLink(&objectList, &object->link);
    return object;
}

// FUNCTION: 0x001F62B0
RwBool _rwaObjectOpen(void)
{
    rwLinkListInitialize(&objectList);
    objectsClosing = FALSE;
    if (RwaFreeListCreate(sizeof(RwaConnection), 16, 8, 0, &connectionFreeList, rwMEMHINTDUR_GLOBAL | rwaID_OBJECT)) {
        objectsOpen = TRUE;
        rootObject = RwaObjectCreate(_rwaRootClass, NULL, 0, NULL, RootObjectAlloc, NULL);
        if (rootObject) {
            return TRUE;
        }
        RwaFreeListDestroy(&connectionFreeList);
    }
    objectsOpen = FALSE;
    return FALSE;
}

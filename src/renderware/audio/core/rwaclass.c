/*
 * RenderWare Audio, core: classes.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
// RWMATCH-FLAGS: /O2 /G6
#include "renderware/audio/rwaobject.h"

/* RwaClass.heap of a class that has at most one object at a time */
#define rwaNOHEAP ((void *)1)

/* what ClassHasInterface takes */
typedef struct InterfaceQuery {
    RwaInterface *interfaceDef;
    RwaList      *list;
} InterfaceQuery;

// GLOBAL: 0x0041B5E8
static RwaFreeList classFreeList = {0};
// GLOBAL: 0x0041B610
static RwaClass rootClass = {0};
// GLOBAL: 0x0041B66C
static RwaFreeList pinsFreeList = {0};
// GLOBAL: 0x0041B690
static RwaFreeList attributesFreeList = {0};
// GLOBAL: 0x0041B6B4
static RwBool classesClosing = 0;
// GLOBAL: 0x0041B6B8
static RwBool classesOpen = 0;
// GLOBAL: 0x0041B6BC
static RwBool creatingRoot = 0;

// GLOBAL: 0x003C113C
static RwUUID rootClassUUID = {0x55AD338C, 0x145E, 0x457E, {0xA7, 0x5B, 0x1F, 0x55, 0xDD, 0x97, 0xB7, 0xEF}};

// GLOBAL: 0x00764134
RwaClass *_rwaRootClass;

// FUNCTION: 0x001F8520
RwaClass *RwaClassSetInterface(RwaClass *cls, RwaInterface *interfaceDef)
{
    if (!RwaInterfaceIsSupported(interfaceDef, cls, TRUE)) {
        return NULL;
    }
    cls->attributes->interfaceDef = interfaceDef;
    return cls;
}

// FUNCTION: 0x001F8550
RwaClass *RwaClassSetID(RwaClass *cls, const RwUUID *uuid, RwChar *name)
{
    RwaUniqueIDSetName(&cls->id, name);
    RwaUniqueIDSetUUID(&cls->id, uuid);
    return cls;
}

// FUNCTION: 0x001F8580
RwaClass *RwaClassInitParams(RwaClass *cls, void *params)
{
    if (cls->defaultParams) {
        cls->defaultParams(NULL, params);
        return cls;
    }
    return NULL;
}

// FUNCTION: 0x001F85A0
RwaClass *_rwaClassCreateHeap(RwaClass *cls, RwUInt32 size, RwBool useFreeList)
{
    if (cls->heap) {
        return NULL;
    }
    if (cls->objectsPerBlock > 1) {
        if (useFreeList) {
            cls->heap = RwaFreeListCreate(size, cls->objectsPerBlock, RwaClassGetAlignment(cls), 1, NULL,
                                          rwMEMHINTDUR_EVENT | rwaID_CLASS);
            cls->flags |= rwaCLASSFLAGFREELISTHEAP;
        } else {
            cls->heap = RwaHeapCreate(size, cls->objectsPerBlock, RwaClassGetAlignment(cls), 1, NULL);
            cls->flags |= rwaCLASSFLAGHEAP;
        }
    } else {
        cls->heap = rwaNOHEAP;
    }
    return cls->heap ? cls : NULL;
}

// FUNCTION: 0x001F8640
RwaObject *_rwaClassAllocObject(RwaClass *cls, RwUInt32 size)
{
    if (cls->flags & rwaCLASSFLAGFREELISTHEAP) {
        return (RwaObject *)RwaFreeListAlloc((RwaFreeList *)cls->heap, cls->memoryHint);
    }
    if (cls->flags & rwaCLASSFLAGHEAP) {
        return (RwaObject *)RwaHeapAlloc((RwaHeap *)cls->heap, size);
    }
    return (RwaObject *)RwaMalloc(size, cls->memoryHint);
}

// FUNCTION: 0x001F8690
void _rwaClassFreeObject(RwaObject *object, void *callBack, void *data)
{
    RwaClass *cls = object->cls;
    void     *memory = object;
    RwUInt32  offset;

    if (object->flags & rwaOBJECTFLAGMEMORYBEFORE) {
        memory = ((void **)object)[-1];
    } else if (object->flags & rwaOBJECTFLAGMEMORYBEHIND) {
        RwUInt32 size = _rwaObjectGetSize(cls, object->flags & (rwaOBJECTFLAGPINS | rwaOBJECTFLAGUSERWORD | rwaOBJECTFLAG4), &offset);

        memory = *(void **)((RwUInt8 *)object + size);
    }
    if (cls->heap && (!callBack || !(object->flags & rwaOBJECTFLAGUSERALLOC))) {
        if (cls->flags & rwaCLASSFLAGFREELISTHEAP) {
            RwaFreeListFree((RwaFreeList *)cls->heap, memory);
        } else if (cls->flags & rwaCLASSFLAGHEAP) {
            RwaHeapFree((RwaHeap *)cls->heap, memory);
        } else {
            RwaFree(memory);
        }
    } else if (callBack) {
        ((RwaObjectFreeFn)callBack)(memory, data);
    }
}

// FUNCTION: 0x001F8720
RwaClass *_rwaClassIsParent(RwaClass *parent, RwaClass *child)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&parent->children);

    while (cur != rwLinkListGetTerminator(&parent->children)) {
        RwaClass *cls = rwLLLinkGetData(cur, RwaClass, link);

        cur = rwLLLinkGetNext(cur);
        if (cls == child) {
            return parent;
        }
    }
    return NULL;
}

// FUNCTION: 0x001F8750
RwaClass *_rwaClassFind(RwaClass *root, RwaClass **parent, RwaClassCallBack callBack, void *data, RwBool includeRoot)
{
    RwLinkList *list;
    RwLLLink   *cur;
    RwaClass   *cls = root;

    if (!cls) {
        cls = _rwaRootClass;
    }
    root = cls;
    if (includeRoot == TRUE) {
        if (callBack(root, root, data) == TRUE) {
            if (parent) {
                *parent = root;
            }
            return root;
        }
    }
    list = &root->children;
    cur = rwLinkListGetFirstLLLink(list);
    while (cur != rwLinkListGetTerminator(list)) {
        cls = rwLLLinkGetData(cur, RwaClass, link);
        if (callBack(root, cls, data) == TRUE) {
            if (parent) {
                *parent = root;
            }
            return cls;
        }
        cls = _rwaClassFind(cls, parent, callBack, data, FALSE);
        if (cls) {
            return cls;
        }
        cur = rwLLLinkGetNext(cur);
    }
    if (parent) {
        *parent = NULL;
    }
    return NULL;
}

// FUNCTION: 0x001F8800
static RwBool ClassHasInterface(RwaClass *parent, RwaClass *cls, void *data)
{
    InterfaceQuery *query = (InterfaceQuery *)data;

    if (!(cls->flags & rwaCLASSFLAGHASATTRIBUTES)) {
        return FALSE;
    }
    if (query->list && RwaInterfaceIsSupported(query->interfaceDef, cls, FALSE)) {
        if (RwaListAdd(query->list, cls)) {
            return FALSE;
        }
        RwaListDestroy(query->list);
        query->list = NULL;
    }
    return FALSE;
}

// FUNCTION: 0x001F8860
static RwBool ClassMatchesUUID(RwaClass *parent, RwaClass *cls, void *data)
{
    return RwaUUIDCompare(cls->id.uuid, (const RwUUID *)data) == 0;
}

// FUNCTION: 0x001F8880
static RwaClass *ClassFreeAttributes(RwaClass *cls)
{
    RwaAttribute *table;
    RwUInt16      n;

    if (cls->flags & rwaCLASSFLAGHASATTRIBUTES) {
        table = cls->attributes->setTable;
        n = cls->attributes->numSet;
        while (n > 0) {
            n--;
            RwaUniqueIDDeinitialize(&table[n].id);
        }
        table = cls->attributes->getTable;
        n = cls->attributes->numGet;
        while (n > 0) {
            n--;
            RwaUniqueIDDeinitialize(&table[n].id);
        }
        if (!(cls->flags & rwaCLASSFLAGSTATICTABLES)) {
            RwaFree(cls->attributes->setTable);
        }
        cls->attributes->setTable = NULL;
        cls->attributes->getTable = NULL;
    }
    return cls;
}

// FUNCTION: 0x001F8910
static void ClassFree(RwaClass *cls)
{
    ClassFreeAttributes(cls);
    RwaUniqueIDDeinitialize(&cls->id);
    if ((cls->flags & rwaCLASSFLAGHASPINS) && !(cls->flags & rwaCLASSFLAGSTATICPINS)) {
        RwaFreeListFree(&pinsFreeList, cls->pins);
    }
    if ((cls->flags & rwaCLASSFLAGHASATTRIBUTES) && !(cls->flags & rwaCLASSFLAGSTATICATTRIBUTES)) {
        RwaFreeListFree(&attributesFreeList, cls->attributes);
    }
    if (cls->flags & rwaCLASSFLAGFREELIST) {
        RwaFreeListFree(&classFreeList, cls);
    }
}

// FUNCTION: 0x001F8970
RwBool RwaClassDestroy(RwaClass *cls)
{
    RwLinkList *children = &cls->children;

    while (!rwLinkListEmpty(children)) {
        if (!RwaClassDestroy(rwLLLinkGetData(rwLinkListGetFirstLLLink(children), RwaClass, link))) {
            return FALSE;
        }
    }
    if (cls->destroy) {
        cls->destroy(cls);
    }
    if (cls->flags & rwaCLASSFLAGHASATTRIBUTES) {
        RwaAttributeSet *attributes = cls->attributes;

        while (!rwLinkListEmpty(&attributes->implementations)) {
            RwaImplementationRelease(rwLLLinkGetData(rwLinkListGetFirstLLLink(&attributes->implementations), RwaImplementation, link));
        }
    }
    if (cls->flags & rwaCLASSFLAGHASPINS) {
        RwLinkList *pins = cls->pins;

        while (!rwLinkListEmpty(pins)) {
            _rwaTypeInfoFree(rwLLLinkGetData(rwLinkListGetFirstLLLink(pins), RwaTypeInfo, link));
        }
    }
    if (cls->heap) {
        if (cls->flags & rwaCLASSFLAGFREELISTHEAP) {
            RwaFreeListDestroy((RwaFreeList *)cls->heap);
        } else if (cls->flags & rwaCLASSFLAGHEAP) {
            RwaHeapDestroy((RwaHeap *)cls->heap);
        }
        cls->heap = NULL;
    }
    if (cls != &rootClass) {
        rwLinkListRemoveLLLink(&cls->link);
    }
    ClassFree(cls);
    return TRUE;
}

// FUNCTION: 0x001F8A40
RwBool RwaClassFindByInterface(RwaClass *root, RwaInterface *interfaceDef, RwaList *list)
{
    InterfaceQuery query;

    query.interfaceDef = interfaceDef;
    query.list = list;
    _rwaClassFind(root, NULL, ClassHasInterface, &query, TRUE);
    return query.list != NULL;
}

// FUNCTION: 0x001F8B10
RwaClass *RwaClassFindByUUID(RwaClass *root, const RwUUID *uuid, RwaClass **parent)
{
    RwUUID    copy = *uuid;
    RwaClass *foundParent;
    /* a guess: the compiler puts a plain call's function in place here, as it does (and did for the game) in RwaClassFindByInterface */
    RwaClass *(*find)(RwaClass *, RwaClass **, RwaClassCallBack, void *, RwBool) = _rwaClassFind;
    RwaClass *cls = find(root, &foundParent, ClassMatchesUUID, &copy, TRUE);

    if (parent) {
        *parent = foundParent;
    }
    return cls;
}

// FUNCTION: 0x001F8B70
RwaClass *RwaClassSetAttributes(RwaClass *cls, RwaAttribute *setTable, RwUInt16 numSet, RwaAttribute *getTable, RwUInt16 numGet)
{
    RwUInt16 i;

    if (!setTable && !getTable) {
        cls->flags &= ~rwaCLASSFLAGSTATICTABLES;
        cls->attributes->setTable =
            (RwaAttribute *)RwaMalloc((numSet + numGet) * sizeof(RwaAttribute), rwMEMHINTDUR_EVENT | rwaID_CLASS);
        if (cls->attributes->setTable) {
            cls->attributes->getTable = &cls->attributes->setTable[numSet];
        } else {
            return NULL;
        }
    } else {
        RwaAttribute *attribute;

        for (i = 0; i < numSet; i++) {
            attribute = &setTable[i];
            if (RwaTypeResolve(&attribute->type)) {
                if (!attribute->function) {
                    attribute->function = RwaNop;
                }
            } else {
                return NULL;
            }
        }
        cls->attributes->setTable = setTable;
        cls->attributes->numSet = numSet;
        for (i = 0; i < numGet; i++) {
            attribute = &getTable[i];
            if (RwaTypeResolve(&attribute->type)) {
                if (!attribute->function) {
                    attribute->function = RwaNop;
                }
            } else {
                return NULL;
            }
        }
        cls->flags |= rwaCLASSFLAGSTATICTABLES;
        cls->attributes->getTable = getTable;
        cls->attributes->numGet = numGet;
    }
    return cls;
}

// FUNCTION: 0x001F8C90
static void ClassInitAttributes(RwaClass *cls, RwInt32 kind)
{
    RwaTypeInfo  *type = _rwaTypeListGet(&_rwaTypeList, 0);
    RwaAttribute *table;
    RwUInt16      i, n;

    if (kind == 1) {
        table = cls->attributes->setTable;
        n = cls->attributes->numSet;
        for (i = 0; i < n; i++) {
            table[i].type.type = type;
            table[i].type.isUUID = FALSE;
            table[i].function = RwaNop;
            RwaUniqueIDInitialize(&table[i].id);
        }
    } else {
        table = cls->attributes->getTable;
        n = cls->attributes->numGet;
        for (i = 0; i < n; i++) {
            table[i].type.type = type;
            table[i].type.isUUID = FALSE;
            table[i].function = RwaNop;
            RwaUniqueIDInitialize(&table[i].id);
        }
    }
}

// FUNCTION: 0x001F8D30
void _rwaClassClose(void)
{
    classesClosing = TRUE;
    RwaClassDestroy(&rootClass);
    RwaFreeListDestroy(&pinsFreeList);
    RwaFreeListDestroy(&attributesFreeList);
    RwaFreeListDestroy(&classFreeList);
    classesOpen = FALSE;
}

// FUNCTION: 0x001F8D70
static void ClassInitialize(RwaClass *cls)
{
    if (cls->flags & rwaCLASSFLAGHASATTRIBUTES) {
        ClassInitAttributes(cls, 1);
        ClassInitAttributes(cls, 2);
    }
    RwaUniqueIDInitialize(&cls->id);
    if (cls->flags & rwaCLASSFLAGHASATTRIBUTES) {
        RwaAttributeSet *attributes = cls->attributes;

        rwLinkListInitialize(&attributes->implementations);
        attributes->interfaceDef = NULL;
        attributes->setTable = NULL;
        attributes->getTable = NULL;
        attributes->numSet = 0;
        attributes->numGet = 0;
    }
    if (cls->flags & rwaCLASSFLAGHASPINS) {
        RwLinkList *pins = cls->pins;

        rwLinkListInitialize(pins);
    }
    cls->size &= ~rwaCLASSSIZEMASK;
    cls->heap = NULL;
    cls->size &= rwaCLASSSIZEMASK;
    cls->size |= rwaLOG2(1) << rwaCLASSALIGNSHIFT;
    rwLinkListInitialize(&cls->children);
    cls->objectsPerBlock = 8;
    cls->paramsSize = 0;
    cls->pinTable = NULL;
    rwLLLinkInitialize(&cls->link);
    rwLinkListInitialize(&cls->list);
    cls->construct = NULL;
    cls->beginFrame = NULL;
    cls->endFrame = NULL;
    cls->destruct = NULL;
    cls->destroy = NULL;
    cls->defaultParams = NULL;
}

// FUNCTION: 0x001F8E20
RwaClass *RwaClassCreate(RwaClass *parent, RwUInt32 flags, RwaClass *cls, RwaAttributeSet *attributes, RwLinkList *pins,
                         RwUInt32 memoryHint)
{
    if (!parent && !creatingRoot) {
        parent = _rwaRootClass;
    }
    if (!cls) {
        cls = (RwaClass *)RwaFreeListAlloc(&classFreeList, rwMEMHINTDUR_EVENT | rwaID_CLASS);
        if (!cls) {
            return NULL;
        }
        cls->flags = rwaCLASSFLAGFREELIST;
    } else {
        cls->flags = 0;
    }
    cls->memoryHint = memoryHint;
    if (flags & rwaCLASSFLAGHASATTRIBUTES) {
        if (!attributes) {
            cls->attributes = (RwaAttributeSet *)RwaFreeListAlloc(&attributesFreeList, rwMEMHINTDUR_EVENT | rwaID_CLASS);
            if (!cls->attributes) {
                ClassFree(cls);
                return NULL;
            }
        } else {
            cls->attributes = attributes;
            cls->flags |= rwaCLASSFLAGSTATICATTRIBUTES;
        }
        memset(cls->attributes, 0, sizeof(RwaAttributeSet));
        cls->flags |= rwaCLASSFLAGHASATTRIBUTES;
    }
    if (flags & rwaCLASSFLAGHASPINS) {
        if (!pins) {
            cls->pins = (RwLinkList *)RwaFreeListAlloc(&pinsFreeList, rwMEMHINTDUR_EVENT | rwaID_CLASS);
            if (!cls->pins) {
                ClassFree(cls);
                return NULL;
            }
        } else {
            cls->pins = pins;
            cls->flags |= rwaCLASSFLAGSTATICPINS;
        }
        memset(cls->pins, 0, sizeof(RwLinkList));
        cls->flags |= rwaCLASSFLAGHASPINS;
    }
    ClassInitialize(cls);
    if (parent) {
        rwLinkListAddLLLink(&parent->children, &cls->link);
    }
    return cls;
}

// FUNCTION: 0x001F8F40
RwBool _rwaClassOpen(void)
{
    classesClosing = FALSE;
    creatingRoot = TRUE;
    if (RwaFreeListCreate(sizeof(RwaClass), 8, 8, 0, &classFreeList, rwMEMHINTDUR_GLOBAL | rwaID_CLASS)) {
        if (RwaFreeListCreate(sizeof(RwaAttributeSet), 8, 8, 0, &attributesFreeList, rwMEMHINTDUR_GLOBAL | rwaID_CLASS)) {
            if (RwaFreeListCreate(sizeof(RwLinkList), 8, 8, 0, &pinsFreeList, rwMEMHINTDUR_GLOBAL | rwaID_CLASS)) {
                classesOpen = TRUE;
                _rwaRootClass = RwaClassCreate(NULL, 0, &rootClass, NULL, NULL, rwMEMHINTDUR_GLOBAL | rwaID_CLASS);
                if (_rwaRootClass) {
                    RwaClassSetID(_rwaRootClass, &rootClassUUID, NULL);
                    _rwaRootClass->objectsPerBlock = 1;
                    creatingRoot = FALSE;
                    return TRUE;
                }
                RwaFreeListDestroy(&pinsFreeList);
            }
            RwaFreeListDestroy(&attributesFreeList);
        }
        RwaFreeListDestroy(&classFreeList);
    }
    classesOpen = FALSE;
    creatingRoot = FALSE;
    return FALSE;
}

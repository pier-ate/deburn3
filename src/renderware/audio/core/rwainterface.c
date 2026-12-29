/*
 * RenderWare Audio, core: interfaces and their implementations by classes.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <string.h>

#include "renderware/audio/rwacore.h"

// GLOBAL: 0x0041C190
static RwaFreeList interfaceFreeList = {0};
// GLOBAL: 0x0041C1B4
static RwLinkList interfaceList = {0};
// GLOBAL: 0x0041C1BC
static RwBool interfacesOpen = 0;

// FUNCTION: 0x001FD2C0
RwBool _rwaInterfaceModuleOpen(void)
{
    rwLinkListInitialize(&interfaceList);
    if (RwaFreeListCreate(sizeof(RwaInterface), 16, 8, 0, &interfaceFreeList, rwMEMHINTDUR_GLOBAL | rwaID_INTERFACE)) {
        interfacesOpen = TRUE;
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: 0x001FD300
RwBool _rwaInterfaceOpenAll(const RwaOpenFn *functions, RwUInt32 num)
{
    RwUInt32 i;

    for (i = 0; i < num; i++) {
        if (!functions[i]()) {
            return FALSE;
        }
    }
    return TRUE;
}

/* Its body (RwaUniqueIDSetUUID, RwaUniqueIDSetName, return object) equals RwaWaveDictSetID in rwawavedict.c, and the linker kept that one. It is
   not written out here: which of two equal copies our linker keeps depends on the other files in the link. */
// EXTERN: 0x001F64C0
RwaUniqueID *RwaInterfaceSetID(RwaUniqueID *object, const RwUUID *uuid, RwChar *name);

// FUNCTION: 0x001FD330
RwBool RwaImplementationRelease(RwaImplementation *implementation)
{
    if (implementation->refCount > 0) {
        implementation->refCount--;
        return FALSE;
    }
    rwLinkListRemoveLLLink(&implementation->link);
    if (!(implementation->flags & 1)) {
        RwaFree(implementation);
    }
    return TRUE;
}

// FUNCTION: 0x001FD370
RwaInterface *RwaInterfaceIsSupported(RwaInterface *interfaceDef, const RwaClass *cls, RwBool unused)
{
    const RwaAttributeSet *attributes = cls->attributes;
    RwBool                 supported = TRUE;
    RwBool                 found;
    RwUInt32               i, j, num, numClass;

    num = interfaceDef->numSet;
    numClass = cls->attributes->numSet;
    for (i = 0; i < num; i++) {
        found = FALSE;
        for (j = 0; j < numClass; j++) {
            if (RwaUUIDCompare(attributes->setTable[j].id.uuid, interfaceDef->setTable[i].id.uuid) == 0) {
                found = TRUE;
                break;
            }
        }
        if (!found) {
            supported = FALSE;
        }
    }
    num = interfaceDef->numGet;
    numClass = cls->attributes->numGet;
    for (i = 0; i < num; i++) {
        found = FALSE;
        for (j = 0; j < numClass; j++) {
            if (RwaUUIDCompare(attributes->getTable[j].id.uuid, interfaceDef->getTable[i].id.uuid) == 0) {
                found = TRUE;
                break;
            }
        }
        if (!found) {
            supported = FALSE;
        }
    }
    return supported ? interfaceDef : NULL;
}

/* With both tables given they are used in place (their types are resolved there) and stay the caller's. Without, an empty block for both is
   allocated, but numSet and numGet are not noted; every caller gives both tables. */
// FUNCTION: 0x001FD480
RwaInterface *RwaInterfaceSetAttributes(RwaInterface *interfaceDef, RwaInterfaceAttribute *setTable, RwUInt32 numSet,
                                        RwaInterfaceAttribute *getTable, RwUInt32 numGet)
{
    RwUInt32 i;
    RwUInt32 size;

    if (interfaceDef->setTable && interfaceDef->getTable) {
        if (!(interfaceDef->flags & rwaINTERFACEFLAGSTATICTABLES)) {
            RwaFree(interfaceDef->setTable);
        }
        interfaceDef->setTable = NULL;
        interfaceDef->getTable = NULL;
    }
    if (setTable && getTable) {
        for (i = 0; i < numSet; i++) {
            setTable[i].id.flags = 0;
            if (!RwaTypeResolve(&setTable[i].type)) {
                return NULL;
            }
        }
        for (i = 0; i < numGet; i++) {
            getTable[i].id.flags = 0;
            if (!RwaTypeResolve(&getTable[i].type)) {
                return NULL;
            }
        }
        interfaceDef->setTable = setTable;
        interfaceDef->getTable = getTable;
        interfaceDef->numSet = (RwUInt16)numSet;
        interfaceDef->numGet = (RwUInt16)numGet;
        interfaceDef->flags |= rwaINTERFACEFLAGSTATICTABLES;
        return interfaceDef;
    }
    size = (numGet + numSet) * sizeof(RwaInterfaceAttribute);
    interfaceDef->setTable = (RwaInterfaceAttribute *)RwaMalloc(size, rwMEMHINTDUR_EVENT | rwaID_INTERFACE);
    if (!interfaceDef->setTable) {
        return NULL;
    }
    interfaceDef->getTable = &interfaceDef->setTable[numSet];
    memset(interfaceDef->setTable, 0, size);
    interfaceDef->flags &= ~rwaINTERFACEFLAGSTATICTABLES;
    return interfaceDef;
}

// FUNCTION: 0x001FD5A0
RwaInterface *RwaInterfaceCreate(RwaInterface *inPlace)
{
    RwaInterface *interfaceDef = inPlace;

    if (!interfaceDef) {
        interfaceDef = (RwaInterface *)RwaFreeListAlloc(&interfaceFreeList, rwMEMHINTDUR_EVENT | rwaID_INTERFACE);
    }
    if (interfaceDef) {
        if (inPlace) {
            interfaceDef->flags = rwaINTERFACEFLAGSTATIC;
        } else {
            interfaceDef->flags = 0;
        }
        interfaceDef->numSet = 0;
        interfaceDef->numGet = 0;
        interfaceDef->setTable = NULL;
        interfaceDef->getTable = NULL;
        interfaceDef->destroy = NULL;
        RwaUniqueIDInitialize(&interfaceDef->id);
        rwLLLinkInitialize(&interfaceDef->link);
        rwLinkListAddLLLink(&interfaceList, &interfaceDef->link);
        return interfaceDef;
    }
    return NULL;
}

// FUNCTION: 0x001FD620
RwBool RwaInterfaceDestroy(RwaInterface *interfaceDef)
{
    RwUInt32 i, n;

    if (interfaceDef->destroy) {
        interfaceDef->destroy(interfaceDef);
    }
    RwaUniqueIDDeinitialize(&interfaceDef->id);
    n = interfaceDef->numSet;
    for (i = 0; i < n; i++) {
        RwaUniqueIDDeinitialize(&interfaceDef->setTable[i].id);
    }
    n = interfaceDef->numGet;
    for (i = 0; i < n; i++) {
        RwaUniqueIDDeinitialize(&interfaceDef->getTable[i].id);
    }
    if (!(interfaceDef->flags & rwaINTERFACEFLAGSTATICTABLES)) {
        RwaFree(interfaceDef->setTable);
    }
    rwLinkListRemoveLLLink(&interfaceDef->link);
    if (!(interfaceDef->flags & rwaINTERFACEFLAGSTATIC)) {
        RwaFreeListFree(&interfaceFreeList, interfaceDef);
    }
    return TRUE;
}

// FUNCTION: 0x001FD6C0
RwaInterface *RwaInterfaceFind(const RwUUID *uuid)
{
    RwLLLink *cur;

    if (!uuid) {
        return NULL;
    }
    cur = rwLinkListGetFirstLLLink(&interfaceList);
    while (cur != rwLinkListGetTerminator(&interfaceList)) {
        RwaInterface *interfaceDef = rwLLLinkGetData(cur, RwaInterface, link);

        if (RwaUUIDCompare(interfaceDef->id.uuid, uuid) == 0) {
            return interfaceDef;
        }
        cur = rwLLLinkGetNext(cur);
    }
    return NULL;
}

// FUNCTION: 0x001FD710
void _rwaInterfaceModuleClose(void)
{
    while (!rwLinkListEmpty(&interfaceList)) {
        RwaInterfaceDestroy(rwLLLinkGetData(rwLinkListGetFirstLLLink(&interfaceList), RwaInterface, link));
    }
    rwLinkListInitialize(&interfaceList);
    RwaFreeListDestroy(&interfaceFreeList);
    interfacesOpen = FALSE;
}

// FUNCTION: 0x001FD770
RwaImplementation *RwaImplementationCreate(RwaInterface *interfaceDef, RwaClass *cls, RwaMallocFn mallocFn, RwUInt32 hint)
{
    RwaAttributeSet   *attributes = cls->attributes;
    RwaImplementation *implementation;
    RwLLLink          *cur;
    RwUInt16           i, j, n, num;
    size_t             size;

    cur = rwLinkListGetFirstLLLink(&attributes->implementations);
    while (cur != rwLinkListGetTerminator(&attributes->implementations)) {
        implementation = rwLLLinkGetData(cur, RwaImplementation, link);
        if (implementation->interfaceDef == interfaceDef) {
            implementation->refCount++;
            return implementation;
        }
        cur = rwLLLinkGetNext(cur);
    }
    if (!RwaInterfaceIsSupported(interfaceDef, cls, TRUE)) {
        return NULL;
    }
    size = sizeof(RwaImplementation) + (interfaceDef->numGet + interfaceDef->numSet) * sizeof(RwaSlot);
    if (mallocFn) {
        implementation = (RwaImplementation *)mallocFn(size, hint);
        if (implementation) {
            implementation->flags = 1;
        }
    } else {
        implementation = (RwaImplementation *)RwaMalloc(size, rwMEMHINTDUR_EVENT | rwaID_INTERFACE);
        if (implementation) {
            implementation->flags = 0;
        }
    }
    if (!implementation) {
        return NULL;
    }
    implementation->setSlots = (RwaSlot *)(implementation + 1);
    implementation->getSlots = &implementation->setSlots[interfaceDef->numSet];
    implementation->interfaceDef = interfaceDef;
    implementation->refCount = 0;
    num = interfaceDef->numSet;
    n = cls->attributes->numSet;
    for (i = 0; i < num; i++) {
        for (j = 0; j < n; j++) {
            if (RwaUUIDCompare(attributes->setTable[j].id.uuid, interfaceDef->setTable[i].id.uuid) == 0) {
                implementation->setSlots[i].index = j;
                implementation->setSlots[i].function = attributes->setTable[j].function;
            }
        }
    }
    n = cls->attributes->numGet;
    num = interfaceDef->numGet;
    for (i = 0; i < num; i++) {
        for (j = 0; j < n; j++) {
            if (RwaUUIDCompare(attributes->getTable[j].id.uuid, interfaceDef->getTable[i].id.uuid) == 0) {
                implementation->getSlots[i].index = j;
                implementation->getSlots[i].function = attributes->getTable[j].function;
            }
        }
    }
    rwLinkListAddLLLink(&attributes->implementations, &implementation->link);
    return implementation;
}

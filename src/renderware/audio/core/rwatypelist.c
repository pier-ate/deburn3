/*
 * RenderWare Audio, core: the list of types.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses. Whether these seven functions are
 * one object cannot be told: they have no data.
 */
#include "renderware/audio/rwaobject.h"

// FUNCTION: 0x001FFFE0
void _rwaTypeInfoFree(RwaTypeInfo *type)
{
    rwLinkListRemoveLLLink(&type->link);
    RwaUniqueIDDeinitialize(&type->id);
    RwaFree(type);
}

// FUNCTION: 0x00200010
void _rwaTypeListInitialize(RwaTypeList *list)
{
    list->count = 0;
    rwLinkListInitialize(&list->list);
}

// FUNCTION: 0x00200030
RwaTypeList *_rwaTypeListAdd(RwaTypeList *list, RwaTypeInfo *type)
{
    rwLLLinkInitialize(&type->link);
    rwLinkListAddLLLink(&list->list, &type->link);
    list->count++;
    return list;
}

// FUNCTION: 0x00200070
RwaTypeList *_rwaTypeListRemove(RwaTypeList *list, RwaTypeInfo *type)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&list->list);

    /* the search has no effect */
    while (cur != rwLinkListGetTerminator(&list->list)) {
        if (rwLLLinkGetData(cur, RwaTypeInfo, link) == type) {
            break;
        }
        cur = rwLLLinkGetNext(cur);
    }
    list->count--;
    rwLinkListRemoveLLLink(&type->link);
    return list;
}

// FUNCTION: 0x002000B0
RwaTypeInfo *_rwaTypeListFindUUID(RwaTypeList *list, const RwUUID *uuid)
{
    RwLLLink    *cur = rwLinkListGetFirstLLLink(&list->list);
    RwaTypeInfo *type = rwLLLinkGetData(cur, RwaTypeInfo, link);

    while (RwaUUIDCompare(type->id.uuid, uuid) != 0) {
        cur = rwLLLinkGetNext(cur);
        if (cur == rwLinkListGetTerminator(&list->list)) {
            return NULL;
        }
        type = rwLLLinkGetData(cur, RwaTypeInfo, link);
    }
    return type;
}

// FUNCTION: 0x00200100
RwaTypeInfo *_rwaTypeListFindBase(RwaTypeList *list, const RwaTypeInfo *base)
{
    RwLLLink    *cur = rwLinkListGetFirstLLLink(&list->list);
    RwaTypeInfo *type = rwLLLinkGetData(cur, RwaTypeInfo, link);

    while (type->base != base) {
        cur = rwLLLinkGetNext(cur);
        if (cur == rwLinkListGetTerminator(&list->list)) {
            return NULL;
        }
        type = rwLLLinkGetData(cur, RwaTypeInfo, link);
    }
    return type;
}

// FUNCTION: 0x00200130
RwaTypeInfo *_rwaTypeListGet(RwaTypeList *list, RwInt32 index)
{
    RwaTypeInfo *type;
    RwLLLink    *cur;
    RwInt32      i;

    if (index > list->count || list->count == 0) {
        return NULL;
    }
    cur = rwLinkListGetFirstLLLink(&list->list);
    type = rwLLLinkGetData(cur, RwaTypeInfo, link);
    for (i = 0; i < index; i++) {
        cur = rwLLLinkGetNext(cur);
        if (cur == rwLinkListGetTerminator(&list->list)) {
            return NULL;
        }
        type = rwLLLinkGetData(cur, RwaTypeInfo, link);
    }
    return type;
}

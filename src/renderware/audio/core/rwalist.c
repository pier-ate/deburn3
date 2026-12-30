/*
 * RenderWare Audio, core: lists of pointers.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwabase.h"

/* the nodes were meant to come from here; RwaListAdd takes them from RwaMalloc instead */
// GLOBAL: 0x007640E0
RwaFreeList _rwaListNodeFreeList;
// GLOBAL: 0x0041C52C
static RwBool listOpen = 0;

// FUNCTION: 0x001FE090
RwBool _rwaListOpen(void)
{
    if (RwaFreeListCreate(sizeof(RwaListNode), 32, 0, 0, &_rwaListNodeFreeList, rwMEMHINTDUR_GLOBAL | rwaID_LIST)) {
        listOpen = TRUE;
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: 0x001FE0C0
void _rwaListClose(void)
{
    RwaFreeListDestroy(&_rwaListNodeFreeList);
    listOpen = FALSE;
}

// FUNCTION: 0x001FE0E0
RwaListNode *RwaListAdd(RwaList *list, void *data)
{
    RwaListNode *node = (RwaListNode *)RwaMalloc(sizeof(RwaListNode), rwMEMHINTDUR_EVENT | rwaID_LIST);

    if (!node) {
        return NULL;
    }
    node->data = data;
    RwaListAppendNode(list, node);
    return node;
}

// FUNCTION: 0x001FE110
RwInt32 RwaListFind(const RwaList *list, const void *data)
{
    RwaListNode *cur;
    RwInt32      index = 0;

    for (cur = list->first; cur != RwaListGetTerminator(list); cur = cur->next) {
        if (cur->data == data) {
            return index;
        }
        index++;
    }
    return -1;
}

/* NULL behind the end. Index 0 of an empty list gives the word that stands behind the list: a list for this function and for RwaListRemove
   needs a whole RwaListNode with data NULL as its head. The only one they are used on, the waves of a dictionary, has that. */
// FUNCTION: 0x001FE140
void *RwaListGet(const RwaList *list, RwInt32 index)
{
    RwaListNode *cur = list->first;
    RwInt32      i = 0;

    while (i != index) {
        cur = cur->next;
        i++;
        if (cur == RwaListGetTerminator(list)) {
            return NULL;
        }
    }
    return cur ? cur->data : NULL;
}

/* takes node out of the list and frees it; the search in front of that has no effect */
#define RwaListRemoveNode(list, node)                                   \
    do {                                                                \
        RwaListNode *_cur = (list)->first;                              \
                                                                        \
        while (_cur != (node) && _cur != RwaListGetTerminator(list)) {  \
            _cur = _cur->next;                                          \
        }                                                               \
        RwaListUnlinkNode(node);                                        \
        RwaFree(node);                                                  \
    } while (0)

// FUNCTION: 0x001FE170
void RwaListDestroy(RwaList *list)
{
    RwaListNode *node;

    while ((node = list->first) != RwaListGetTerminator(list)) {
        RwaListRemoveNode(list, node);
    }
}

// FUNCTION: 0x001FE1C0
RwInt32 RwaListGetCount(const RwaList *list)
{
    RwaListNode *cur;
    RwInt32      count = 0;

    for (cur = list->first; cur != RwaListGetTerminator(list); cur = cur->next) {
        count++;
    }
    return count;
}

// FUNCTION: 0x001FE1E0
RwInt32 RwaLinkListCount(const RwLinkList *list, RwaLinkCallBack callBack, void *data)
{
    RwInt32   count = 0;
    RwLLLink *cur = rwLinkListGetFirstLLLink(list);

    while (cur != rwLinkListGetTerminator(list)) {
        if (callBack) {
            if (callBack(cur, data)) {
                count++;
            }
        } else {
            count++;
        }
        cur = rwLLLinkGetNext(cur);
    }
    return count;
}

/* NULL if data is not in the list. It compares before it tests for the end: see RwaListGet */
// FUNCTION: 0x001FE220
RwaList *RwaListRemove(RwaList *list, void *data)
{
    RwaListNode *node = list->first;

    while (data != node->data) {
        if (node == RwaListGetTerminator(list)) {
            return NULL;
        }
        node = node->next;
    }
    RwaListRemoveNode(list, node);
    return list;
}

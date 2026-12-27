/*
 * RenderWare Audio, core: dictionaries of waves. Reading them from files is in rwawavedictread.c.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwacore.h"
#include "renderware/audio/rwawave.h"

/* the UUID of the default dictionary */
// GLOBAL: 0x0036DB48
const RwUUID rwaUUIDDefaultWaveDict = {0x81271D58, 0xC9D7, 0x43A9, {0x91, 0x17, 0x75, 0x87, 0x57, 0xC3, 0x1E, 0x04}};

// GLOBAL: 0x0041B484
static RwaWaveDict defaultDict = {0};
// GLOBAL: 0x0041B4B4
static void *readBuffer = 0;
// GLOBAL: 0x0041B4B8
static RwBool readBufferOwned = 0;
// GLOBAL: 0x0041B4BC
static RwBool waveDictsOpen = 0;
// GLOBAL: 0x0041B4C0
static RwBool waveDictsClosing = 0;
// GLOBAL: 0x0041B4C4
static RwaWaveDict *firstDict = 0;
// GLOBAL: 0x0041B4C8
static RwaWaveDict *currentDict = 0;

// GLOBAL: 0x00764140
RwaFreeList _rwaWaveDictFreeList;
// GLOBAL: 0x00764168
RwLinkList _rwaWaveDictList;

// GLOBAL: 0x003C114C
RwUInt32 _rwaWaveDictMaxChunkSize = 0x10000;

// FUNCTION: 0x001F63F0
RwaWaveDict *RwaWaveDictCreate(RwaWaveDict *dict)
{
    if (dict) {
        dict->flags = rwaWAVEDICTFLAGUSERMEMORY;
    } else {
        dict = (RwaWaveDict *)RwaFreeListAlloc(&_rwaWaveDictFreeList, rwMEMHINTDUR_EVENT | rwaID_WAVEDICT);
        if (!dict) {
            return NULL;
        }
        dict->flags = rwaWAVEDICTFLAGFREELIST;
    }
    RwaUniqueIDInitialize(&dict->id);
    rwLLLinkInitialize(&dict->link);
    rwLinkListAddLLLink(&_rwaWaveDictList, &dict->link);
    dict->waves.next = &dict->waves;
    dict->waves.prev = &dict->waves;
    dict->waves.data = NULL;
    dict->memory = NULL;
    dict->waveBlock = NULL;
    dict->waveBlockSize = 0;
    dict->readFlags = 0;
    return dict;
}

// FUNCTION: 0x001F6470
RwaWaveDict *_rwaWaveDictGetByIndex(RwUInt32 index)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&_rwaWaveDictList);
    RwUInt32  i = 0;

    while (cur != rwLinkListGetTerminator(&_rwaWaveDictList)) {
        RwaWaveDict *dict = rwLLLinkGetData(cur, RwaWaveDict, link);

        if (i == index) {
            return dict;
        }
        cur = rwLLLinkGetNext(cur);
        i++;
    }
    return NULL;
}

// FUNCTION: 0x001F64A0
RwUInt32 _rwaWaveDictGetCount(void)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&_rwaWaveDictList);
    RwUInt32  count = 0;

    while (cur != rwLinkListGetTerminator(&_rwaWaveDictList)) {
        cur = rwLLLinkGetNext(cur);
        count++;
    }
    return count;
}

// FUNCTION: 0x001F64C0
RwaWaveDict *RwaWaveDictSetID(RwaWaveDict *dict, const RwUUID *uuid, RwChar *name)
{
    RwaUniqueIDSetUUID(&dict->id, uuid);
    RwaUniqueIDSetName(&dict->id, name);
    return dict;
}

// FUNCTION: 0x001F64F0
void RwaWaveDictForAllWaves(RwaWaveDict *dict, RwaWaveCallBack callBack, void *data)
{
    RwaListNode *node = dict->waves.next;

    while (node != &dict->waves) {
        RwaWave *wave = (RwaWave *)node->data;

        node = node->next;
        if (!callBack(wave, data)) {
            break;
        }
    }
}

// FUNCTION: 0x001F6530
RwaWaveDict *RwaWaveDictFindWave(RwaWaveDict *dict, const RwaWave *wave)
{
    return RwaListFind(RwaWaveDictGetWaveList(dict), (void *)wave) != -1 ? dict : NULL;
}

// FUNCTION: 0x001F6550
RwaWaveClass *_rwaWaveClassIsUsed(RwaWaveClass *waveClass, RwBool unused)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&_rwaWaveDictList);

    while (cur != rwLinkListGetTerminator(&_rwaWaveDictList)) {
        RwaWaveDict *dict = rwLLLinkGetData(cur, RwaWaveDict, link);
        RwaListNode *node = dict->waves.next;

        while (node != &dict->waves) {
            if (((RwaWave *)node->data)->waveClass == waveClass) {
                return waveClass;
            }
            node = node->next;
        }
        cur = rwLLLinkGetNext(cur);
    }
    return NULL;
}

// FUNCTION: 0x001F6590
RwaWave *RwaWaveDictGetWave(RwaWaveDict *dict, RwInt32 index)
{
    return (RwaWave *)RwaListGet(RwaWaveDictGetWaveList(dict), index);
}

// FUNCTION: 0x001F65A0
RwInt32 RwaWaveDictGetNumWaves(const RwaWaveDict *dict)
{
    return RwaListGetCount(RwaWaveDictGetWaveList(dict));
}

// FUNCTION: 0x001F65B0
RwaWaveDict *RwaWaveDictAddWave(RwaWaveDict *dict, RwaWave *wave)
{
    if (RwaWaveDictFindWave(dict, wave)) {
        return dict;
    }
    return RwaListAdd(RwaWaveDictGetWaveList(dict), wave) ? dict : NULL;
}

// FUNCTION: 0x001F65F0
RwaWaveDict *_rwaWaveDictGetCurrent(void)
{
    return currentDict;
}

// FUNCTION: 0x001F6600
void _rwaWaveDictRemoveWave(RwaWave *wave)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&_rwaWaveDictList);

    while (cur != rwLinkListGetTerminator(&_rwaWaveDictList)) {
        RwaListRemove(RwaWaveDictGetWaveList(rwLLLinkGetData(cur, RwaWaveDict, link)), wave);
        cur = rwLLLinkGetNext(cur);
    }
}

// FUNCTION: 0x001F6630
static void WaveDictFree(RwaWaveDict *dict)
{
    RwaUniqueIDDeinitialize(&dict->id);
    if (dict->flags & rwaWAVEDICTFLAGFREELIST) {
        RwaFreeListFree(&_rwaWaveDictFreeList, dict);
    } else if (!(dict->flags & rwaWAVEDICTFLAGUSERMEMORY)) {
        RwaFree(dict);
    }
}

// FUNCTION: 0x001F6660
void _rwaWaveDictFreeReadBuffer(void)
{
    RwaFreeAligned(readBuffer);
    readBuffer = NULL;
    _rwaWaveDictMaxChunkSize = 0;
}

// FUNCTION: 0x001F6680
RwBool _rwaWaveDictOpen(void)
{
    rwLinkListInitialize(&_rwaWaveDictList);
    waveDictsOpen = TRUE;
    if (RwaFreeListCreate(sizeof(RwaWaveDict), 8, 8, 0, &_rwaWaveDictFreeList, rwMEMHINTDUR_GLOBAL | rwaID_WAVEDICT)) {
        firstDict = currentDict = RwaWaveDictCreate(&defaultDict);
        if (firstDict) {
            RwaWaveDictSetID(firstDict, &rwaUUIDDefaultWaveDict, "");
            return TRUE;
        }
        RwaFreeListDestroy(&_rwaWaveDictFreeList);
    }
    firstDict = NULL;
    currentDict = NULL;
    waveDictsOpen = FALSE;
    return FALSE;
}

// FUNCTION: 0x001F6720
void RwaWaveDictDestroy(RwaWaveDict *dict)
{
    RwaListNode *node;

    rwLinkListRemoveLLLink(&dict->link);
    if (dict == currentDict) {
        currentDict = firstDict;
    }
    if ((dict->flags & rwaWAVEDICTFLAGREADING) && (dict->waveBlock || (dict->readFlags & 1))) {
        _rwaWaveDictFreeData(dict);
    }
    if (dict->flags & rwaWAVEDICTFLAGUSERBLOCK) {
        return;
    }
    if (dict->flags & rwaWAVEDICTFLAGONEBLOCK) {
        RwaFreeAligned(dict->memory);
        return;
    }
    node = dict->waves.next;
    while (node != &dict->waves) {
        RwLLLink *cur = rwLinkListGetFirstLLLink(&_rwaWaveDictList);
        RwaWave  *wave = (RwaWave *)node->data;

        if (cur == rwLinkListGetTerminator(&_rwaWaveDictList)) {
            /* the last dictionary: its waves are destroyed here and again below */
            RwaWaveDestroy(wave);
        }
        while (cur != rwLinkListGetTerminator(&_rwaWaveDictList)) {
            if (RwaWaveDictFindWave(rwLLLinkGetData(cur, RwaWaveDict, link), wave)) {
                goto used;
            }
            cur = rwLLLinkGetNext(cur);
        }
        RwaWaveDestroy(wave);
used:
        node = node->next;
    }
    RwaListDestroy(RwaWaveDictGetWaveList(dict));
    WaveDictFree(dict);
}

// FUNCTION: 0x001F6800
void _rwaWaveDictClose(void)
{
    waveDictsClosing = TRUE;
    while (!rwLinkListEmpty(&_rwaWaveDictList)) {
        RwaWaveDictDestroy(rwLLLinkGetData(rwLinkListGetFirstLLLink(&_rwaWaveDictList), RwaWaveDict, link));
    }
    RwaFreeListDestroy(&_rwaWaveDictFreeList);
    rwLinkListInitialize(&_rwaWaveDictList);
    if (readBuffer && readBufferOwned == TRUE) {
        _rwaWaveDictFreeReadBuffer();
        readBufferOwned = FALSE;
    }
    firstDict = NULL;
    currentDict = NULL;
    waveDictsOpen = FALSE;
    waveDictsClosing = FALSE;
}

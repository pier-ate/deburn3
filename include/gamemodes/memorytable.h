// CB3MemoryManagerXBox: the class of the one memory manager g_memoryManager (0x3F9CC0, vtable 0x3AAE48; src/gamemodes/memorytable.cpp),
// which gives out the game's big blocks of memory (game/statustable.h). Include it only in .cpp files, not in other headers.
#ifndef GAMEMODES_MEMORYTABLE_H
#define GAMEMODES_MEMORYTABLE_H

#include "game/statustable.h"
#include "game/locks.h"

// It adds six locks (types 4 and 0x1D-0x20) and three physical buffers to CB3MemoryManager.
struct CB3MemoryManagerXBox : CB3MemoryManager
{
    virtual void Construct();                         // slot 0, 0x22F60: allocates the buffers, lays out the table
    virtual void Destruct();                         // slot 1, 0x237D0: frees the buffers
    virtual void Update();                      // slot 2, 0x23800
    virtual int  AcquireBlock(int type, int index);  // slot 3, 0x23870
    virtual void ReleaseBlock(int type, int index);  // slot 4, 0x239E0
    virtual int  GetBlockSize(int type);            // slot 6, 0x23B00
    // slot 5, 0x23AB0: the address of the props' block (MEMBLOCK_SHARED_CAR_DATA) without taking it; no caller is known. The base
    // declares `void QueryBlock()`, so this must stay non-virtual: an override with other parameters would add a slot.
    int GetOwnerValue(int type, int index);

    CLock m_fontTextures;                             // +0x98C type 0x1D
    CLock m_environment[2];                           // +0x99C type 4, modes 1 and 2
    CLock m_soundVoices;                             // +0x9BC
    CLock m_musicBuffer;                             // +0x9CC
    CLock m_streamPool;                             // +0x9DC
    void *m_buffers[3];                         // +0x9EC XPhysicalAlloc'd by slot 0 (0x22F60)
};
typedef char CheckSize_CB3MemoryManagerXBox[sizeof(CB3MemoryManagerXBox) == 0x9F8 ? 1 : -1];

extern CB3MemoryManagerXBox g_memoryManager;             // 0x003F9CC0 (defined in gamemodes/memorytable.cpp)

#endif

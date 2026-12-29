// CMemoryBlock: the record of one block of memory in g_memoryManager (game/memorymanager.h). Nothing here locks against another thread: a block is
// taken, used for a whole stage of the game, and given back.
#ifndef GAME_MEMORYBLOCK_H
#define GAME_MEMORYBLOCK_H

struct CMemoryBlock
{
    int busy;                           // +0x0 0 free, -1 taken, > 0 frames until it is free (CB3MemoryManager::Update counts down)
    int mode;                          // +0x4 MEMMODE_ (game/memorymanager.h): the user it is kept for, -1 = anyone
    int size;                           // +0x8 bytes at `address`
    int address;                          // +0xC the buffer's address

    int TryAcquire(int id);             // 0x00018BB0 (this=ECX, id=EDX): takes the block for the user `id`; its address, or 0 if it can't be had now
};

#endif

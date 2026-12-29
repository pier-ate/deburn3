// CLock: the record of one block of memory in g_memoryManager (game/statustable.h). Nothing here locks against another thread: a block is
// taken, used for a whole stage of the game, and given back. Also two functions of saving that lie in the same file, game/locks.cpp.
#ifndef GAME_LOCKS_H
#define GAME_LOCKS_H

struct CLock
{
    int busy;                           // +0x0 0 free, -1 taken, > 0 frames until it is free (CB3MemoryManager::Update counts down)
    int owner;                          // +0x4 -1 = anyone, else the table mode that may take it
    int size;                           // +0x8 bytes at value
    int value;                          // +0xC the buffer's address

    int TryAcquire(int id);             // 0x00018BB0 (this=ECX, id=EDX)
};

void SwitchSaveFlow();                  // 0x00018B30: saves again, after formatting
void NotifyMenuFlow(int a, int b);      // 0x00018B90 (a=EDX, b on the stack): a SAVEEVENT_ value for the menus

#endif

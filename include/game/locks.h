// Status locks (game/locks.cpp, 0x18B30-0x19460): one entry of the shared buffer table g_statusTable (game/statustable.h).
#ifndef GAME_LOCKS_H
#define GAME_LOCKS_H

struct CLock
{
    int busy;                           // +0x0 0 free, -1 taken, > 0 frames until it is free (CStatusTable::Update counts down)
    int owner;                          // +0x4 -1 = anyone, else the table mode that may take it
    int size;                           // +0x8 bytes at value (p8x: was `pad`)
    int value;                          // +0xC the buffer's address

    int TryAcquire(int id);             // 0x00018BB0 (this=ECX, id=EDX)
};

void SwitchSaveFlow();                  // 0x00018B30
void NotifyMenuFlow(int a, int b);      // 0x00018B90 (a=EDX, b on the stack)

#endif

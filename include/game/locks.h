// Status locks (game/locks.cpp, 0x18B30-0x19460). A CLock is the 16-byte view of a status record
// that starts at the record's `state` word (CStatusRec + 4 in include/game/statustable.h, whose
// records are shifted by one word): busy, owner, (pad), value. Placeholder names.
#ifndef GAME_LOCKS_H
#define GAME_LOCKS_H

struct CLock
{
    int busy;                           // +0x0 (CStatusRec::state)
    int owner;                          // +0x4 -1 = anyone
    int pad;
    int value;                          // +0xC

    int TryAcquire(int id);             // 0x00018BB0 (this=ECX, id=EDX)
};

extern CLock g_snapBufferLock;          // 0x003F9D24 (score.cpp CSnapshotBuffer::Prepare)

void SwitchSaveFlow();                  // 0x00018B30
void NotifyMenuFlow(int a, int b);      // 0x00018B90 (a=EDX, b on the stack)

#endif

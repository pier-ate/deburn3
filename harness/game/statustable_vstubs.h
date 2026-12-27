// Stand-ins for the CB3MemoryManager virtual slots that no decompiled TU defines (needed for the
// vtable). Define STATUSTABLE_STUB_LOCKS when game/locks.cpp (Update, TryLock) isn't linked.
#ifndef HARNESS_GAME_STATUSTABLE_VSTUBS_H
#define HARNESS_GAME_STATUSTABLE_VSTUBS_H

#include "game/statustable.h"

void CB3MemoryManager::V00() {}
void CB3MemoryManager::V01() {}
void CB3MemoryManager::V05() {}
#ifdef STATUSTABLE_STUB_LOCKS
void CB3MemoryManager::Update() { m_modeHold = 0; }
int  CB3MemoryManager::TryLock(int type, int index) { return type + index; }
#endif

#endif

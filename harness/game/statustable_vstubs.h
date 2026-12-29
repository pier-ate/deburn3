// Stand-ins for the CB3MemoryManager virtual slots that no decompiled TU defines (needed for the
// vtable). Define STATUSTABLE_STUB_LOCKS when game/memorymanager.cpp (Update, AcquireBlock) isn't linked.
#ifndef HARNESS_GAME_STATUSTABLE_VSTUBS_H
#define HARNESS_GAME_STATUSTABLE_VSTUBS_H

#include "game/memorymanager.h"

void CB3MemoryManager::Construct() {}
void CB3MemoryManager::Destruct() {}
void CB3MemoryManager::PeekBlock() {}
#ifdef STATUSTABLE_STUB_LOCKS
void CB3MemoryManager::Update() { m_modeHold = 0; }
int  CB3MemoryManager::AcquireBlock(int type, int index) { return type + index; }
#endif

#endif

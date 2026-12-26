// Stand-ins for the CStatusTable virtual slots that no decompiled TU defines (needed for the
// vtable). Define STATUSTABLE_STUB_LOCKS when game/locks.cpp (Update, TryLock) isn't linked.
#ifndef HARNESS_GAME_STATUSTABLE_VSTUBS_H
#define HARNESS_GAME_STATUSTABLE_VSTUBS_H

#include "game/statustable.h"

void CStatusTable::V00() {}
void CStatusTable::V01() {}
void CStatusTable::V05() {}
#ifdef STATUSTABLE_STUB_LOCKS
void CStatusTable::Update() { m_modeHold = 0; }
int  CStatusTable::TryLock(int type, int index) { return type + index; }
#endif

#endif

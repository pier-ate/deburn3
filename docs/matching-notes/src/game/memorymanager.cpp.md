# Matching notes: src/game/memorymanager.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00018BB0 CLock::TryAcquire

k2x: volatile (needed for a match): the lock word is shared with the loader. The whole-program link then takes the
call as a possible write to every escaping object, which ReceiveSnapshot 0x2AEA0 needs (2 -> 0 there).

## 0x00019460 CStatusTable::SetDone

---- game_007.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00019460

## 0x000196F0 CStatusTable::GetValue

---- game_008.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x000196f0

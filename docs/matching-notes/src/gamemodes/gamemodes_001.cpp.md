# Matching notes: src/gamemodes/gamemodes_001.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00022D30 C_vt_003AAE1C::OnMessage

The save flow with its five states (q33x: from core/objdata.cpp, where it had none of them; g_saveFlowStates above holds their offsets).
The other files declare it with a base class, so the names they use are aliases of this object.

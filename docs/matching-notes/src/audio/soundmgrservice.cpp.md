# Matching notes: src/audio/soundmgrservice.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001354A0 HEADER_INLINE

FUNCTION: 0x001354a0 ?Service@CSoundMgr@@
The engine update 0x1CA530 takes this in EAX and copies it to EDI; its stand-in
(harness/audio/soundmgrservice.engine.cpp) only gets that once its own callees have the original
conventions (voice update this=EAX, player update this=EDI; esc83).

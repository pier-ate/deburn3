// Out-of-line copy of CSoundMgr::Service (config/tu_split.csv tu 391, 0x1354A0-0x1354E0).
//
// Service is a header inline: 0x135500 (the next TU) and the game loop (0x16E40, 0x170B0, 0x71000)
// inline it, and only 0x169D5 calls this copy. A header inline's copy goes at the start of the
// first module that uses it, so this "TU" is the head of the module whose own code starts at
// 0x135500 (audio_002 in the CSV).
#include "core/defs.h"
#include "audio/soundmgr.h"

// FUNCTION: 0x001354a0 ?Service@CSoundMgr@@
// The engine update 0x1CA530 takes this in EAX and copies it to EDI; its stand-in
// (harness/audio/audio_001.engine.cpp) only gets that once its own callees have the original
// conventions (voice update this=EAX, player update this=EDI; esc83).
HEADER_INLINE(void CSoundMgr::Service())

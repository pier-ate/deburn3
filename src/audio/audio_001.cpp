// Out-of-line copy of CSoundMgr::Service (config/tu_split.csv tu 391, 0x1354A0-0x1354E0).
//
// Service is a header inline: 0x135500 (the next TU) and the game loop (0x16E40, 0x170B0, 0x71000)
// inline it, and only 0x169D5 calls this copy. A header inline's copy goes at the start of the
// first module that uses it, so this "TU" is the head of the module whose own code starts at
// 0x135500 (audio_002 in the CSV).
#include "core/defs.h"
#include "audio/soundmgr.h"

// FUNCTION: 0x001354a0 ?Service@CSoundMgr@@ (NONMATCHING: the harness pushes this for 0x1CA530; the game passes it in EAX)
// Every other instruction matches. The difference is the stand-in's convention, not this body:
// LTCG gives the engine-update stand-in (harness/audio/audio_001.engine.cpp) `this` on the stack
// or in EBX/EBP, while the real 0x1CA530 takes it in EAX and moves it to EDI. See
// docs/research/wave1-audio-vehicle-camera.md.
HEADER_INLINE(void CSoundMgr::Service())

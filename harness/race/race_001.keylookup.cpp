// race_001 extra (g3): the REAL KeyLookup 0x175570 (src/ai/ai_016.cpp) in place of the pinned stand-ins
// (KeyLookupP / KeyLookup in race_001.standins.cpp). The body never reads its ECX parameter, so a caller linked
// against it does not load one (0x166C30: the game's ECX only happens to hold &idx); a PIN_FUNC'd stand-in makes the
// caller load CX with idx (0 -> 22). Same shape as vehiclemodel.keyacq.cpp (real KeyAcquire).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/ai/ai_016.cpp"

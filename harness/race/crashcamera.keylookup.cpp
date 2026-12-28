// race/crashcamera extra (g3): the REAL WalkLanesToFindPosition 0x175570 (src/ai/aiplanner.cpp) in place of the pinned stand-ins
// (KeyLookupP / WalkLanesToFindPosition in crashcamera.standins.cpp). The body never reads its ECX parameter, so a caller linked
// against it does not load one (0x166C30: the game's ECX only happens to hold &idx); a PIN_FUNC'd stand-in makes the
// caller load CX with idx (0 -> 22). Same shape as vehiclemodel.keyacq.cpp (real UpdateCurrentAILaneSegment).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/ai/aiplanner.cpp"

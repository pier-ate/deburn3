// k1t: the real 0x159060 (SEngineVoiceLevels::PlaceEmitter), one of PlaceVoice's (0x1CA9A0) two callers. The driver used to keep
// PlaceVoice's declared convention by taking its address, but then LTCG no longer lets the function reuse its own
// dead argument slots, as the game does for gainSet ([esp+0x3c]). With both game callers the convention is right without
// the address (10 -> 3, the whole-program link's score).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../../src/audio/engineemitter.cpp"

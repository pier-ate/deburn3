// vehiclemodel extra (esc691): the REAL UpdateCurrentAILaneSegment 0x174960 (src/ai/aiplanner.cpp) in place of
// vehiclemodel.p217.cpp's stand-in, which stored hp / flag / out into a sink (Func_18D790 passes the addresses
// of three locals; the game's body only writes through them: ptrescape ESCAPES-OURS g=T o=K).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/ai/aiplanner.cpp"

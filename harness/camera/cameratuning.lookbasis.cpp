// cameratuning extra (esc691): the REAL LookBasis 0xBFB50 (src/frontend/widgets/carstats.cpp) in place of the
// driver's stand-in, which stored &dir / &up into sinks and called opaque code (V02 0x15F0A0 and Update
// 0x15F270 pass the addresses of their CVec4 locals; the game's body reads them and fills the result:
// ptrescape ESCAPES-OURS g=T o=K). The rest of carstats.cpp is unreferenced; its callees stay unresolved.
// HARNESS-LINK: /FORCE:UNRESOLVED
#define g_k395D78 g_k395D78_visible     // (q37x) the file defines it now; cameratuning.rdata.nogl.cpp has the one whose value the compiler must not see
#include "../../src/frontend/widgets/carstats.cpp"

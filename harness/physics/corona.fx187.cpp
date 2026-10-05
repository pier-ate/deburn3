// Stand-ins for 0x187C70's callees.
#include "physics/corona.h"
#include "render/water.h"
#include "common/conv.h"
#include "common/align.h"
// CVec4::NormaliseLength (0x2C0D0) from its real module.
#include "../../src/gamemodes/gamemodes_016.cpp"
static void (*volatile g_fp187)();
static void *volatile g_escape187;
// 0x40AE0 (ret 4).
void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); ALIGN_NEED(); g_escape187 = m; g_fp187(); }

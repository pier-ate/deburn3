// Stand-ins for 0x187C70's callees.
#include "fx/effectsmanager.h"
#include "render/viewrender.h"
#include "common/conv.h"
#include "common/align.h"
// CVec4::NormaliseLength (0x2C0D0): the original's body as a COMDAT (esc175).
#include "common/normaliselength.h"
static void (*volatile g_fp187)();
static void *volatile g_escape187;
// 0x40AE0 (ret 4).
void __stdcall InvertRigid(CMatrix *m) { CONV_STACK(m); ALIGN_NEED(); g_escape187 = m; g_fp187(); }

// Stand-in for CPartFxEnd::PartAnchor (0x128C30; this=EDX, fromModel=AL, wide + return slot on the stack, ret 8)
// and the out-of-line header inlines 0x11570 / 0x11640 / 0x116E0, and CQuatPos::ToMatrix (0x13E50).
#include "physics/partfx.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#include "common/quatpos_opaque.h"        // esc517: memory-opaque ToMatrix (game 0x13E50 calls COMDAT 0x13D10)

static void (*volatile g_paFp)();
static volatile int g_paSink;
static CVec4 g_paVec;

// esc355: this demanded in EDX by a pinned __fastcall sink (was ECX); ALIGN_NEED as the game's and-esp frame.
static void __fastcall PartAnchorRegs(int a, int b) { g_paSink = a + b; }
void *volatile harness_pin_PartAnchorRegs = (void *)&PartAnchorRegs;
CVec4 CPartFxEnd::PartAnchor(bool wide, unsigned char fromModel)
{
    CONV_STACK(wide);
    ALIGN_NEED();
    g_paSink = fromModel;
    PartAnchorRegs(wide, (int)this);
    g_paFp();
    return g_paVec;
}
// esc466: the return slot comes out in ESI here (game: on the stack, ret 8). Tried without effect: the real body
// (src/physics/physics_002.cpp) instead of this stand-in (slot in EBX, 911 -> 976), a second caller with an
// aligned CVec4 local reached through a data pointer.

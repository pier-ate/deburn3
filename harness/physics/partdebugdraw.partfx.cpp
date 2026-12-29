// Stand-in for SCarPartFx::PartAnchor (0x128C30; this=EDX, fromModel=AL, wide + return slot on the stack, ret 8)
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
#pragma inline_depth(8)
CVec4 SCarPartFx::PartAnchor(bool wide, unsigned char fromModel)
{
    CONV_STACK(wide);
    int idx, other;
    if (wide) {
        other = 7;
        idx = 3;
    } else {
        other = 6;
        idx = 0;
    }
    CVec4 v;
    if (fromModel) {
        CVec4 t = model->inputRest[idx].row[2] * model->partScale[idx];
        v.v = _mm_add_ps(model->inputRest[idx].row[3].v, t.v);
    } else {
        CVec4 t = damage->partInput[idx].row[2] * model->partScale[idx];
        v.v = _mm_add_ps(damage->partInput[idx].row[3].v, t.v);
    }
    float d = model->inputRest[other].row[3].y - model->inputRest[idx].row[3].y;
    v.y += wide ? d * 0.4f : d * 0.5f;
    return v;
}
// w52h: this is the REAL body of src/physics/partdamage.cpp (0x128C30) with CONV_STACK(wide): conv line SAME
// (eax edx + two stack args, ret 8, 0x106 bytes) and DrawOverlay 0x131F60 501 -> 486 (-> 315 with the source's
// inline anchors). Why the older stand-in (call-based, return slot in ESI) and the earlier real-body try (EBX, 976)
// failed: the real body needs `#pragma inline_depth(8)` here, because the `#pragma inline_depth(0)` above this file's
// vec4.cpp include left CVec4::operator* a call inside the body (this=EBX, fromModel on the stack); CONV_STACK(wide)
// then pushes the return slot onto the stack as well. The pinned PartAnchorRegs sink below is no longer used.

// p569: stand-ins for the callees of the harness-visible CPartDyn::Func_12E4D0 (0x12E4D0) outside this batch.
#include "physics/partfx.h"
#include "traffic/c_vt_003b1188.h"
#include "assets/skin.h"
#include "common/conv.h"

static void (*volatile g_p569Fp)();
static volatile int g_p569S;
static volatile float g_p569F;

CVec4 g_partSkinPoints[22];   // 0x005A8120

struct CVehicleTables { char data[0x4F8]; void Init(); };
// 0x157190: this=EAX.
void CVehicleTables::Init()
{
    g_p569S = (int)this;
    g_p569Fp();
}

// 0x156AB0: this=EBX, two stack arguments, ret 8.
bool CSkinData::Skin(CVec4 *out, const CMatrix *bones)
{
    CONV_STACK(out);
    CONV_STACK(bones);
    // esc609: this=EAX here (game EBX). Held across calls `this` gets ESI; with ESI/EDI taken by two held
    // values it is homed in EBX but passed on the stack (esc456/esc498: aligned ancestors), also with an
    // aligned frame of its own. 0x12E4D0's score is 250-251 in every form, so the minimal form stays.
    g_p569S = (int)this;
    g_p569Fp();
    return g_p569S != 0;
}

// 0xFF160: a=EAX, b=ECX, result XMM0.
// AngleBetween: the real header inline (core/anglebetween.h, an out-of-line COMDAT; esc229); ClampedDotR is
// defined by another physics_002 harness file.

// 0x122C20: stdcall, returns dst.
CTrailState *__stdcall CopyTrailState(CTrailState *dst, const CTrailState *src)
{
    CONV_STACK(dst);
    CONV_STACK(src);
    g_p569S = (int)dst;
    g_p569Fp();
    return (CTrailState *)g_p569S;
}

// Callees of SpawnWreckedSparkTrail (0x17FFF0): CRandom::Float (0x48760), CTrailSparkType::AddSpark (0x365D0, stand-in),
// and the out-of-line header inlines TransformPoint (0x13CA0) / CVec4::operator+= (0x13BD0) from app/mathcopies.
#include "core/consts/randomconsts.h"
#include "fx/effectsmanager.h"
#include "render/trails.h"
#include "core/random.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "common/leafclob.h"
#pragma inline_depth(0)
#include "../../src/app/mathcopies.cpp"
#pragma inline_depth()

static void (*volatile g_tpFp)();
static volatile int g_tpSink;
static volatile float g_tpSinkF;
float g_breakerRandScale = (float)g_tpSink;   // 0x0054F46C: dynamic initialiser so it is not folded
// m22p: not escaped (the image never takes its address: 128 fmul, 1 store): 0x183140 6 -> 0, 0x184BE0 6 -> 0.

// 0x48760: this=EAX, result on x87.
extern inline __declspec(noinline) float CRandom::Float()
{
    return (float)Int() * krRandomIntToUnit;
}

// 0x365D0: this, pos, vel and time on the stack, big in AL, height in XMM5, ret 0x10.
void CTrailSparkType::AddSpark(const CVec4 &pos, const CVec4 &vel, float height, float time, bool big)
{
    // esc219: pos/vel are references, so CONV_STACK (the referent's address) pinned nothing: pos went
    // to EDX and the unused `this` was dropped (ret 0xC). CONV_STACK_ASM + a use of this: ret 0x10.
    CONV_STACK_THIS(); CONV_STACK_ASM(pos); CONV_STACK_ASM(vel); CONV_STACK(time);
    g_tpSink = big;
    g_tpSinkF = height;
    XmmBusy5();
    g_tpSinkF = height;
    g_tpSink = (int)&pos + (int)&vel + (int)time + (int)this;
    CLOB_XMM5(); CLOB_EDX();   // h1b: the game's body writes XMM0-5 and EAX/ECX/EDX
    // esc248 (ddc): no opaque call: the real 0x365D0 calls nothing, so its callers keep XMM6/XMM7 live across it.
}

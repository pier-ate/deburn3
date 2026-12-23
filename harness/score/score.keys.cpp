// Stand-ins for CB3Score::Prepare 0x192EA0 (src/score/score.cpp, p497_mix): the key-frame callees and CBoostBar::Reset.
// h1e: KeyFind is the real body (src/ai/ai_016.cpp) and KeyLookup / Score no longer store their pointer arguments
// into a sink: the game's callees only write through them, so Prepare's locals (segment, index, flag) do not escape
// and the inlined KeyAcquire's stores to them are dead there (ptrescape's ESCAPES-OURS leads of f42e).
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "ai/airoad.h"
#include "core/vec4.h"
#include "core/maths.h"
#include "camera/cameratuning.h"
#include "score/boostbar.h"
#include "world/worldenv.h"

static volatile int g_sinkKeys, g_sinkKeys2;
static void (*volatile g_fpKeys)();

int g_pickupState[10];                  // 0x0073A164

struct CKeySegPoints { unsigned short m_a, m_b; };      // as in ai_016.cpp

// 0x174cf0: four stack args, caller-pop (the real body).
void KeyFind(CKeyHandle **out, unsigned short *idx, unsigned char *flag, CKeyCtx *ctx)
{
    CONV_STACK(out); CONV_STACK(flag); CONV_STACK(ctx);   // esc356: game all four on the stack (h18a: idx is there without a pin)
    *out = 0;
    *idx = 0xFFFF;
    const float *c = (const float *)ctx;
    if (g_pickupState[5] != 0 && (c[0] != 0.0f || c[1] != 0.0f || c[2] != 0.0f)) {
        float best = 3.402823466e+38f;
        for (int s = 0; s < g_pickupState[5]; s++) {
            CRoadSeg *seg = &g_roadSegs[s];
            for (int i = 0; i < seg->m_track->m_count; i++) {
                const CKeySegPoints *e = (const CKeySegPoints *)seg->m_track->m_points + i;
                const CVec4 *pts = (const CVec4 *)g_pickupState[4];
                float quarter = 0.25f;
                CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[e[0].m_a], pts[e[0].m_b]), pts[e[1].m_a]), pts[e[1].m_b]);
                CVec4 d;
                d.v = _mm_sub_ps(_mm_mul_ps(sum.v, _mm_load1_ps(&quarter)), ((const CVec4 *)ctx)->v);
                float d2 = d.Dot(d);
                if (d2 < best) {
                    best = d2;
                    *out = (CKeyHandle *)seg;
                    *idx = (unsigned short)i;
                    *flag = 0;
                }
            }
        }
    }
}

// 0x175570: ECX unused, id in EDX, idx and ctx on the stack, ret 8 (a plain __fastcall: pinned).
CKeyHandle * __fastcall KeyLookup(unsigned short idxHint, unsigned id, unsigned short *idx, CKeyCtx *ctx)
{
    float x = *(const float *)ctx;
    g_fpKeys();
    *idx = (unsigned short)(*idx + (int)x);
    g_fpKeys();
    return (CKeyHandle *)(id + *idx);
}
PIN_FUNC(KeyLookup);

// 0x173790: this=ECX, idx=EAX, ctx pushed (ret 4); 8-aligned EBP frame.
float CKeyHandle::Score(unsigned short idx, CKeyCtx *ctx)
{
    CONV_STACK(ctx);
    ALIGN_NEED();
    g_sinkKeys = idx + (int)this;
    g_fpKeys();
    return *(const float *)ctx;
}

// 0x17A3C0: this=ESI.
bool CBoostBar::Reset()
{
    g_sinkKeys2 = (int)this;
    g_fpKeys();
    g_sinkKeys2 += *(int *)this;
    g_fpKeys();
    return ((int *)this)[1] != 0;
}

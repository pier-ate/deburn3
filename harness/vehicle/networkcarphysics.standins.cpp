// Stand-ins for the callees of src/vehicle/networkcarphysics.cpp that live in other TUs.
#include <string.h>
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"

static int g_s;
static CVec4 *volatile g_escape;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

// 0x11A8F0: this=ECX, one stack argument, ret 4.
bool CCarSlot9Base::PrepareCar(CPlayerInput *in)   // the base's own virtual slot 6 (esc681): no pin needed
{
    CONV_STACK(in);
    g_clob((int)in);
    return true;
}

// 0x11ECF0: this=ECX (the car base's own virtual slot 9, esc680).
void CCarSlot9Base::GetDrivingControls()
{
    g_s <<= (int)this;
    g_clob(1);
}

// 0x120470: this=ECX, v=EAX.
void CVehicle::SetVelocityRatios(const CVec4 &v)
{
    g_s = (int)v.x << (int)this;
    g_clob(1);
}

// 0x104840: the real header inline (vehicle/playercar.h), an out-of-line COMDAT (esc227).
// M38: not PIN_FUNC'd (a pinned stand-in keeps the declared ECX dummy: `xor ecx,ecx` in the caller, R6f).

// 0xFFBF0 (src/net/networkplayer.cpp, matching): copied here with its callee 0x40AE0 stood in.
struct SMatHolder
{
    char   pad[0x70];
    SMat4  m_inverse;
    char   pad_b0[0x204 - 0xb0];
    SMat4 *m_matrix;
};
void __stdcall InvertRigid(CMatrix *m)
{
    CONV_STACK(m);
    g_clob((int)m);
}
PIN_FUNC(InvertRigid);

void SetMasterMatrix(SMatHolder *h, const SMat4 *src)
{
    *h->m_matrix = *src;
    h->m_inverse = *h->m_matrix;
    InvertRigid((struct CMatrix *)&h->m_inverse);
}

// 0xFFDD0: src=EDI, dst=ESI, three stack args.
void StepTransformBetween(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src)
{
    CONV_STACK(n);
    CONV_STACK(a);
    CONV_STACK(out);
    CVec4 aligned;                      // the real 0xFFDD0 holds aligned locals (callers get aligned frames)
    g_escape = &aligned;
    dst->row[0] = src->row[0];
    g_clob(n + (int)a);
    dst->row[1] = src->row[1];
    g_clob((int)out);
    dst->row[2] = dst->row[0];
    dst->row[3] = dst->row[1];
}

// 0x1AD4A0 (stream, pos on the stack, ret 8; returns AL).
// esc370: read-only like the game's (src/world/entitymgr.cpp: no stores, BlockContains only reads), so
// LTCG may keep the caller's loads across the call (0x10EFB0 keeps m_matrix in EDI).
#include "worldsection_real.h"      // h18v: the real body (the old stand-in tested one block only)

// 0x11C490: this=EDI (a local with more uses takes ESI), two stack arguments, ret 8.
void CPlayerCar::AdvanceSteps(int a, int b)
{
    CONV_STACK(a); CONV_STACK(b);
    int x = g_s;
    g_clob(1);
    ((int *)this)[0] = x;
    g_clob(2);
    ((int *)this)[1] = x + 1;
    g_s = x + 2;
    g_s += x;
}

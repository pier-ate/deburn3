// Stand-ins for the callees of src/vehicle/vehicle_005.cpp that live in other TUs.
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
bool CPlayerCar::Func_11A8F0(CPlayerInput *in)
{
    CONV_STACK(in);
    g_clob((int)in);
    return true;
}
typedef bool (CPlayerCar::*PFN_11A8F0)(CPlayerInput *);
PIN_METHOD(CPlayerCar, Func_11A8F0, PFN_11A8F0);

// 0x11ECF0: this=ECX (the car base's own virtual slot 9, esc680).
void CCarSlot9Base::Slot9()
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

// 0xFFBF0 (src/net/C_vt_003AC6E8.cpp, matching): copied here with its callee 0x40AE0 stood in.
struct SMatHolder
{
    char   pad[0x70];
    SMat4  m_cur;
    char   pad_b0[0x204 - 0xb0];
    SMat4 *m_master;
};
void __stdcall NormaliseLook(CMatrix *m)
{
    CONV_STACK(m);
    g_clob((int)m);
}
PIN_FUNC(NormaliseLook);

void SetMasterMatrix(SMatHolder *h, const SMat4 *src)
{
    *h->m_master = *src;
    h->m_cur = *h->m_master;
    NormaliseLook((struct CMatrix *)&h->m_cur);
}

// 0xFFDD0: src=EDI, dst=ESI, three stack args.
void Func_FFDD0(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src)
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
// esc370: read-only like the game's (src/debug/entitymgr.cpp: no stores, BlockContains only reads), so
// LTCG may keep the caller's loads across the call (0x10EFB0 keeps m_matrix in EDI).
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    CONV_STACK(stream);
    CONV_STACK(pos);
    if (!((const char *)stream)[0x44])
        return -1;
    int slot = ((const int *)stream)[0x4C / 4];
    const float *b = ((const float *const *)stream)[0x17C / 4 + slot];
    if (pos->x < b[0] && b[2] < pos->z)
        return slot;
    return -1;
}

// 0x11C490: this=EDI (a local with more uses takes ESI), two stack arguments, ret 8.
void CPlayerCar::Func_11C490(int a, int b)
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

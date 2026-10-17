// Stand-ins for C_vt_003B1108 callees that live in other TUs.
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "vehicle/vtcar.h"
#include "vehicle/vehiclesim.h"
#include "render/water.h"

static int g_s;
static int Sink(int x) { return g_s += x; }
int (*volatile g_clob)(int) = Sink;
void *volatile g_escape;

// 0x1AD4A0 (stream, pos on the stack, ret 8; returns AL).
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    CONV_STACK(stream);
    CONV_STACK(pos);
    return (char)g_clob((int)stream + (int)pos);
}

// 0x19D3B0 (this=ECX, slot=ESI, fn/a/b on the stack, ret 0xC).
bool CWorldStream::WalkB(int slot, void *fn, void *a, void *b)
{
    CONV_STACK(fn);
    CONV_STACK(a);
    CONV_STACK(b);
    g_s = 1 << (int)this;
    g_clob((int)fn);
    g_s += slot + (int)a;
    g_clob((int)b);
    return g_s + slot != 0;
}


// 0x40AE0 (ret 4).
void __stdcall NormaliseLook(CMatrix *m) { ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ CONV_STACK(m); g_escape = m; g_clob(3); }
PIN_FUNC(NormaliseLook);

// 0x109EA0: this=ECX, aligned frame.
void CVtCar::Func_109EA0()
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    ALIGN_NEED();
    g_s <<= (int)this;
    g_clob(6);
}

// 0x1084E0 (matrix=EAX, c=ECX, b=EDX, three stack arguments, caller-pop): not decompiled.
// (p568: the real body is in src/vehicle/C_vt_003B1108.cpp now.)

// (0x109270 is defined in src/vehicle/C_vt_003B1108.cpp now.)

// 0x109560 (this=ECX, one stack argument, ret 4), aligned frame; same shape as harness/vehicle/playercarrumble.standins.cpp.
static volatile int g_s9560;
void CVehicle::Func_109560(int a)
{
    CONV_STACK(a);
    ALIGN_NEED();
    g_s9560 <<= (int)this;
    g_s9560 += a;
    g_clob(9);
}

// 0xFFC80 (v=EAX, this=ESI): the matched body from src/net/C_vt_003AC6E8.cpp (esc225: the old
// clobber stand-in built as a plain function with a stack slot and no `and esp,-16`; the original is
// an aligned leaf calling the NormaliseLength COMDAT).
#include "common/normaliselength.h"
void CVehicle::SetVelocity(const CVec4 &v)
{
    char *raw = (char *)this;
    float *vel = (float *)(raw + 0xB0);
    vel[0] = v.x;
    vel[1] = v.y;
    vel[2] = v.z;
    float lenSq = v.Dot(v);
    if (lenSq < 2.3283064e-10f) {
        m_speed = 0.0f;
        *(CVec4 *)(raw + 0xC0) = *(CVec4 *)((char *)m_matrix + 0x20);
        return;
    }
    CVec4 *dir = (CVec4 *)(raw + 0xC0);
    *dir = v;
    m_speed = dir->NormaliseLength();
}

// 0x1B1050 TriangleBoxTest (b=ECX, a=EDX, box=EDI, c and out on the stack, caller-pop).
#include "cg1/math_001.h"
static void __fastcall TbtFast(int, int a) { g_s ^= a; }
static void (__fastcall *volatile g_tbtFast)(int, int) = TbtFast;
bool TriangleBoxTest(const CVec4 *b, const CVec4 *a, const CAabb *box, const CVec4 *c, CVec4 *out)
{
    CONV_STACK(c);
    CONV_STACK(out);
    g_s = g_s << (int)b;
    g_tbtFast(0, (int)a);
    int k = g_clob((int)c);
    g_s = *(const int *)&box->a.x + k;
    g_clob(k);
    g_s = *(const int *)&box->a.y + k;
    g_clob(k);
    g_s = k;
    *out = *(const CVec4 *)&box->a;
    return box->b.y > 0.0f;
}

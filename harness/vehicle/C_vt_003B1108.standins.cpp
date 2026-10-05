// Stand-ins for C_vt_003B1108 callees that live in other TUs.
#include "common/pin.h"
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
void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); g_escape = m; g_clob(3); }
PIN_FUNC(NormaliseLook);

// 0x1073E0: car on the stack, ret 4, aligned frame.
#include "common/align.h"
static volatile int g_s73e0;
void __stdcall Func_1073E0(CVtCar *car)
{
    CONV_STACK(car);
    ALIGN_NEED();
    g_s73e0 = (int)car;
    g_clob(5);
}
// 0x109EA0: this=ECX, aligned frame.
void CVtCar::Func_109EA0()
{
    ALIGN_NEED();
    g_s <<= (int)this;
    g_clob(6);
}

// 0x1084E0 (matrix=EAX, c=ECX, b=EDX, three stack arguments, caller-pop): not decompiled.
static void __fastcall FSink84E0(int x, int y) { g_s += x ^ y; }
static void (__fastcall *volatile g_fsink84E0)(int, int) = FSink84E0;
bool Func_1084E0(const CMatrix *a, int c, const void *b, const void *s1, CVec4 *pt, CVec4 *dir)
{
    CONV_STACK(s1);
    CONV_STACK(pt);
    CONV_STACK(dir);
    g_fsink84E0(c, (int)b);
    g_s = (int)a;
    g_s <<= c;
    g_s += (int)s1;
    g_clob((int)pt + (int)dir);
    return g_s != 0;
}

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

// 0xFFC80 (v=EAX, this=ESI): writes the speed and direction, calls sqrt (same shape as playercarrumble.standins.cpp).
void CVehicle::SetVelocity(const CVec4 &v)
{
    float x = v.x;
    g_clob(1);
    m_speed = x;
    g_clob(2);
    m_220 = (int)this;
}

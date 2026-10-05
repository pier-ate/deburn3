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

// 0x109040: a=EDX, b on the stack, return slot in EAX, ret 4 (a leaf: a 3x3 product).
#include "traffic/carview.h"
static volatile int g_s3m, g_shm;
CMat3 __stdcall Mat3Mul(const CMat3 &a, const CMat3 &b)
{
    CONV_STACK(b);
    g_s3m <<= g_shm;                    // busy ECX at entry so a lands in EDX
    CMat3 r;
    for (int i = 0; i < 3; i++) {
        float x = b.row[i].x, y = b.row[i].y, z = b.row[i].z;
        r.row[i].v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(a.row[0].v, _mm_load1_ps(&x)),
                                           _mm_mul_ps(a.row[1].v, _mm_load1_ps(&y))),
                                _mm_mul_ps(a.row[2].v, _mm_load1_ps(&z)));
    }
    return r;
}

// 0x109270: this on the stack, ret 4 (__stdcall free function; not decompiled).
struct CRumbleSlot;
static void (*volatile g_fp109270)();
void __stdcall Func_109270(CRumbleSlot *s)
{
    CONV_STACK(s);
    g_fp109270();
}

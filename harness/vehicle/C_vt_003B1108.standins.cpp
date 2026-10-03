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
char __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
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

// 0x10A8E0 (item=ECX, car=ESI).
bool AddContactTri(CMeshItem *item, CVtCar *car)
{
    g_s = 1 << (int)item;
    g_clob(1);
    g_s += (int)car;
    g_clob(2);
    car->m_20E = true;
    return g_s != 0;
}

// 0x40AE0 (ret 4).
void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); g_escape = m; g_clob(3); }
PIN_FUNC(NormaliseLook);

// Stand-ins for playercarrumble callees that live in other TUs.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/vtcar.h"

static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

// 0x118E60 (partState=EDI, sub-object=ESI): both live across opaque calls.
void Func_118E60(void *partState, void *sub)
{
    int *p = (int *)partState, *q = (int *)sub;
    q[0] = p[0];
    g_clob(1);
    q[1] = p[1];
    g_clob(2);
    q[2] = p[2];
}

// 0x11FC60: this=ECX, two stack arguments, ret 8 (declared convention, pinned).
void CVehicle::Func_11FC60(int a, int b)
{
    g_clob((int)this + a);
    g_clob(b);
}
typedef void (CVehicle::*PFN_11FC60)(int, int);
PIN_METHOD(CVehicle, Func_11FC60, PFN_11FC60);

// 0x11FE90: this=ECX (virtual slot 3).
void CVehicle::Func_11FE90()
{
    g_clob((int)this);
    g_s += m_217;
}
typedef void (CVehicle::*PFN_11FE90)();
PIN_METHOD(CVehicle, Func_11FE90, PFN_11FE90);

// 0x1AD4A0 (stream, pos on the stack, ret 8; returns AL).
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    CONV_STACK(stream);
    CONV_STACK(pos);
    return (char)g_clob((int)stream + (int)pos);
}

// 0x11BC60 (a=EAX, this=ESI).
void CVehicle::Func_11BC60(int a)
{
    g_s = a;
    g_clob(1);
    g_s += (int)this;
    g_clob(2);
    g_s += (int)this;
}

// 0x1239C0 (this on the stack, ret 4).
void CVehicle::Func_1239C0()
{
    CONV_STACK_THIS();
    g_clob((int)this);
}

// 0x123FD0 (this and dt on the stack, ret 8).
void CVehicle::Func_123FD0(float dt)
{
    CONV_STACK_THIS();
    CONV_STACK(dt);
    g_clob((int)this + (int)dt);
}

// 0xFFC80 (v=EAX, this=ESI): writes the speed and direction, calls sqrt.
void CVehicle::SetVelocity(const CVec4 &v)
{
    float x = v.x;
    g_clob(1);
    m_speed = x;
    g_clob(2);
    m_220 = (int)this;
}

// 0x122500 (car=ESI, no stack arguments): used twice after an opaque call.
void Func_122500(CVehicle *car)
{
    g_clob(1);
    g_s += (int)car;
    g_clob(2);
    g_s += (int)car;
}

// 0x10A8E0 (item=ECX, car=ESI): returns AL.
bool AddContactTri(CMeshItem *item, CVtCar *car)
{
    g_s <<= (int)item;                  // shift count: item arrives in ECX
    g_clob(1);
    g_s += (int)car;
    g_clob(2);
    g_s += (int)car;
    return g_s != 0;
}

#include "unregister_standin.inc"

// Stand-ins for the callees of src/traffic/C_vt_003B1188.cpp that live in other TUs.
#include "common/pin.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"

static int g_s, g_s2, g_s3;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;
static CVec4 *volatile g_esc;

// 0x11A720: fwd=EAX, up=ECX, out matrix on the stack; builds a matrix in an aligned frame.
void LookAt(CMatrix *out, const CVec4 &fwd, const CVec4 &up)
{
    CONV_STACK(out);
    CMatrix r;
    g_s = (int)&fwd;
    g_s2 = (int)&up;
    g_esc = &r.row[0];
    g_clob(1);
    out->row[0] = r.row[0];
    g_clob(2);
    out->row[1] = r.row[1];
}

// 0x111340: stdcall, four stack arguments; returns a car.
CCarView *__stdcall CarMgrFind(CCarMgr *mgr, CCarView *car, int a, int b)
{
    CONV_STACK(mgr); CONV_STACK(car); CONV_STACK(a); CONV_STACK(b);
    g_clob(1);
    return car;
}

// 0x106F20: this=EAX.
void CCarView::Func_106F20() { g_s = (int)this; g_clob(1); }

// 0x125100: this=ESI, three stack arguments, ret 0xC.
void CSlotCar::Func_125100(int a, float b, void *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_clob(1);
    g_s = (int)this;
    g_clob(2);
    g_s2 = (int)this;
}

// 0x14FC30: this=EAX, type=ECX, two stack arguments, ret 8.
void CTrackAudio::Func_14FC30(int type, const CVec4 *pos, float t)
{
    CONV_STACK(pos); CONV_STACK(t);
    g_s = (int)this << type;
    g_clob(1);
}

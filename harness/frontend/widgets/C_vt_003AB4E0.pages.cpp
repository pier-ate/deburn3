// Stand-ins for src/frontend/widgets/C_vt_003AB4E0.cpp's page/slot functions (p120_fe): the
// not-yet-decompiled callees 0xBE250, 0xBD9C0, 0xBCBA0, 0xBE1B0 and the vehicle list's 0x157440.
#include "frontend/C_vt_003AB4E0.h"
#include "frontend/felobby.h"
#include "assets/idlist.h"
#include "common/conv.h"
#include "common/align.h"
#include "core/vec4.h"
static void (*volatile g_clobP)();
static volatile int g_sinkP[16];
static int g_arrP[8];
static int g_nP;

// 0xBE250: no register inputs, the widget on the stack (ret 4); calls out.
void __stdcall Func_BE250(C_vt_003AB4E0 *w)
{
    CONV_STACK(w);
    g_sinkP[0] = (int)w;
    g_clobP();
}

// 0xBCBA0: the widget on the stack (ret 4); an aligned (and esp,-16) frame.
void __stdcall Func_BCBA0(C_vt_003AB4E0 *w)
{
    CONV_STACK(w);
    ALIGN_NEED();
    CVec4 v;
    g_sinkP[1] = (int)&v;
    g_sinkP[2] = (int)w;
    g_clobP();
}

// 0x157440: this, cls and n on the stack (ret 0xC), returns EDX:EAX.
CgsID CIdList::GetNthOfClass(int cls, int n)
{
    CONV_STACK_THIS();
    CONV_STACK(cls);
    CONV_STACK(n);
    g_sinkP[7] = cls + n;
    g_clobP();
    return ((CgsID)g_sinkP[8] << 32) | (unsigned)g_sinkP[9];
}

// 0x157300: cdecl, the CgsID on the stack.
int GetVehicleClass(CgsID id)
{
    g_sinkP[8] = (int)id;
    g_clobP();
    return g_sinkP[9];
}

// 0x1574A0: this=EBX (kept), cls on the stack (ret 4).
int CIdList::CountOfClass(int cls)
{
    CONV_STACK(cls);
    g_clobP();
    int *p = g_arrP;
    for (int n = g_nP; n; n--, p++) {
        g_clobP();
        *p = n;
    }
    g_sinkP[10] = (int)this;
    g_sinkP[11] = ((int *)this)[1] + cls;
    return g_sinkP[12];
}

// 0xBCF50 (p203_fe): the widget on the stack (ret 4); an ebp frame with CVec2 locals (8-aligned).
#include "common/align.h"
void __stdcall Func_BCF50(C_vt_003AB4E0 *w)
{
    ALIGN_NEED();
    CONV_STACK(w);
    g_sinkP[3] = (int)w;
    g_clobP();
}

// 0xBD180 (p203_fe): this=EBX (kept), a=EAX, three stack args (ret 0xC).
void C_vt_003AB4E0::Func_BD180(int a, int sel, int mode, int c)
{
    CONV_STACK(sel);
    CONV_STACK(mode);
    CONV_STACK(c);
    g_sinkP[13] = a;
    g_clobP();
    int *p = g_arrP;
    for (int n = g_nP; n; n--, p++) {
        g_clobP();
        *p = n;
    }
    g_sinkP[14] = (int)this;
    g_sinkP[15] = ((int *)this)[1] + sel + mode + c;
}

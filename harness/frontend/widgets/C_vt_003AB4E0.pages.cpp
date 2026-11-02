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

// 0xBE250: now the real (draft) body in src/frontend/widgets/C_vt_003AB4E0.cpp (esc59).

// 0xBCBA0: now the real (draft) body in src/frontend/widgets/C_vt_003AB4E0.cpp (p559).
// esc330: its lock-glyph data was undefined, so all three sat at the /FORCE:UNRESOLVED address
// (tools/foldaudit.py FOLD/DATA/unres). Dynamic-init consts, so LTCG can't fold the values.
extern const CVec4 g_fe_406960 = CVec4(_mm_set_ps(0.65f, 0, 0, 0));          // 0x00406960 (.data)
extern const CVec4 g_fe_406970 = CVec4(_mm_set_ps(1.0f, 0.65f, 0.65f, 0.65f)); // 0x00406970 (.data)
extern const unsigned short g_feLockGlyph[] = { 0x3F, 0 };                   // 0x00395C34 L"?"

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


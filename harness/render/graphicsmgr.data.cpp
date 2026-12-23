// Storage and stand-ins for what CGraphicsManager::Construct (0x3C8A0) addresses. Undefined symbols all share one address
// under /FORCE:UNRESOLVED, which cost 164 points of its score (tools/foldaudit.py).
#include <xtl.h>
#include "render/graphicsmgr.h"
#include "cg1/spheretree.h"
#include "game/locks.h"
#include "core/conv.h"
#include "common/pin.h"

struct SCubeProbe;
struct SResourceImage
{
    CPackedTable *table;
    unsigned      size;
    void         *m_08;
};
extern SResourceImage g_resourceImages[3];
extern CLock          g_resourceLock;
extern int            g_localOwnerId;
extern int            g_rasterExtOffset;
extern D3DGAMMARAMP   g_gammaRamp;
SResourceImage g_resourceImages[3];
CLock          g_resourceLock;
int            g_localOwnerId;
int            g_rasterExtOffset;
D3DGAMMARAMP   g_gammaRamp;

#define DW(name, n) extern const DWORD name[1]; const DWORD name[1] = { n };
DW(g_vsDecl387558, 1)  DW(g_vsDecl38756C, 2)  DW(g_vsDecl38758C, 3)  DW(g_vsDecl3875A4, 4)  DW(g_vsDecl3875BC, 5)
DW(g_vsDecl3875D4, 6)  DW(g_vsDecl3875E8, 7)  DW(g_vsDecl3875F8, 8)  DW(g_vsDecl387604, 9)  DW(g_vsDecl387614, 10)
DW(g_vsDecl38762C, 11) DW(g_vsDecl387640, 12) DW(g_vsDecl387658, 13) DW(g_vsDecl387674, 14) DW(g_vsDecl38768C, 15)
DW(g_vsDecl3876A0, 16) DW(g_vsDecl3876AC, 17)
DW(g_vs3E7D58, 21) DW(g_vs3E7F60, 22) DW(g_vs3E8828, 23) DW(g_vs3E88C0, 24) DW(g_vs3E89E8, 25) DW(g_vs3E8B10, 26)
DW(g_vs3E92A8, 27) DW(g_vs3E9360, 28) DW(g_vs3E96B8, 29) DW(g_vs3E9760, 30) DW(g_vs3EA338, 31) DW(g_vs3EA4D0, 32)
DW(g_vs3EA678, 33) DW(g_vs3E99B8, 34) DW(g_vs3E9A50, 35) DW(g_vs3E9D70, 36) DW(g_vs3E9BF8, 37) DW(g_vs3E9F98, 38)
DW(g_vs3E9FF0, 39) DW(g_vs3EA034, 40) DW(g_vs3EA7F0, 41) DW(g_vs3EAB38, 42) DW(g_vs3EAC80, 43)

#define PS(name) extern const D3DPIXELSHADERDEF name; const D3DPIXELSHADERDEF name = { __LINE__ };
PS(g_ps3E8288)
PS(g_ps3E8378)
PS(g_ps3E8468)
PS(g_ps3E8648)
PS(g_ps3E8738)
PS(g_ps3E8558)
PS(g_ps3E8D08)
PS(g_ps3E8DF8)
PS(g_ps3E8EE8)
PS(g_ps3E8FD8)
PS(g_ps3E90C8)
PS(g_ps3E91B8)
PS(g_ps3E93E8)
PS(g_ps3E94D8)
PS(g_ps3E95C8)
PS(g_ps3E97D8)
PS(g_ps3E98C8)
PS(g_ps3EA3E0)
PS(g_ps3EA588)
PS(g_ps3EA700)
PS(g_ps3E9B08)
PS(g_ps3E9DB8)
PS(g_ps3E9C80)
PS(g_ps3E9EA8)
PS(g_ps3EA068)
PS(g_ps3EA158)
PS(g_ps3EA248)
PS(g_ps3EA868)
PS(g_ps3EA958)
PS(g_ps3EAA48)
PS(g_ps3EAB90)

static void (*volatile g_gdFp)();
static void *volatile g_gdSink[3];

// 0x2EF90 and 0x40B90: one pushed argument, ret 4.
void __stdcall InitBlurEffects(CGraphicsManager *gm) { CONV_STACK(gm); g_gdSink[0] = gm; g_gdFp(); }
void __stdcall InitCubeProbe(SCubeProbe *probe) { CONV_STACK(probe); g_gdSink[1] = probe; g_gdFp(); }
void Reset2DRenderState() { g_gdSink[2] = 0; g_gdFp(); }     // 0x1BF760
PIN_FUNC(InitBlurEffects);
PIN_FUNC(InitCubeProbe);
PIN_FUNC(Reset2DRenderState);

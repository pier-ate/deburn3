// Stand-ins for 0x17F7E0 CoronaFxDraw's callees and data (conventions from the brief's call sites).
#include "core/vec4.h"
#include "render/trails.h"
#include "render/graphicsmgr.h"
#include "world/environment.h"
#include "common/conv.h"

static void (*volatile g_cfClob)();
static volatile int g_cfSink[8];

// 0x2FFE0 CGraphicsManager::DrawScreenQuad: this=EAX, colour/mode on the stack, ret 8.
void CGraphicsManager::DrawScreenQuad(const CVec4 *colour, int mode)
{
    CONV_STACK(colour);
    CONV_STACK(mode);
    g_cfSink[0] = (int)this;
    g_cfClob();
    g_cfSink[1] = (int)colour + mode;
}
// 0x35A80 CStreak::Update: this on the stack, colour=ECX, dir=EDX, ret 4.
static void __fastcall CfFast(int a, int b) { g_cfSink[2] = a + b; g_cfClob(); }
void *volatile g_cfPin = (void *)&CfFast;
void CStreak::Update(const CVec4 &colour, const CVec4 &dir)
{
    CONV_STACK_THIS();
    CfFast((int)&colour, (int)&dir);    // colour=ECX, dir=EDX (recipe 3)
    g_cfSink[5] = (int)this;
}
// 0x34130 CStreak::DrawList: this=EDI, list on the stack, ret 4.
void CStreak::DrawList(CStreakList *list)
{
    CONV_STACK(list);
    CStreak *s = this;
    volatile int *out = &g_cfSink[g_cfSink[0] & 7];   // a later local with more uses takes ESI (recipe 5)
    g_cfClob();
    out[0] = (int)s;
    g_cfClob();
    out[1] = (int)s + (int)list;
    out[2] = 1;
    out[3] = 2;
}
// 0x188750 CScreenFade::Update: this=EAX.
void CScreenFade::Update()
{
    g_cfSink[7] = (int)this;
    g_cfClob();
}

// The game globals 0x17F7E0 reads at raw addresses (per-view race flags stride 0xC50, the racers' bytes
// stride 0x27E0, the environment's light direction table).
struct CCarEntity;
unsigned char g_4D61D4;                 // 0x004D61D4
extern unsigned char g_flowFlagsC20[];  // 0x004D0740 (render_006.drv.cpp)
bool          g_hudHidden;              // 0x0073BACA
CCarEntity   *g_playerCar;              // 0x0073C610
int           g_envView;                // 0x0060E170
unsigned char g_60E0F0[0x100];          // 0x0060E0F0
bool          g_trailsPassB;            // 0x0045D190
bool          g_trailsPassA;            // 0x0045D191
bool g_752D81;                          // 0x00752D81
void *volatile g_cfEscape[] = { &g_4D61D4, g_flowFlagsC20, &g_hudHidden, &g_playerCar, &g_envView, g_60E0F0,
                                &g_trailsPassB, &g_trailsPassA, &g_752D81 };

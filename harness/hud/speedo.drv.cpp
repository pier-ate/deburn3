// Harness driver for src/hud/speedo.cpp (speedometer).
#include "hud/speedwidget.h"
#include "render/graphicsmgr.h"
#include "hud/playercars.h"
#include "hud/scorelist.h"
#include "common/conv.h"
#include "common/leafclob.h"
#include "core/textbank.h"
#include "frontend/feheap.h"
#include "common/inttowstr_comdat.h"
extern const float g_k38994C;               // 0x0038994C (rdataconst.h; q37x: defined in speedo.cpp now)

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
void *volatile harness_escape_hudFont = &g_graphicsManager.m_font;     // written elsewhere in the game (wave1 rule 6)
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
extern CGtTexture *g_2dTexture;
CGtTexture *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;

CB3HUDSpeedo g_speedWidget0;            // 0x003FDD48 (owned by the HUD manager TU)
CB3HUDSpeedo g_speedWidget1;            // 0x003FEE98

CB3HUDComponent *g_widgets[2] = { &g_speedWidget0, &g_speedWidget1 };
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 12 call sites in the HUD manager, e.g. 0x52DA9: push 0; mov eax,1; mov ecx,5;
    // mov ebx,0x3FDD48; call. The result is unused.
    switch (i) {
    case 0: g_speedWidget0.Init(0, 5, 1); break;
    case 1: g_speedWidget0.Init(0, 5, 1); break;
    case 2: g_speedWidget1.Init(1, 5, 1); break;
    }
    g_widgets[i & 1]->Update(g_dt);     // Update is only reached through the vtable
}

// ---- the driver of from scorelist.cpp (tools/filemerge.py --move) ----
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

CVehicle g_cars[2];
CVehicle *volatile g_carPtr = &g_cars[0];
float g_out;
static void (*volatile g_fp)();
int g_sink13;
CB3HUDScoreList g_w13;                  // keeps the vtable (Update) alive

extern "C" __declspec(dllexport) void HarnessEntry_hud_013_59840(int i)
{
    // 0x16CE12: the car pointer in EAX, the result in XMM0.
    g_out = g_carPtr->GetSpeed() * 4.0f;
    g_w13.Init();                       // 0x52CE7 HudInitModeWidgets: this=ESI
}
CGtTexture *CB3HUDComponent::mapIconTextures[17];
static volatile int g_fmtSink;
static volatile float g_fmtF;
// 0x1C1A60 Draw2DImage: only its address is taken.
struct CFeSprite;
struct CFeImageCtx;
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_fmtSink = (int)spr + (int)ctx; }
void *volatile g_pinDraw2D = (void *)&Draw2DImage;
// esc312: re-escaped g_raceState (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape13[] = { &g_hudManager.white, &g_hudManager.orange,
                                      &g_hudManager.lightBlue, &g_hudManager.red, &g_textBank, &g_raceState };
static volatile int g_initI;
static volatile float g_initF;
static CVec2 *volatile g_initAl;
static __declspec(noinline) void RegSink(int player, CB3HUDManager *owner, int nPools)
{
    g_initI = player;
    g_initI += (int)owner + nPools;
    g_fp();
}
// 0x4E100 CB3HUDComponent::Init: this on the stack, player=EAX, nPools=ECX, 4 ints on the stack (ret 0x14).
bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nNodes, int anchor, int flags)
{
    CONV_STACK_THIS(); CONV_STACK(nSprites); CONV_STACK(nNodes); CONV_STACK(anchor); CONV_STACK(flags);
    g_initI <<= nPools;
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    RegSink(player, m_owner, nPools);
    g_initF = 1.0f;
    CVec2 al(1.0f, 2.0f);
    g_initAl = &al;
    return true;
}
// 0x1C6850 CFeSpritePool::Alloc (RefreshScoreList calls it): the real body, scorelist.r2d6.cpp. The game inlines it into Init instead,
// which scorelist.cpp expands itself (InitAllocSprite).
void DrawSplitBar(CHudSprite *spr, void *ctx) { spr->u = *(float *)ctx; }
// 0xF68E0 SetText and 0xF67B0 MeasureFeText: the real bodies, scorelist.settext.cpp (h7d: Init 225 -> 185).

// Base-class virtuals the vtable references (0x4E1B0 / 0x4E2F0).
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { CONV_STACK(t); CONV_STACK(a); g_sink13 = (int)t + a + b + fadeIn; }
void CB3HUDComponent::StartTransition(bool on, int state, int prev) { CONV_STACK(on); CONV_STACK(state); CONV_STACK(prev); g_sink13 = state + prev + on; }

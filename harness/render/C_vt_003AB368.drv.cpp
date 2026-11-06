// HARNESS-LINK: /FORCE:UNRESOLVED
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// Harness driver for src/render/C_vt_003AB368.cpp: the widget's virtuals are reached through the
// vtable, so the driver calls them through a pointer; stand-ins for the big members follow.
#include "core/random.h"
#include "render/boostwidget.h"
#include "core/conv.h"
#include "common/align.h"

CB3HUDBoostBar g_boostWidgets[2];      // 0x003FD550, 0x003FE6A0
CB3HUDBoostBar *g_widget = &g_boostWidgets[0];
float g_dt;
void *volatile g_esc;
bool g_fadeIn;
int g_a, g_b;

static void (*volatile g_hook)(int);

extern "C" void VctorPinAB368();       // C_vt_003AB368.vctor.nogl.cpp (keeps ??_H stdcall)
void *volatile harness_escape_vctor[] = { (void *)&VctorPinAB368 };

// 0x49E40 callees (2D library): Flush2D, SetPalette (non-LTCG, callee-pop), Draw2DRects (corners=EAX, colour=ECX).
CVec4 g_boostSpriteTint;
C2DTexture *g_boostSpriteTex;
float g_spriteTuneA, g_spriteTuneB, g_spriteTuneC;
C2DTexture *g_2dTexture, *g_2dBoundTexture;
unsigned int g_2dBatchCount;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_boostSpriteTex, g_2dTexture, g_spriteTuneC, g_spriteTuneA, g_spriteTuneB, g_2dBatchCount, g_2dBoundTexture
void *volatile g_boostSpriteEsc[] = { (void *)&D3DDevice_SetPalette };
void Flush2D() { g_hook(0); g_2dBatchCount = 0; }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *pal) { g_esc = pal; g_hook(stage); }
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_esc = (void *)corners;
    g_rectsColourShift <<= (int)colour;
    g_hook(0);
    g_esc = (void *)((int)origin + count + (int)uvs);
}
CHudSprite *g_boostDrawSpr;
unsigned char g_boostShade;
float g_boostAlpha;

// 0x4D130 reads these tuning floats.
float g_boostMsgX, g_boostMsgSlide, g_boostMsgRise, g_boostMsgDrop, g_boostMsgRange = 5.0f;
// &g_boostMsgX stays unescaped: the game loads it ahead of the m->next/m_msgList stores (address never taken).
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_boostMsgDrop
void *volatile g_boostMsgEsc[] = { &g_boostMsgSlide, &g_boostMsgRise, &g_boostMsgRange };
SBoostMsgSrc g_msgSrc;
// 0x4D310 (MessagesUpdate) is the game's caller of 0x4D130: it needs a provider frame (calls with this=EDI).
// 0x4D130 call sites: `this` in EDI, idx in EAX, src in EDX, `now` pushed, dt in XMM3.
static __declspec(noinline) void MsgHelper()
{
    ALIGN_PROVIDER();
    g_esc = (void *)(int)g_boostWidgets[0].UpdateBoostMessage(0, &g_msgSrc, 100.0f, g_dt);
    g_esc = (void *)(int)g_boostWidgets[0].UpdateBoostMessage(g_a, &g_msgSrc + 1, 0.0f, g_dt);
}

// 0x4C390: this in ESI (used twice after a call, never written), dt on the stack, ret 4.

// 0x4E1B0
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { g_hook((int)t + fadeIn + a + b); }
void CB3HUDComponent::Slot2(bool on, int state, int prevState) {}

CVec4 SinCosVec(float angle);
CVec4 SinCosVec2(float a, float b);
CVec4 g_sc[2];
float g_ang[2];

CVec2 g_boostGlowSize;  // g_boostFlameSize: defined in src/render/C_vt_003AB368.cpp (tools/datadefs.py)
CHudSprite *g_spr[2];
CVec2 g_piv, g_at;
CVec4 g_tint;

// A CVec2 local in HarnessEntry itself would limit every callee below it to two scratch-register
// parameters (ltcg-conventions.md R11): keep it in its own helper.
static __declspec(noinline) void SinCosHelper()
{
    g_sc[0] = SinCosVec(g_ang[0]);
    g_sc[1] = SinCosVec2(g_ang[0], g_ang[1]);
}

// CRandom::Float (0x48760): this in EAX; the ST0 result feeds x87 multiplies at the call sites
// (0x10CFAE, 0x1217CF). Formerly harness/core/random.drv.cpp.
CRandom g_rng[2];
float   g_rk1 = 1.2f, g_rk2 = 0.6f;
float   g_rout[4];
static __declspec(noinline) void RandomHelper(int i)
{
    g_rout[0] = g_rng[i].Float() * g_rk1;
    g_rout[1] = g_rng[1].Float() * 1.2f;
    g_rout[2] = g_rout[2] - g_rng[0].Float() * g_rk2;
}

// The game's caller is a static initialiser (0x266790, not aligned), so 0x4D990 realigns with
// `and esp,-8`: reach it through ALIGN_UNTRUSTED_CALL, from a helper with no aligned locals.
CVec2 g_uvTex, g_uvAt;
CUVRect g_uvRect;
static __declspec(noinline) void UVHelper()
{
    ALIGN_UNTRUSTED_CALL(g_uvRect = MakeUVRect(g_uvAt, g_piv, g_uvTex));
    g_esc = &g_uvRect;
}

// 0x52DE1: this=EBX (g_boostBarWidgets), flags=EAX=1, anchor=ECX=3, then 0, glow, b2, partner on the stack.
static __declspec(noinline) void InitHelper()
{
    g_widget->Init(3, 1, g_a, g_fadeIn, g_b != 0, g_widget);
}

// 0x4B63E in DrawBoostGlow 0x4B4D0 (`and esp,-16`): msg=EAX, pos (the sprite's) and a scale local pushed.
int BoostGlowLayout(SBoostMsg *const *ctx, const CVec2 *pos, const CVec2 *scale);
SBoostMsg *g_glowMsg;
CVec2 g_glowPos;
struct CFont *g_hudFont;
CVec2 g_2dCorners[0x200];
CVec2 g_2dUVs[0x200];
static __declspec(noinline) void GlowHelper()
{
    CVec4 keep;
    keep.x = g_dt; keep.y = g_dt; keep.z = 0.0f; keep.w = 0.0f;
    g_esc = &keep;
    CVec2 scale(g_dt, g_dt);
    g_esc = (void *)(int)BoostGlowLayout(&g_glowMsg, &g_glowPos, &scale);
}

// .rdata float objects the src reads (core/rdataconst.h convention).
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4
extern const float g_k384A80 = 0.15f;   // 0x00384A80
extern const float g_k387C04 = 0.06f;   // 0x00387C04

extern "C" __declspec(dllexport) void HarnessEntry()
{
    GlowHelper();
    // 0x4C0A9 / 0x4D2E2
    CB3HUDBoostBar *bw = g_widget;
    ((CBoostSprite *)g_spr[0])->InitFlame(g_at, g_piv, g_tint, &bw->m_flames);
    // InitGlow (0x4B1C0): its only caller is 0x4D2E2, inside UpdateBoostMessage (src).
    g_boostWidgets[1].m_flames.Reset();
    SinCosHelper();
    // 0x266790 builds the button UV rectangle (0x4D990)
    UVHelper();
    RandomHelper((int)g_dt);
    CB3HUDComponent *w = g_widget;
    MsgHelper();
    w->Update(g_dt);
    w->UpdateTransition(g_dt, g_fadeIn, g_a, g_b);
    DrawBoostSprite(g_boostDrawSpr, g_boostShade, g_boostAlpha);
    InitHelper();
}
// DrawBoostGlow's inputs (values come from the game's data; addresses in the comments).
float g_bf3F8 = 0.5f;
float g_bf3FC = 0.5f;
float g_bf3BC = 1.0f;
float g_bf454 = 1.0f;
C2DTexture *g_boostPipTex;
float g_bfSignStyle[8];
CB3HUDManager g_hudManager;             // 0x0054F900
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_bf3BC, g_bf3F8, g_bf3FC, g_bf454
// esc567 (tools/escprune.py): &g_boostPipTex no longer escaped: 0x4B4D0 973 -> 971, no MATCH lost.
void *volatile g_drawGlowEsc[] = { g_bfSignStyle, &g_hudManager };

#include "common/pin.h"
// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/C_vt_003AB500.cpp.
#define FE_WIDGETMGR
#include "frontend/widgets/widget_standins.h"
#include "frontend/fetext.h"
#include "game/racers.h"
#include "audio/sfxplayer.h"
#include "frontend/loadscreen.h"
#include "common/align.h"

CB3PostEventComponent g_w500;
void C_vt_003AB520::Slot0(int arg) { g_feSink[7] = arg; }
void C_vt_003AB520::Release() {}
C_vt_003AB520 g_w520;
int g_feNextLayer;
// .rdata const objects at their original addresses (core/rdataconst.h)
extern const float g_k388F08 = 22.0f;
extern const float g_k395BE0 = 128.0f;
extern const float g_k395BF0;
extern const float g_k3983BC;
extern const float g_k398CC0 = 240.0f;
extern const float g_k398378;
extern const float g_k38875C;
extern const float g_k39697C;
extern const float g_k399654;
extern const float g_k3A7964;
extern const float g_k3A69B4 = 0.2f;
extern const float g_k3A69BC = 0.05f;       // m28w: as in the whole-program link (undefined it shifts 0xE8BC0's constant window by one)
unsigned short *g_feTextHeap;
int g_feScreenPhase;
CFeWidget *g_feWidgets;

// g_fe_57198C: defined in src/frontend/widgets/C_vt_003AB500.cpp (tools/datadefs.py)
// g_fe_571A54: defined in src/frontend/widgets/C_vt_003AB500.cpp (tools/datadefs.py)
CFeTexDict g_feTexDict;
float g_fe_557A60;
char  g_feCameraTarget[16];
CTextBank *g_textBank;
int g_fe_463C98;
bool g_fe_5A3759, g_fe_463D4D, g_fe_463D4F;
unsigned short g_fe_74C144[4];
CFrontEndRequest g_frontEndRequest;
CFeTextScale g_feRowTextScale = { 1.2f, 1.2f };
CVec2 g_feRowEndPad(40.0f, 8.0f);
CVec4 g_feColourSelected, g_feCaptionColour;
CVec4 g_feWhite, g_feRowColourDim, g_feRowColourHot, g_feRowColourDim2;
int g_44D14C;
// f42h: the two tally numbers (0x4D4960) are read through game/teamcrashtally.h's view of g_game.crashSetup2P.
SProfileRecord *g_profile;
float g_hudGridRight, g_hudGridLeft;  extern float g_fe_571A14;  extern float g_fe_5719C8;
struct CHudSprite;
void DrawSplitBar(CHudSprite *spr, void *ctx) { g_feSink[10] = (int)spr + (int)ctx; }
#include "frontend/fesprite.h"
void DrawFeRowText(CFeSpriteDef *spr, void *ctx);
extern void *volatile g_rowSink[4];
void *volatile g_rowSink[4];
static void (*volatile g_rowFp)();
void Draw2DTextA(CFeSpriteDef *spr, CFeTextCtx *ctx) { ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ CONV_STACK(spr); CONV_STACK(ctx); CVec2 a(spr->pos.x, 0); g_rowSink[0] = &a; g_rowSink[1] = spr; g_rowSink[2] = ctx; g_rowFp(); }
void Draw2DTextOutlineA(CFeSpriteDef *spr, CFeTextCtx *ctx) { ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ CONV_STACK(spr); CONV_STACK(ctx); CVec4 a; a.x = spr->pos.x; g_rowSink[0] = &a; g_rowSink[1] = spr; g_rowSink[3] = ctx; g_rowFp(); }
extern CTexture *g_feIconSlotTextures[];
extern int g_feIconFlags[];
extern float g_fe_571A24;
CFeFade g_feFade;
CFeStringPool g_feStrings;
CB3Game g_game;
extern CVec4 g_fe_4A3490;
CSfxPlayer g_sfx;
extern CTexture *g_feTexture464650;  extern CTexture *g_feTexture464634;
CFeUVRect g_feIconUVs[16];
CRaceState g_raceState;
// esc567 (tools/escprune.py): &g_hudGridRight and &g_hudGridLeft dropped from the escape array: 0xE5570 378 -> 370,
// 0xE6320 182 -> 169, 0xE68F0 90 -> 82, no MATCH lost.
// h6w: &g_fe_571A14 and &g_fe_5719C8 dropped together (nothing takes their address in the whole program):
// 0xE68F0 45 -> 6, 0xE6320 81 -> 52, 0xE5570 209 -> 202, no MATCH lost.
void *volatile g_escape500[] = { &g_feTexDict.m_textureId, &g_fe_5719D4, &g_fe_571A54, &g_feWidgets, &g_feTextHeap, &g_feNextLayer, &g_feScreenPhase, &g_font, &g_textBank, &g_fe_5A3759, &g_fe_463D4D, &g_fe_463D4F, g_fe_74C144, &g_frontEndRequest, &g_fe_463C98, &g_feColourSelected, &g_feCaptionColour, &g_feWhite, &g_feRowColourDim, &g_feRowColourHot, &g_feRowColourDim2, &g_44D14C, &g_profile, g_feIconSlotTextures, g_feIconFlags, &g_game, &g_raceState, &g_fe_4A3490, &g_sfx, &g_feTexture464634, &g_feTexture464650, g_feIconUVs };

bool g_fe_463D4E;                       // 0x00463D4E (written by the session code)
void *volatile g_escape463D4E = &g_fe_463D4E;

static void CallerA(int type, float f, int flag)
{
    FE_ALIGNED_FRAME();
    g_w500.CentreItemY(type, f);
}
static void CallerB(int type, float f, int flag)
{
    FE_ALIGNED_FRAME();
    g_w500.CentreItemY(flag, f);
}
static __declspec(noinline) void ProviderE47B0(int index, int slot)
{
    ALIGN_PROVIDER();
    // E6F60's call shape: uv=EAX, index=ECX (m_138), this=EDX, slot pushed as 2
    g_w500.Func_E4840(index);
    g_w500.Func_E4990(4, index, slot, (CFeSpriteDef *)g_feWidgets, (CFeSpriteDef *)g_feTexDict.m_layers, g_feIconFlags[0] != 0, g_feIconFlags[1] != 0);
}
// esc196: E48E0's game callers are E53E0/E5570 only; no direct call from the AlignedHelper chain.
static __declspec(noinline) void ProviderE48E0(int index, int slot)
{
    ALIGN_PROVIDER();
    g_w500.Func_E48E0(index, slot, 2, 410.0f);
}
static __declspec(noinline) void ProviderE46D0(int index, int slot, float f)
{
    ALIGN_PROVIDER();
    g_w500.Func_E46D0(index, f, slot, slot + 1);
    g_w500.Func_E66B0();
    FeRowUpdateText(index, g_fe_74C144, f, &g_w500, slot);
}
static __declspec(noinline) void ProviderE6CB0(int a, int b, float f)
{
    g_w500.Func_E6CB0(a, a, b, 0xb, b + 0x9e0);
}
static __declspec(noinline) void ProviderRow(int index, int slot, float f)
{
    ALIGN_PROVIDER();
    FeRowSetText(&g_w500, index, slot, g_textBank->strings[slot], f, 30.0f);
    FeRowSetCaption(&g_w500, index, slot, slot + 1);
    FeRowSetLabel(&g_w500, index, (CFeSpriteDef *)g_feWidgets, slot, f, g_fe_571A54);
}
static __declspec(noinline) void CallerSwap(int a, int b)
{
    g_w500.SwapRows(a, b);
}
// The game's 0xE8BC0 (realign16) is SetItemsOfType's only caller and aligns for it (AE, `push ecx` pad); it then
// passes the item to 0xE8A70 in EBX. Any not-AE caller (the old CallerA/CallerB/HarnessEntry calls, or a direct
// ALIGN_UNTRUSTED_CALL of 0xE8A70) put E8A70's `this` on the stack (esc30).
static __declspec(noinline) void ProviderE8B70(int type, float f, int flag)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    ALIGN_PROVIDER();
    g_w500.SetItemsOfType(type, f, flag);
    g_w500.SetItemsOfType(flag, f, type);
}
static __declspec(noinline) void ProviderE6B70()
{
    ALIGN_PROVIDER();
    Func_E6B70(&g_w500);
}
static __declspec(noinline) void ProviderE54F0()
{
    ALIGN_PROVIDER();
    g_w500.Func_E54F0();
}
static __declspec(noinline) void ProviderE4CF0(int begin, float f, float z)
{
    ALIGN_PROVIDER();
    g_w500.Func_E4CF0(begin, g_w500.m_138, f, 24.0f, z);
}
static __declspec(noinline) void ProviderE5270()
{
    ALIGN_PROVIDER();
    g_w500.Func_E5270();
}
static __declspec(noinline) void CallRelease()
{
    static CB3PostEventComponent *volatile s_vp = &g_w500;   // esc675: vtable-only (0xE99A0)
    s_vp->Release();
}
// sv29_02: the game's only caller of 0xE5B10 is 0xE6200 (entry-aligned, at-call A): call it from a provider,
// not from the aligned CallerA/AlignedHelper frames (esc29).
static __declspec(noinline) void ProviderE5B10(int type, int flag)
{
    ALIGN_PROVIDER();
    g_w500.Func_E5B10(type, flag, 7, (CFeSpriteDef *)g_feWidgets, (CFeSpriteDef *)g_feTexDict.m_layers);
}
static __declspec(noinline) void ProviderE6200()
{
    ALIGN_PROVIDER();
    g_w500.Func_E6200();
}
bool Func_E6780(CB3PostEventComponent *w);
bool Func_E59A0(CB3PostEventComponent *w);
static __declspec(noinline) void ProviderE6780()
{
    ALIGN_PROVIDER();
    Func_E6780(&g_w500);
}
static __declspec(noinline) void ProviderE59A0()
{
    ALIGN_PROVIDER();
    Func_E59A0(&g_w500);
}
extern float g_fe_571AA4;  extern float g_fe_571A0C;  extern float g_fe_571A08;  extern float g_fe_5719CC;  extern float g_fe_5719BC;
extern float g_fe_571A7C;  extern float g_fe_571A50;  extern float g_fe_571A38;  extern float g_fe_571990;
// The game calls 0xE84E0 from Slot0 (this in EDI); one noinline call site here.
static __declspec(noinline) void CallE84E0(float f)
{
    g_w500.Func_E84E0(f);
}
static __declspec(noinline) void CallE7C40(float f)
{
    float pos[2] = { f, f * 2.0f };
    float a = 0.0f, b = 0.0f;
    g_w500.Func_E7C40(pos, &a, &b);
    g_feSink[6] = (int)(pos[0] + a + b);
}
// esc30: the aligned frame lives in its own helper (esc29): an aligned HarnessEntry made every helper it calls
// (and the ALIGN_UNTRUSTED_CALL helper, R7c) AE, and AE callers re-home their callees' EBX params on the stack.
static __declspec(noinline) void AlignedHelper(int type, float f, int flag)
{
    FE_ALIGNED_FRAME();
    CallerA(type, f, flag);
    CallerB(type, f, flag);
    CFeFrontEnd *fe = (CFeFrontEnd *)&g_feFade;
    g_feSink[1] = (int)fe->AddTime(f);
    g_feSink[2] = (int)fe->AddMoney(type);
    g_feSink[3] = FeTextIdForType(type);
    g_feSink[4] = FeTextIdForFlag(flag);
    g_feSink[5] = FeTextIdForBit(flag);
    g_w500.Func_E5390();
    g_w500.Func_E81C0(flag);
    ProviderE5B10(type, flag);
    g_w500.SetCameraTarget();
    g_w500.Func_E7DB0(f, f * 2.0f);
    g_w500.CentreItemY(type, f);
    g_w520.Init();
    g_w500.Init();
    ProviderE54F0();
    ProviderE4CF0(type, f, f * 3.0f);
    ProviderE5270();
    ProviderE6780();
    ProviderE59A0();
    CallE7C40(f);
}
void __stdcall Func_E9C50(CB3PostEventComponent *w);   // 0xE9C50 (w on the stack, ret 4; include/frontend/screens_026.h)
static __declspec(noinline) void CallE9C50() { Func_E9C50(&g_w500); }
// The game's only caller of 0xE78B0 (0x76430) does not align for it, so 0xE6F60 below it realigns
// (`and esp,-16`): call it outside the AlignedHelper chain.
static __declspec(noinline) void CallE78B0(int type) { g_w500.Func_E78B0(type); }
extern "C" __declspec(dllexport) void HarnessEntry(int type, float f, int flag)
{
    CallE9C50();
    CallE78B0(type);
    CallE84E0(f);
    AlignedHelper(type, f, flag);
    ProviderE8B70(type, f, flag);
    ProviderRow(type, flag, f);
    ProviderE6200();
    ProviderE48E0(type, flag);
    ProviderE6CB0(type, flag, f);   // esc196: out of the AlignedHelper chain (the game's only caller is E7640)
    ProviderE47B0(type, flag);      // esc235: out of the AlignedHelper chain (R11: uv went to the stack, ret 8)
    ProviderE46D0(type, flag, f);   // esc196: likewise (game callers E6CB0, E68F0)
    CallerSwap(type, flag);
    ProviderE6B70();
    CallRelease();
    CFeSpriteDef *rs = (CFeSpriteDef *)g_rowSink[0];
    DrawFeRowText(rs, g_rowSink[1]);
}
int g_73E118;                           // money of the race (FeFindRowSprite)
int g_seriesTotalA;                     // g_game+0x2E0C0
int g_seriesTotalB;                     // g_game+0x2E0C4
char g_739C60[0x10000];                 // breaker state (FeFindRowSprite reads it at +0x1CD4)
char g_fe_463D49;
int g_5A3400;                           // net result records (count)
char g_5A3180[0x50 * 8];                // net result records (0x50 bytes, +0 id)
// 0x17DC40 BreakerKind (a=AL, b=CL, state=EDX): the real body (src/fx/C_vt_003B122C.cpp), which gives
// FeFindRowSprite's call set-up.
#include "fx/fxtypes.h"
CBreakerState g_breakerState;           // 0x00739C60 (FeFindRowSprite passes it to BreakerKind in EDX)
int BreakerKind(const CBreakerState *state, unsigned char a, unsigned char b)
{
    if (a & 1)
        return 4;
    if (state->m_4fa) {
        if (b & 1)
            return 4;
        if ((a & 4) && (b & 4))
            return 6;
        if ((a & 2) && (b & 2))
            return 5;
        return 9;
    }
    if (a & 4)
        return 6;
    return (a & 2) == 2 ? 5 : 9;
}
// FeFindRowSprite's call takes state in EDX as the game only through the source's RowBreakerKind forceinline
// wrapper (esc44 form). A direct call pushed state; with no effect: noinline, a second call site (plain and
// through ALIGN_UNTRUSTED_CALL), an address escape of the state, g_breakerState instead of a char array,
// a read of state->m_4fa at the stand-in's entry, E6200's provider without ALIGN_PROVIDER, an escape of
// &g_breakerState.

// Harness driver for src/hud/hud_012.cpp.
#include "common/conv.h"
#include "common/pin.h"
#include "score/scoremessage.h"
#include "hud/barwidget.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34
#include "cg1/twod.h"
#include "common/align.h"

UTF16 g_minusSign;
CB3HUDManager g_hudManager;
float g_hudGridBottom, g_hudGridTop;
static void (*volatile g_hudFp)();
volatile int g_hudSink;
const void *volatile g_hudEsc[8];
void *volatile g_escTextBank = &g_textBank;     // esc521 test

// esc512: XMM0-7 clobbers at the end of the real IntToWStr cost 0x585B0 185 -> 190 here; esc514's `extern inline`
// IntToWStr (src, a COMDAT: clobber-all) leaves it at 185.
#include "common/leafclob.h"
#include "../../src/cg1/string/string_001.cpp"   // the real WStrFormat (arg4 in EBX)
#include "hud/strikeout.h"
#include "game/racers.h"
#include "frontend/feicons.h"
#include "game/raceobj.h"
#include "common/xmmparam.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "core/rdataconst.h"
#include "common/litpool.h"             // m31w: the literal pool as the link finds it (0x54D90)
#include "frontend/fesprite.h"
#include "../../src/track/track_006.cpp"

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall UtfSink012(int a, const char *b) { g_hudSink = (int)b + a; }
PIN_FUNC(UtfSink012);
extern inline __declspec(noinline) void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_hudEsc[5] = dst;
    UtfSink012(0, src);
    g_hudSink = size;
    // esc514: a COMDAT (inline, kept out of line) like the game's; replaces esc512's CLOB_XMM_ALL().
}

// 0x243215 sprintf (CRT; cdecl, outside LTCG).
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_hudEsc[6] = buf;
    g_hudEsc[7] = fmt;
    g_hudFp();
    buf[0] = 0;
    return g_hudSink;
}
PIN_FUNC(sprintf);

// CB3HUDComponent's own slots (0x4E1B0, 0x4E2F0), only for the base vtable.
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { g_hudSink = a + b; }
void CB3HUDComponent::Slot2(bool on, int state, int prevState) { g_hudSink = state; }

// StepBarWidget 0x57040 is the real function now (src/hud/hud_012.cpp); its stand-in callees and globals are in
// hud_012.step.cpp. CB3HUDScore::Update (0x58380) calls it.
CB3HUDScore g_barWidget;

CBarGauge g_barGauge;
CBarEntry g_barEntry;

extern "C" __declspec(dllexport) void HarnessEntry(const int *v, UTF16 *d, const UTF16 *f, const UTF16 **u, float dt)
{
    // 0x5735a: value=EAX, dst/fmt on the stack.
    FormatInt(v, d, f);
    // 0x5798d
    FormatIntUnit(v, d, f, u);
    g_barWidget.Update(dt);             // 0x58380 only through the vtable
    SetBarSlot(1, v[0], &g_barWidget);  // 0x584F0 from 0x54A1F (idx = 1, value)
    ALIGN_PROVIDER();                   // 0x57FA0 (the caller of 0x583B0) has an `and esp,-8` frame
    PlaceBarGauge(&g_barGauge, &g_barWidget);
    ShowBarEntry((const UTF16 *)d, &g_barEntry, &g_barWidget, (int)v[1], dt, v[2] != 0);   // 0x57DFB
}

// ---- the driver of from strikeout.cpp (tools/filemerge.py --move) ----
extern const float g_k3A2D54;
extern const float g_k3895C8;
extern const float g_k3A2D50;
extern const float g_k3A69BC = 0.05f;
extern const float g_k3A7950 = 20.0f;
extern const float g_k3A55F8;

static void (*volatile g_fp)();
static volatile int g_sink;
void *volatile harness_escape_strike[] = { &g_game, &g_raceState };

// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
// esc676: CFeTexDict::Free = the real render2d_006.cpp body (r2d6 case file).

// 0x53BE0 / 0x53C90 CB3HUD::GetAlignPos / PivotPos (the real, matching bodies; hidden result in EAX, this on the stack).
CVec2 g_hudAnchors[9];
CVec2 CB3HUD::GetAlignPos(int anchor)
{
    if (anchor == 8)
        return CVec2(0.0f, 0.0f);
    CVec2 size = rectMax - rectMin;
    CVec2 offset = g_hudAnchors[anchor] * size;
    return rectMin + offset;
}
CVec2 CB3HUD::PivotPos(const CVec2 &pivot)
{
    CVec2 size = rectMax - rectMin;
    CVec2 offset = pivot * size;
    return rectMin + offset;
}
// 0x55C90 StrikeIconStart's tables (0x3895E8 / 0x4608F0) and callees.
int g_strikePipLayers[32];
void *volatile harness_escape_strike5[] = { g_strikePipLayers, &g_hudManager, &g_graphicsManager.m_hudWideBar };
// 0x5AA60 CHudSprite::SetPromptText and 0x5C380 StrikeSpriteDraw: the real bodies, in strikeout.settext.cpp (h8d).

// 0x1407B0 CSfxPlayer::PlayAward (this=EAX, three stack arguments, ret 0xC).
void CSfxPlayer::PlayAward(int kind, int award, int extra)
{
    CONV_STACK(kind); CONV_STACK(award); CONV_STACK(extra);
    g_sink = (int)this;
    g_sink = kind + award + extra;
    g_fp();
}
void *volatile harness_escape_strike3[] = { &g_sfx, &g_textBank };

// 0x4E100 CB3HUDComponent::Init: this on the stack, player=EAX, nPools=ECX, 4 ints on the stack (ret 0x14);
// holds an aligned local (the original's frame is realign16: it pads its callers).
static volatile float g_initF;
static volatile int g_initI;
static CVec2 *volatile g_initAl;
static __declspec(noinline) void RegSink(int player, CB3HUDManager *owner, int nPools)
{
    g_initI = player;
    g_initI += (int)owner + nPools;
    g_fp();
}
bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(nSprites);
    CONV_STACK(nTexts);
    CONV_STACK(anchor);
    CONV_STACK(flags);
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

// 0x4E360 CB3HUDComponent::AdjustScalingForSplitScreen (this=EAX; the real one is a loop over the pool records).
void CB3HUDComponent::AdjustScalingForSplitScreen()
{
    g_sink = m_poolId;
    g_fp();
}

// 0x1C6850 CFeTexDict::Alloc and 0x1C1B20 CFeSpriteDef::SetupFontText (+ 0x1C0F50 HudFontTextWidth): the real bodies,
// in strikeout.font.cpp (esc674; the models that were here kept 0x56200 at 18 while it matched in ltcgfull).
void *volatile harness_escape_font[] = { &g_graphicsManager.m_font };     // the game loads its font elsewhere (esc257, from ddc)
// 2D library: texture binding state, 0x1C69C0 Flush2D, D3D SetPalette, 0x1C7430 Draw2DRects (corners=EAX,
// colour=ECX, origin/count/uvs on the stack; an `and esp,-8` frame).
C2DTexture *g_2dTexture, *g_2dBoundTexture;
unsigned int g_2dBatchCount;
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink = (int)palette + stage;
    g_fp();
}
PIN_FUNC(D3DDevice_SetPalette);
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
void *volatile harness_escape_2d[] = { g_2dCorners, g_2dUVs };
int FeTextRectsB(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    CONV_STACK(spr); CONV_STACK(ctx);
    ALIGN_NEED();
    g_sink = (int)spr + (int)ctx;
    g_fp();
    return g_sink;
}
PIN_FUNC(FeTextRectsB);
// 0x1C82E0 Set2DMode (mode=ESI).
// esc676: Set2DMode = the real render2d_006.cpp body (r2d6 case file).

// 0x55150 / 0x54D90: the marker's draw callbacks (cdecl).

// 0x486E0 SinCosVec2: hidden result slot in EAX, two float args on the stack, cdecl (not LTCG-visible here).
// esc516: `extern inline` (a COMDAT copy, as in src) makes the caller treat it as clobber-all, which XmmBusy8()
// used to imitate (the caller 0x56300 reloads its XMM5 after the call).
extern inline __declspec(noinline) CVec4 SinCosVec2(float a, float b)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    r.z = Sin(b);
    r.w = Cos(b);
    return r;
}

// 0x1585A0 IsBonusEvent (cdecl) and the mode link's vtable.
bool IsBonusEvent(unsigned __int64 id) { g_sink = (int)id; g_fp(); return g_sink != 0; }
void CLink::V00() {}
void CLink::V01() {}
void CLink::V02() {}
void CLink::V03() {}
void CLink::V04() {}
void CLink::V05() {}
int  CLink::GetLapCount() { return 0; }
CB3HUDScore g_bar;
static __declspec(noinline) void CallPrepare(int flags, int anchor, int player, int mask)
{
    ALIGN_PROVIDER();
    g_sink = g_bar.Prepare(flags, anchor, player, mask);
}

CStrikePip g_pip;

CB3HUDPrimaryMessage g_strike;
CB3HUDPrimaryMessage *volatile g_strikeV = &g_strike;
bool StrikeStage(CB3HUDPrimaryMessageHandler *icon) { return icon->time > 3.0f; }

// 0x54630 is called from 0x53420 with an aligned frame (it pads).
// 0x54CB0 is called from 0x55C90 (an `and esp,-16` frame): origin=ESI points at a local.
// 0x56200 is called from 0x56300 (an `and esp,-16` frame) with the icon on the stack.
static __declspec(noinline) void CallScore(int score)
{
    g_strike.m_icon.CreateScoreObject(score);
}

static __declspec(noinline) void CallPip(int n, int a, bool b)
{
    CVec2 origin((float)a, (float)n);
    g_pip.Setup(&origin, n, a, b);
}

static __declspec(noinline) void CallInit(int player, int anchor, int flags, int arg)
{
    ALIGN_PROVIDER();
    g_sink = g_strike.Init(player, anchor, flags, arg);
}

extern "C" __declspec(dllexport) void HarnessEntry_strikeout_56DB0(float dt, int i)
{
    CallInit(i, i + 1, i + 2, i + 3);
    CallPrepare(i, i + 4, i + 5, i + 6);
    CallPip(i, i + 1, i > 2);
    CallScore(i);
    g_strikeV->Update(dt);              // 0x54B20 is only reached through the vtable (esc513: a real virtual call;
                                        // the direct calls made Refresh 0x54700 aligned-entry, no `and esp,-8`: 413 -> 354)
    g_strike.UpdateTransition(dt, true, 0, 0);
    g_strike.Slot2(true, i, 0);
    g_sink = (int)g_strike.FindAward();
    g_sink = g_strike.m_icon.IsDone();
    g_sink = (int)&StrikeIconRunning;   // 0x56550: address-taken (stage callback)
    g_strike.m_icon.stage[0] = StrikeIconRunning;
    ALIGN_TAKE(g_alignTaken = (void *)&StrikeIconSlideIn);   // 0x56B30: address-taken (stage callback)
    g_sink = (int)&StrikeIconSpinIn;    // 0x56300: address-taken (stage callback)
    g_sink = (int)&StrikeIconHold;      // 0x56570: address-taken (stage callback)
    g_sink = (int)&StrikeIconBurstOut;  // 0x568A0: address-taken (stage callback)
    g_sink = (int)&StrikeIconFadeOut;   // 0x56CF0: address-taken (stage callback)
    g_sink = (int)&StrikeScoreDraw;     // 0x55400: address-taken (draw callback)
}
void *volatile harness_escape_strike2[] = { &g_hudTextures };
extern "C" int __cdecl _stricmp(const char *a, const char *b) { g_sink = (int)a + (int)b; g_fp(); return g_sink; }

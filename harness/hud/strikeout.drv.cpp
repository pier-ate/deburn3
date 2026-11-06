// Harness driver for src/hud/strikeout.cpp (the award widget's small members).
#include "hud/strikeout.h"
#include "game/racers.h"
#include "frontend/feicons.h"
#include "game/raceobj.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "cg1/twod.h"
#include "hud/barwidget.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "core/rdataconst.h"
extern const float g_k3A2D54 = 0.65f;
extern const float g_k3895C8 = 0.33f;
extern const float g_k3A2D50 = 2.5f;
extern const float g_k3A69BC = 0.05f;
extern const float g_k3A7950 = 20.0f;
extern const float g_k3A55F8 = 0.75f;

static void (*volatile g_fp)();
static volatile int g_sink;

CB3Game g_game;
CRaceState g_raceState;
void *volatile harness_escape_strike[] = { &g_game, &g_raceState };
const SAwardRow g_awardRows[NUM_AWARD_ROWS + 1] = { { 1, 3, 0, 0 } };

// 0x17310 CB3Game::IsShowingReplay (this=EAX, ret AL).
bool CB3Game::IsShowingReplay()
{
    g_sink = (int)this;
    g_fp();
    return g_sink != 0;
}

// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}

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
// 0x584F0 SetBarSlot (the game's registers: idx=EDX, value=ECX, w on the stack, ret 4; callers pass idx=1).
void __fastcall SetBarSlot(int idx, int value, CB3HUDScore *w)
{
    // esc359: the game's leaf shape (hud_012.cpp body, minus the slide constants) instead of an opaque call
    CONV_STACK(w);
    if (w->m_on && w->m_slot[idx] != value) {
        if (w->m_pos < 0.0f)
            w->m_pos = 1.0f;
        w->m_slot[idx] = value;
        int total = 0;
        w->m_total = 0;
        for (int i = 0; i < 2; i++) {
            total += w->m_slot[i];
            w->m_total = total;
        }
    }
}
// 0x55C90 StrikeIconStart's tables (0x3895E8 / 0x4608F0) and callees.
struct StrikeAwardDef { int a; int stages; int type; unsigned char flags; };
StrikeAwardDef g_strikeAwardDefs[17] = { { 1, 1, 0, 0 }, { 4, 2, 1, 2 } };
int g_strikePipLayers[32];
CB3HUDManager g_hudManager;
bool g_hudWideBar;
void *volatile harness_escape_strike5[] = { g_strikeAwardDefs, g_strikePipLayers, &g_hudManager, &g_hudWideBar };
// 0x5A920 FormatTitleText (dst=EAX, src=ECX, size and lastWord on the stack, caller-pop).
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    CONV_STACK(size); CONV_STACK(lastWord);
    g_sink = (int)dst;
    g_sink += *src;
    g_fp();
}
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static volatile float g_promptSinkF;
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_sink = *(int *)font;
    g_sink += *text;
    g_fp();
    g_promptSinkF = *(float *)font;
    g_promptSinkF = *(float *)font + 1.0f;
    g_promptSinkF = *(float *)font + 2.0f;
    g_promptSinkF = *(float *)font + 3.0f;
    g_promptSinkF = *(float *)font + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_sink; i++)
        g_fp();
}

// 0x1407B0 CSfxPlayer::PlayAward (this=EAX, three stack arguments, ret 0xC).
CSfxPlayer g_sfx;
CTextBank *g_textBank;
void CSfxPlayer::PlayAward(int kind, int award, int extra)
{
    CONV_STACK(kind); CONV_STACK(award); CONV_STACK(extra);
    g_sink = (int)this;
    g_sink = kind + award + extra;
    g_fp();
}
void *volatile harness_escape_strike3[] = { &g_sfx, &g_textBank };

// CB3HUDComponent's own slots (0x4E1B0, 0x4E2F0), only for the base vtable.
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { g_sink = a + b; }
void CB3HUDComponent::Slot2(bool on, int state, int prevState) { g_sink = state; }

// 0x5C380: the award sprite's draw callback (cdecl).
void StrikeSpriteDraw(CHudSprite *spr, void *ctx) { ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ g_sink = (int)spr + (int)ctx; }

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

// 0x1C6850 CFeTexDict::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4); a leaf.
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    g_sink = layer << (int)this;        // this=ECX (shift count)
    return (CFeSpriteDef *)(layer * 4 + parent);
}

// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
struct CGlyph
{
    float  advance;     // 0x00
    char   pad04[0x10 - 4];
    float  left;        // 0x10
    char   pad14[0x18 - 0x14];
    float  width;       // 0x18
    unsigned short ch;  // 0x1C
    char   pad1e[2];
};
struct CFontGlyphs
{
    char    pad[0x1C];
    CGlyph *end;        // 0x1C
    CGlyph *hash[128];  // 0x20
};
struct CFontScale
{
    char  pad[8];
    float scale;        // 0x08
};
static CGlyph *FindGlyph(CFontGlyphs *f, unsigned short c)
{
    CGlyph *g = f->hash[c & 0x7F];
    while (g->ch != c && g != f->end)
        g++;
    return g;
}
static float MeasureFontText(CFont *font, const unsigned short *text)
{
    CFontGlyphs *f = (CFontGlyphs *)font;
    CGlyph *g = FindGlyph(f, *text);
    float w = 0.0f - g->left;
    for (text++; *text; text++) {
        w = g->width + w;
        g = FindGlyph(f, *text);
    }
    return (g->left + g->advance + w) * ((CFontScale *)font)->scale;
}
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw drawFn, float height)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(colour);
    CONV_STACK(text);
    CONV_STACK(drawFn);
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&m_28 = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = drawFn;
    // The real 0x1C1B20 writes XMM0-XMM3: 0x56200 keeps its zero in XMM4 across the call (R8).
    XmmBusy4();
}
CFont *g_font;
void *volatile harness_escape_font[] = { &g_font };     // the game loads its font elsewhere (esc257, from ddc)
// 2D library: texture binding state, 0x1C69C0 Flush2D, D3D SetPalette, 0x1C7430 Draw2DRects (corners=EAX,
// colour=ECX, origin/count/uvs on the stack; an `and esp,-8` frame).
C2DTexture *g_2dTexture, *g_2dBoundTexture;
unsigned int g_2dBatchCount;
void Flush2D() { g_fp(); }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink = (int)palette + stage;
    g_fp();
}
PIN_FUNC(D3DDevice_SetPalette);
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_sink = (int)corners;
    g_rectsColourShift <<= (int)colour;
    g_fp();
    g_sink = (int)origin + count + (int)uvs;
}
// 0x1C4FA0 FeTextRectsB (both on the stack; an 8-aligned frame): the rect count, corners/UVs in the 2D arrays.
#include "frontend/fesprite.h"
CVec2 g_2dCorners[508], g_2dUVs[508];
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
void Set2DMode(int mode)
{
    g_sink = mode;
    g_fp();
    g_sink += mode;
}

// 0x55150 / 0x54D90: the marker's draw callbacks (cdecl).

static __declspec(noinline) void XmmBusy8()
{
    __asm xorps xmm0, xmm0
    __asm xorps xmm1, xmm1
    __asm xorps xmm2, xmm2
    __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4
    __asm xorps xmm5, xmm5
    __asm xorps xmm6, xmm6
    __asm xorps xmm7, xmm7
}
// 0x486E0 SinCosVec2: hidden result slot in EAX, two float args on the stack, cdecl (not LTCG-visible here).
CVec4 SinCosVec2(float a, float b)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    r.z = Sin(b);
    r.w = Cos(b);
    XmmBusy8();     // the caller (0x56300) reloads its XMM5 after the call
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

void CB3HUDScore::Update(float dt) { ASM_OPAQUE();   /* esc35: original is opaque (calls asm, tools/standinaudit.py) */ g_sink = (int)dt; }     // keeps the vtable linkable (0x58380)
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

extern "C" __declspec(dllexport) void HarnessEntry(float dt, int i)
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

// 0x2DDF0 CTexDict::Find: the real (matching) body; the HUD texture dictionary.
#include "../../src/track/track_006.cpp"
CTexDict *g_hudTextures;
void *volatile harness_escape_strike2[] = { &g_hudTextures };
extern "C" int __cdecl _stricmp(const char *a, const char *b) { g_sink = (int)a + (int)b; g_fp(); return g_sink; }

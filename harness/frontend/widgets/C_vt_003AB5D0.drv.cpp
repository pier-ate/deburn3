// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/C_vt_003AB5D0.cpp.
#define FE_WIDGETMGR
// esc676: no FE_ALLOC: CFeTexDict::Alloc is the real render2d_006.cpp body (C_vt_003AB5D0.r2d6.cpp)
#include "widget_standins.h"
#include "../../../src/frontend/render/render_001.cpp"      // the real CFeSpriteDef::SetupButton

extern const float g_k3A35C4 = 24.0f;   // .rdata object at 0x3A35C4 (rdataconst.h)
CFont *g_font;
// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
// Real shape (widget_standins.h FE_FONTTEXT) but clobbering XMM0-XMM3 like the original.
static __declspec(noinline) float MeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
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
    this->draw = draw;
    __asm xorps xmm3, xmm3
}
static void DrawStub(CFeSpriteDef *spr, void *ctx) { g_feSink[0] = (int)spr; }
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawStub, DrawStub };
PFN_FeSpriteDraw const g_2dTextDrawB[] = { DrawStub, DrawStub };

CFeTexDict g_feTexDict;
CTextBank *g_textBank;
CFeFade    g_feFade;
CVec4      g_feFadeColour2;
CVec4      g_feWhite;
CVec2      g_feButtonSizes[16];
CVec2      g_feLayoutPos[8];
// p194: render_001.cpp now also holds DrawFeButtonSprite and the glyph UV set-up: stand-ins for what they use.
CVec2      g_feGlyphSizeA[16], g_feGlyphPosA[16], g_feGlyphSizeB[16], g_feGlyphPosB[16];
CFeUvRect  g_feGlyphUvA[16], g_feGlyphUvB[16];
C2DTexture *g_feButtonTexture;
C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette) { g_feSink[2] = (int)palette + stage; g_feClob(); }
// esc676: Draw2DRects = the real render2d_006.cpp body (r2d6 case file).
void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx) { g_feSink[3] = (int)spr; }   // 0x1C51A0


// Callees of 0xD4700 (not decompiled yet): stand-ins shaped to the original conventions.
#include "../../common/xmmparam.h"
#include "frontend/online/onlinefe.h"
#include "cg1/buddyclient.h"
int   g_feScreenPhase;
float g_fe_557A60;
CBuddyClient g_buddyClient;
void *volatile g_feEscapeB[] = { &g_feScreenPhase, &g_fe_557A60, &g_buddyClient };
static volatile float g_feFsA, g_feFsB;
float g_fe_57131c, g_fe_571318, g_fe_57134c, g_fe_571394, g_fe_571348, g_fe_571368;
float g_hintScale[11];
// 0xF24A0 CFeSpriteDef::SetupFlagBox: the real body comes with render_001.cpp (match_m1), and so does its draw
// callback DrawFeFlagBox 0xF2570 since p560 promoted it out of B3_MVP; its data is defined here.
float g_feFlagBoxSize = 32.0f;          // 0x00572428
// DrawFeFlagBox's data (render_001.cpp declares them; their own harness leaves them unresolved)
C2DTexture *g_feFlagBoxTexture;
CVec2 g_feFlagUv0[2], g_feFlagUv1[2], g_feFlagUv2[2], g_feFlagUv3[2];
CVec2 g_feFlagCellK0, g_feFlagCellK1, g_feFlagCellK2, g_feFlagCellK3;
CVec4 g_feFadeColour3;
float g_fe_57132c;
// 0x1BE4E0 / 0x1BE530 / 0x1BE580: this=EDI, caller-pop, return a bool.
// Shaped like the real bodies (online_008.cpp): m_ref re-read after every roster call keeps this in EDI.
static void *(*volatile g_buddyRoster)(void *ref, int i);
static int (*volatile g_buddyTestA)(void *e);
static int (*volatile g_buddyTestB)(void *e);
static int (*volatile g_buddyTestC)(void *e);
bool CBuddyClient::HasMessages()
{
    if (!m_connected)
        return false;
    int i = 0;
    for (void *e = g_buddyRoster(m_ref, i); e; e = g_buddyRoster(m_ref, ++i))
        if (g_buddyTestA(e) > 0)
            return true;
    return false;
}
bool CBuddyClient::HasInvites()
{
    if (!m_connected)
        return false;
    int i = 0;
    for (void *e = g_buddyRoster(m_ref, i); e; e = g_buddyRoster(m_ref, ++i))
        if (g_buddyTestB(e) == 1)
            return true;
    return false;
}
bool CBuddyClient::HasGameInvites()
{
    if (!m_connected)
        return false;
    int i = 0;
    for (void *e = g_buddyRoster(m_ref, i); e; e = g_buddyRoster(m_ref, ++i)) {
        unsigned f = g_buddyTestC(e);
        if ((f & 0x400000) && !(f & 8))
            return true;
    }
    return false;
}

void BuildPromptLabelFlag(CB3PromptsComponent *w, bool flag);
void BuildPromptLabelLeft(CB3PromptsComponent *w);
void BuildPromptLabelAlt(CB3PromptsComponent *w);
void BuildPromptLabelRight(CB3PromptsComponent *w);

CB3PromptsComponent g_widget;
// 0xD4C80 keeps the plain thiscall (this=ECX) at both of its call sites in the game. w48j: NOT pinned any more: the
// game never takes its address, and a pinned (address-taken) function is not entry-aligned for LTCG, so it lost the
// game's `push ebp; mov ebp,esp` frame (alignscan.py 0xD4C80: EBP frame without `and esp`); conv still SAME.
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_57132c, g_fe_571394, g_fe_57131c
void *volatile g_feEscape5D0[] = { &g_feTexDict, &g_feTexDict.m_textureId, &g_textBank, &g_feFade, &g_feFadeColour2,
                                   &g_feLayoutPos, &g_fe_571318, &g_fe_57134c,
                                   &g_fe_571348, &g_fe_571368 };

extern "C" __declspec(dllexport) void HarnessEntry(unsigned __int64 flags, int c)
{
    BuildPromptLabelFlag(&g_widget, false);
    BuildPromptLabelLeft(&g_widget);
    BuildPromptLabelAlt(&g_widget);
    BuildPromptLabelRight(&g_widget);
    g_widget.Func_D5DA0(flags, c);
    g_widget.Func_D4700(flags, c);
}

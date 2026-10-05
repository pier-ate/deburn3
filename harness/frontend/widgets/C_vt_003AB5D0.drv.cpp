// Harness driver for src/frontend/widgets/C_vt_003AB5D0.cpp.
#define FE_WIDGETMGR
#define FE_ALLOC
#include "widget_standins.h"
#include "../../../src/frontend/render/render_001.cpp"      // the real CFeSpriteDef::SetupButton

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
int        g_feTextureId;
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
void Flush2D() { g_feClob(); }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette) { g_feSink[2] = (int)palette + stage; g_feClob(); }
void Draw2DRects(const CVec2 *corners, const C2DColour *colour, const CVec2 *origin, int count, const CVec2 *uvs)
{
    g_feSink[2] = (int)corners + (int)colour + (int)origin + count + (int)uvs;
    g_feClob();
}
void DrawFeTextCB(CFeSpriteDef *spr, void *ctx) { g_feSink[3] = (int)spr; }

void C_vt_003AB5D0::Slot0(int arg) { g_feClob(); }
void C_vt_003AB5D0::Release() { g_feClob(); }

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
// 0xF24A0 CFeSpriteDef::SetupFlagBox: this=EAX, pivot=ESI, anchor=EDI, flags on the stack, ret 4; `and esp,-16` frame.
void CFeSpriteDef::SetupFlagBox(const CVec2 *anchor, const CVec2 *pivot, int flags)
{
    CONV_STACK(flags);
    CVec4 keep; keep.x = 1.0f; keep.y = 2.0f;
    g_feSink[8] = (int)&keep;
    g_feSink[1] <<= g_feSink[2];        // busy ECX at entry: this goes to EAX
    char *self = (char *)this;
    self[0x20] = 0;
    self[0x21] = 0;
    self[0x22] = 0;
    self[0x23] = 0;
    g_feClob();
    g_feSink[9] = (int)pivot->x;
    g_feSink[10] = (int)anchor->y;
    g_feSink[11] = flags;
    g_feSink[12] = (int)pivot->y;
    g_feSink[13] = (int)anchor->x;
    g_feSink[14] = (int)pivot->x;
}
float g_fe_57132c;
// 0x1BE4E0 / 0x1BE530 / 0x1BE580: this=EDI, caller-pop, return a bool.
bool CBuddyClient::HasMessages() { g_feClob(); return *(volatile bool *)this; }
bool CBuddyClient::HasInvites() { g_feClob(); return *((volatile bool *)this + 1); }
bool CBuddyClient::HasGameInvites() { g_feClob(); return *((volatile bool *)this + 2); }

void BuildPromptLabelFlag(C_vt_003AB5D0 *w, bool flag);
void BuildPromptLabelLeft(C_vt_003AB5D0 *w);
void BuildPromptLabelAlt(C_vt_003AB5D0 *w);
void BuildPromptLabelRight(C_vt_003AB5D0 *w);

C_vt_003AB5D0 g_widget;
void *volatile g_feEscape5D0[] = { &g_feTexDict, &g_feTextureId, &g_textBank, &g_feFade, &g_feFadeColour2,
                                   &g_feButtonSizes, &g_feLayoutPos, &g_fe_57131c, &g_fe_571318, &g_fe_57134c,
                                   &g_fe_571394, &g_fe_571348, &g_fe_571368, &g_hintScale, &g_fe_57132c };

extern "C" __declspec(dllexport) void HarnessEntry(int a, int b, int c)
{
    BuildPromptLabelFlag(&g_widget, false);
    BuildPromptLabelLeft(&g_widget);
    BuildPromptLabelAlt(&g_widget);
    BuildPromptLabelRight(&g_widget);
    g_widget.Func_D5DA0(a, b, c);
    g_widget.Func_D4700(a, b, c);
}

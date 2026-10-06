// Harness driver for src/frontend/widgets/C_vt_003AB490.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#include "widget_standins.h"
#include "common/align.h"
#include "frontend/fetitle.h"
#include "frontend/C_vt_003AB5D8.h"
#include "cg1/fenode.h"
#include "audio/sfxplayer.h"
#include "frontend/screens_026.h"

int g_feTextureId;
void C_vt_003AB490::Slot0(int arg) { g_feClob(); }   // elsewhere in the TU
C_vt_003AB490 g_widget;


CFont *g_font;
char g_feCameraTarget[16];
CVec4 g_feTextColour, g_feTextColour2;
CSfxPlayer g_sfx;
CTexture *g_feTexture46468C[4];
void *volatile g_esc490[] = { g_feCameraTarget, &g_feTextColour, &g_feTextColour2, &g_sfx, g_feTexture46468C,
                              &g_font };
C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
CVec2 g_2dCorners[508], g_2dUVs[508];
void Flush2D() { g_feClob(); }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette) { g_feSink[2] = (int)palette + stage; g_feClob(); }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7710: pts=EAX, colour=ECX, origin/count/uvs on the stack.
static void *volatile g_esc2;
void Draw2DTexturedStrip(const CVec2 *pts, const CVec4 *colour, const CVec2 *origin, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_esc2 = (void *)pts;
    g_esc2 = (void *)colour;
    g_feClob();
    g_esc2 = (void *)origin;
    g_esc2 = (void *)uvs;
    g_esc2 = (void *)count;
}
void FeTitleBackDraw(CFeSpriteDef *spr, void *ctx) { g_feSink[6] = (int)spr; }

// 0x1C0F50: font=EDI, text=EDX, XMM0; a leaf that keeps XMM2 (the real shape).
__declspec(noinline) float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
// 0xF68E0 CFeSprite::SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX.
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(colour); CONV_STACK(colour2); CONV_STACK(height);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_feSink[14] = (int)text;
    g_feSink[15] = (int)pivot;
    g_feClob();
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}
// 0x1412B0 CSfxPlayer::PlayMedal: this=ESI, medal=EAX, ding=CL; a leaf-ish function that keeps ESI.
void CSfxPlayer::PlayMedal(int medal, bool ding)
{
    g_feSink[10] = medal;
    g_feSink[11] = ding;
    g_feClob();
    m_started = true;
    g_feSink[12] = m_enabled;
}

static CFeTitleSprite *volatile g_titleSpr;
// 0xC8F10 (both on the stack, ret 8; 8-aligned frame): it also sets the backdrop and arrow quads up.
void __stdcall FeTitleSetStyle(C_vt_003AB490 *w, int style)
{
    CONV_STACK(w);
    CONV_STACK(style);
    // Globals, not CVec2 locals: a vector local in this stand-in would limit SetupFull to two scratch-register
    // parameters (ltcg-conventions.md R11; the game passes this, pivot and anchor in EAX, ECX, EDX).
    static CVec2 anchor(1.0f, 2.0f);
    static CVec2 pivot(0.0f, 0.0f);
    static CVec2 size(3.0f, 4.0f);
    g_feClob();
    g_titleSpr->SetupFull(&anchor, &pivot);
    g_titleSpr->SetupArrow(&anchor, &pivot, &size, (const CVec4 *)g_feCameraTarget, g_feTexture46468C[style],
                           0.0f);
    g_feSink[2] = style + (int)w;
}


// FeTitleApplyStyle (0xC8CD0) callees and globals.
#include "core/textbank.h"
#include "net/netsession_min.h"
#include "game/racers.h"
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord);   // 0x5A920
void __stdcall FeTitleApplyStyle(C_vt_003AB490 *w, int style);                     // 0xC8CD0
CTextBank *g_textBank;
extern "C" char g_netSessionStorage[0x31000];   // no vtable of CLobbyClient wanted
char g_netSessionStorage[0x31000];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CRaceState g_raceState;
UTF16 *g_feTextHeap;
bool g_fe_5A3759;
void *volatile g_escApply[] = { &g_textBank, &g_netSession, &g_raceState, &g_feTextHeap, &g_fe_5A3759 };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    ALIGN_PROVIDER();
    g_widget.SetText(g_feSink[4], (const unsigned short *)g_feSink[5]);
    g_widget.SetArrow(g_feSink[7], (short)g_feSink[8]);
    Func_C8A60(g_feSink[9], &g_widget);
    FeTitleApplyStyle(&g_widget, g_feSink[10]);
}

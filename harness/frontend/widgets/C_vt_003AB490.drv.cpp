// Harness driver for src/frontend/widgets/C_vt_003AB490.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#define FE_TITLETEXT_GAMEBODY   // esc282
#include "widget_standins.h"
#include "common/align.h"
#include "frontend/fetitle.h"
#include "frontend/C_vt_003AB5D8.h"
#include "cg1/fenode.h"
#include "audio/sfxplayer.h"
#include "frontend/screens_026.h"

int g_gameMode, g_gameSubMode;
// g_k3A1248 (FeArrowDraw's pi/180), g_k3A7964 (FeTitleApplyStyle's title x) and g_k3A2928: C_vt_003AB490.consts.nogl.cpp.
void *g_feCurrentScreen;
char g_feScr_559680[4];
char g_feScr_55A2A4[4];
char g_feScr_55A388[4];
char g_feScr_55C624[4];
char g_feScr_55A394[4];
char g_feScr_55A3C0[4];
char g_feScr_55A3F8[4];
char g_feScr_55A408[4];
char g_feScr_55A420[4];
char g_feScr_55A430[4];
char g_feScr_55AB60[4];
char g_feScr_55AB68[4];
char g_feScr_55AB74[4];
char g_feScr_55AB9C[4];
char g_feScr_55ABA0[4];
char g_feScr_55ABC4[4];
char g_feScr_55ABEC[4];
char g_feScr_55AC44[4];
char g_feScr_55AC80[4];
char g_feScr_55B650[4];
char g_feScr_55B6B0[4];
char g_feScr_55B6B4[4];
char g_feScr_55CBA0[4];
char g_feScr_55DF50[4];
char g_feScr_55DF8C[4];
char g_feScr_55E07C[4];
char g_feScr_55E0B0[4];
char g_feScr_55FBD0[4];
char g_feScr_55FBDC[4];
char g_feScr_55FF70[4];
char g_feScr_55FFCC[4];
char g_feScr_55FFEC[4];
char g_feScr_56014C[4];
char g_feScr_560184[4];
char g_feScr_5601B0[4];
char g_feScr_5601D0[4];
char g_feScr_561100[4];
char g_feScr_562890[4];
char g_feScr_5628A8[4];
char g_feScr_5628E0[4];
char g_feScr_564230[4];
char g_feScr_564284[4];
char g_feScr_564438[4];
char g_feScr_564490[4];
char g_feScr_564900[4];
char g_feScr_565008[4];
char g_feScr_56500C[4];
char g_feScr_565010[4];
char g_feScr_565060[4];
char g_feScr_565130[4];
char g_feScr_565D50[4];
char g_feScr_5663B0[4];
char g_feScr_55B6D0[4];
char g_feScr_559648[4];
char g_feScr_55C694[4];
char g_feScr_55A070[4];
char g_feScr_55BD98[4];
char g_feScr_55C460[4];
char g_feScr_55C524[4];
char g_feScr_559ED0[4];
char g_feScr_5595A4[4];
void *volatile g_escScr[] = {g_feScr_559680,g_feScr_55A2A4,g_feScr_55A388,g_feScr_55C624,g_feScr_55A394,g_feScr_55A3C0,g_feScr_55A3F8,g_feScr_55A408,g_feScr_55A420,g_feScr_55A430,g_feScr_55AB60,g_feScr_55AB68,g_feScr_55AB74,g_feScr_55AB9C,g_feScr_55ABA0,g_feScr_55ABC4,g_feScr_55ABEC,g_feScr_55AC44,g_feScr_55AC80,g_feScr_55B650,g_feScr_55B6B0,g_feScr_55B6B4,g_feScr_55CBA0,g_feScr_55DF50,g_feScr_55DF8C,g_feScr_55E07C,g_feScr_55E0B0,g_feScr_55FBD0,g_feScr_55FBDC,g_feScr_55FF70,g_feScr_55FFCC,g_feScr_55FFEC,g_feScr_56014C,g_feScr_560184,g_feScr_5601B0,g_feScr_5601D0,g_feScr_561100,g_feScr_562890,g_feScr_5628A8,g_feScr_5628E0,g_feScr_564230,g_feScr_564284,g_feScr_564438,g_feScr_564490,g_feScr_564900,g_feScr_565008,g_feScr_56500C,g_feScr_565010,g_feScr_565060,g_feScr_565130,g_feScr_565D50,g_feScr_5663B0,g_feScr_55B6D0,g_feScr_5595A4,g_feScr_559648,g_feScr_55C694,g_feScr_55A070,g_feScr_55BD98,g_feScr_55C460,g_feScr_55C524,g_feScr_559ED0,g_feScr_5595A4};
CB3HeadingComponent g_widget;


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
// FeTitleBackDraw's colours, arc size and arc texture (written by the game's front-end set-up elsewhere).
CVec4 g_feBackdropColour, g_fePanelColourA, g_fePanelColourB, g_fe_407250;
CVec2 g_fe_407240;
CTexture *g_feTitleArcTexture;
void *volatile g_escBackDraw[] = { &g_feBackdropColour, &g_fePanelColourA, &g_fePanelColourB,
                                   /* esc284: g_fe_407250/407240 unescaped (game W0 A0) */ &g_feTitleArcTexture, g_2dCorners };
void Flush2D() { g_feClob(); }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette) { g_feSink[2] = (int)palette + stage; g_feClob(); }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7710: pts=EAX, colour=ECX, origin/count/uvs on the stack; the game's declaration order (esc99/esc100:
// pts stored first, colour pinned to ECX by a shift count).
static void *volatile g_esc2;
int g_stripColourShift, g_flatColourShift;
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_esc2 = (void *)pts;
    g_stripColourShift <<= (int)colour;
    g_feClob();
    g_esc2 = (void *)origin;
    g_esc2 = (void *)uvs;
    g_esc2 = (void *)count;
}
#include "common/pin.h"
// 0x1C7C90 Draw2DStrip: pts=EAX, colour=ECX, origin and count on the stack, caller-pop.
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count)
{ ASM_OPAQUE();
    CONV_STACK(origin); CONV_STACK(count);
    ALIGN_NEED();
    g_feSink[31] = (int)pts;
    g_flatColourShift <<= (int)colour;
    g_feClob();
    g_feClob();
    g_feSink[29] = (int)origin + count;
}
// 0x1C7EC0 DrawFeColouredQuad: corners=EAX, origin/count/colours on the stack.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours)
{ ASM_OPAQUE();
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(colours);
    g_feSink[26] = (int)corners; g_feClob(); g_feSink[27] = (int)origin + (int)colours + count;
}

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



// FeTitleApplyStyle (0xC8CD0) callees and globals.
#include "core/textbank.h"
#include "net/netsession_min.h"
#include "game/racers.h"
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord);   // 0x5A920
void __stdcall FeTitleApplyStyle(CB3HeadingComponent *w, int style);                     // 0xC8CD0
// 0xC8F10 FeTitleSetStyle: frontend/widgetmgr.h
CTextBank *g_textBank;
extern "C" char g_netSessionStorage[0x31000];   // no vtable of CLobbyClient wanted
char g_netSessionStorage[0x31000];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CRaceState g_raceState;
UTF16 *g_feTextHeap;
bool g_fe_5A3759;
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escApply[] = { &g_textBank, &g_netSession, &g_raceState, &g_fe_5A3759, &g_feTextHeap };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    w->Slot0(g_feSink[12]);
    ALIGN_PROVIDER();
    g_widget.SetText(g_feSink[4], (const unsigned short *)g_feSink[5]);
    g_widget.SetArrow(g_feSink[7], (short)g_feSink[8]);
    Func_C8A60(g_feSink[9], &g_widget);
    FeTitleApplyStyle(&g_widget, g_feSink[10]);
    FeTitleSetStyle(&g_widget, g_feSink[11]);
}

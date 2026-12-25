// Harness driver for src/frontend/widgets/C_vt_003AB490.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#define FE_WIDGETMGR
// esc676: no FE_FEFREE / FE_ALLOC: CFeTexDict::Free / Alloc are the real render2d_006.cpp bodies (C_vt_003AB490.r2d6.cpp)
#define FE_FREEROOT
#define FE_TITLETEXT_GAMEBODY   // esc282
#include "core/inobject.h"
#include "widget_standins.h"
#include "common/align.h"
#include "frontend/fetitle.h"
#include "frontend/C_vt_003AB5D8.h"
#include "cg1/fenode.h"
#include "audio/sfxplayer.h"
#include "frontend/screens_026.h"

#define g_gameSubMode IN_OBJECT(g_eventRequest, 0x8, int *)  // 0x00463AF8
// g_k3A1248 (FeArrowDraw's pi/180), g_k3A7964 (FeTitleApplyStyle's title x) and g_k3A2928: C_vt_003AB490.consts.nogl.cpp.
void *g_feCurrentScreen;
#define g_feScr_559680 IN_OBJECT(g_screenMgr, 0x2f0, char (*)[4])  // 0x00559680
#define g_feScr_55A2A4 IN_OBJECT(g_screenMgr, 0xf14, char (*)[4])  // 0x0055A2A4
#define g_feScr_55A388 IN_OBJECT(g_screenMgr, 0xff8, char (*)[4])  // 0x0055A388
#define g_feScr_55C624 IN_OBJECT(g_screenMgr, 0x3294, char (*)[4])  // 0x0055C624
#define g_feScr_55A394 IN_OBJECT(g_screenMgr, 0x1004, char (*)[4])  // 0x0055A394
#define g_feScr_55A3C0 IN_OBJECT(g_screenMgr, 0x1030, char (*)[4])  // 0x0055A3C0
#define g_feScr_55A3F8 IN_OBJECT(g_screenMgr, 0x1068, char (*)[4])  // 0x0055A3F8
#define g_feScr_55A408 IN_OBJECT(g_screenMgr, 0x1078, char (*)[4])  // 0x0055A408
#define g_feScr_55A420 IN_OBJECT(g_screenMgr, 0x1090, char (*)[4])  // 0x0055A420
#define g_feScr_55A430 IN_OBJECT(g_screenMgr, 0x10a0, char (*)[4])  // 0x0055A430
#define g_feScr_55AB60 IN_OBJECT(g_screenMgr, 0x17d0, char (*)[4])  // 0x0055AB60
#define g_feScr_55AB68 IN_OBJECT(g_screenMgr, 0x17d8, char (*)[4])  // 0x0055AB68
#define g_feScr_55AB74 IN_OBJECT(g_screenMgr, 0x17e4, char (*)[4])  // 0x0055AB74
#define g_feScr_55AB9C IN_OBJECT(g_screenMgr, 0x180c, char (*)[4])  // 0x0055AB9C
#define g_feScr_55ABA0 IN_OBJECT(g_screenMgr, 0x1810, char (*)[4])  // 0x0055ABA0
#define g_feScr_55ABC4 IN_OBJECT(g_screenMgr, 0x1834, char (*)[4])  // 0x0055ABC4
#define g_feScr_55ABEC IN_OBJECT(g_screenMgr, 0x185c, char (*)[4])  // 0x0055ABEC
#define g_feScr_55AC44 IN_OBJECT(g_screenMgr, 0x18b4, char (*)[4])  // 0x0055AC44
#define g_feScr_55AC80 IN_OBJECT(g_screenMgr, 0x18f0, char (*)[4])  // 0x0055AC80
#define g_feScr_55B650 IN_OBJECT(g_screenMgr, 0x22c0, char (*)[4])  // 0x0055B650
#define g_feScr_55B6B0 IN_OBJECT(g_screenMgr, 0x2320, char (*)[4])  // 0x0055B6B0
#define g_feScr_55B6B4 IN_OBJECT(g_screenMgr, 0x2324, char (*)[4])  // 0x0055B6B4
#define g_feScr_55CBA0 IN_OBJECT(g_screenMgr, 0x3810, char (*)[4])  // 0x0055CBA0
#define g_feScr_55DF50 IN_OBJECT(g_screenMgr, 0x4bc0, char (*)[4])  // 0x0055DF50
#define g_feScr_55DF8C IN_OBJECT(g_screenMgr, 0x4bfc, char (*)[4])  // 0x0055DF8C
#define g_feScr_55E07C IN_OBJECT(g_screenMgr, 0x4cec, char (*)[4])  // 0x0055E07C
#define g_feScr_55E0B0 IN_OBJECT(g_screenMgr, 0x4d20, char (*)[4])  // 0x0055E0B0
#define g_feScr_55FBD0 IN_OBJECT(g_screenMgr, 0x6840, char (*)[4])  // 0x0055FBD0
#define g_feScr_55FBDC IN_OBJECT(g_screenMgr, 0x684c, char (*)[4])  // 0x0055FBDC
#define g_feScr_55FF70 IN_OBJECT(g_screenMgr, 0x6be0, char (*)[4])  // 0x0055FF70
#define g_feScr_55FFCC IN_OBJECT(g_screenMgr, 0x6c3c, char (*)[4])  // 0x0055FFCC
#define g_feScr_55FFEC IN_OBJECT(g_screenMgr, 0x6c5c, char (*)[4])  // 0x0055FFEC
#define g_feScr_56014C IN_OBJECT(g_screenMgr, 0x6dbc, char (*)[4])  // 0x0056014C
#define g_feScr_560184 IN_OBJECT(g_screenMgr, 0x6df4, char (*)[4])  // 0x00560184
#define g_feScr_5601B0 IN_OBJECT(g_screenMgr, 0x6e20, char (*)[4])  // 0x005601B0
#define g_feScr_5601D0 IN_OBJECT(g_screenMgr, 0x6e40, char (*)[4])  // 0x005601D0
#define g_feScr_561100 IN_OBJECT(g_screenMgr, 0x7d70, char (*)[4])  // 0x00561100
#define g_feScr_562890 IN_OBJECT(g_screenMgr, 0x9500, char (*)[4])  // 0x00562890
#define g_feScr_5628A8 IN_OBJECT(g_screenMgr, 0x9518, char (*)[4])  // 0x005628A8
#define g_feScr_5628E0 IN_OBJECT(g_screenMgr, 0x9550, char (*)[4])  // 0x005628E0
#define g_feScr_564230 IN_OBJECT(g_screenMgr, 0xaea0, char (*)[4])  // 0x00564230
#define g_feScr_564284 IN_OBJECT(g_screenMgr, 0xaef4, char (*)[4])  // 0x00564284
#define g_feScr_564438 IN_OBJECT(g_screenMgr, 0xb0a8, char (*)[4])  // 0x00564438
#define g_feScr_564490 IN_OBJECT(g_screenMgr, 0xb100, char (*)[4])  // 0x00564490
#define g_feScr_564900 IN_OBJECT(g_screenMgr, 0xb570, char (*)[4])  // 0x00564900
#define g_feScr_565008 IN_OBJECT(g_screenMgr, 0xbc78, char (*)[4])  // 0x00565008
#define g_feScr_56500C IN_OBJECT(g_screenMgr, 0xbc7c, char (*)[4])  // 0x0056500C
#define g_feScr_565010 IN_OBJECT(g_screenMgr, 0xbc80, char (*)[4])  // 0x00565010
#define g_feScr_565060 IN_OBJECT(g_screenMgr, 0xbcd0, char (*)[4])  // 0x00565060
#define g_feScr_565130 IN_OBJECT(g_screenMgr, 0xbda0, char (*)[4])  // 0x00565130
#define g_feScr_565D50 IN_OBJECT(g_screenMgr, 0xc9c0, char (*)[4])  // 0x00565D50
#define g_feScr_5663B0 IN_OBJECT(g_screenMgr, 0xd020, char (*)[4])  // 0x005663B0
#define g_feScr_55B6D0 IN_OBJECT(g_screenMgr, 0x2340, char (*)[4])  // 0x0055B6D0
#define g_feScr_559648 IN_OBJECT(g_screenMgr, 0x2b8, char (*)[4])  // 0x00559648
#define g_feScr_55C694 IN_OBJECT(g_screenMgr, 0x3304, char (*)[4])  // 0x0055C694
#define g_feScr_55A070 IN_OBJECT(g_screenMgr, 0xce0, char (*)[4])  // 0x0055A070
#define g_feScr_55BD98 IN_OBJECT(g_screenMgr, 0x2a08, char (*)[4])  // 0x0055BD98
#define g_feScr_55C460 IN_OBJECT(g_screenMgr, 0x30d0, char (*)[4])  // 0x0055C460
#define g_feScr_55C524 IN_OBJECT(g_screenMgr, 0x3194, char (*)[4])  // 0x0055C524
#define g_feScr_559ED0 IN_OBJECT(g_screenMgr, 0xb40, char (*)[4])  // 0x00559ED0
#define g_feScr_5595A4 IN_OBJECT(g_screenMgr, 0x214, char (*)[4])  // 0x005595A4
void *volatile g_escScr[] = {g_feScr_559680,g_feScr_55A2A4,g_feScr_55A388,g_feScr_55C624,g_feScr_55A394,g_feScr_55A3C0,g_feScr_55A3F8,g_feScr_55A408,g_feScr_55A420,g_feScr_55A430,g_feScr_55AB60,g_feScr_55AB68,g_feScr_55AB74,g_feScr_55AB9C,g_feScr_55ABA0,g_feScr_55ABC4,g_feScr_55ABEC,g_feScr_55AC44,g_feScr_55AC80,g_feScr_55B650,g_feScr_55B6B0,g_feScr_55B6B4,g_feScr_55CBA0,g_feScr_55DF50,g_feScr_55DF8C,g_feScr_55E07C,g_feScr_55E0B0,g_feScr_55FBD0,g_feScr_55FBDC,g_feScr_55FF70,g_feScr_55FFCC,g_feScr_55FFEC,g_feScr_56014C,g_feScr_560184,g_feScr_5601B0,g_feScr_5601D0,g_feScr_561100,g_feScr_562890,g_feScr_5628A8,g_feScr_5628E0,g_feScr_564230,g_feScr_564284,g_feScr_564438,g_feScr_564490,g_feScr_564900,g_feScr_565008,g_feScr_56500C,g_feScr_565010,g_feScr_565060,g_feScr_565130,g_feScr_565D50,g_feScr_5663B0,g_feScr_55B6D0,g_feScr_5595A4,g_feScr_559648,g_feScr_55C694,g_feScr_55A070,g_feScr_55BD98,g_feScr_55C460,g_feScr_55C524,g_feScr_559ED0,g_feScr_5595A4};
CB3HeadingComponent g_widget;


CFont *g_font;
char g_feCameraTarget[16];
CVec4 g_feTextColour, g_feTextColour2;
void *volatile g_esc490[] = { g_feCameraTarget, &g_feTextColour, &g_feTextColour2, &g_sfx, g_feTexture46468C,
                              &g_font };
C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
// FeTitleBackDraw's colours, arc size and arc texture (written by the game's front-end set-up elsewhere).
CVec4 g_feListColour, g_fePanelColourA, g_fePanelColourB, g_fe_407250;
CVec2 g_fe_407240;
void *volatile g_escBackDraw[] = { &g_feListColour, &g_fePanelColourA, &g_fePanelColourB,
                                   /* esc284: g_fe_407250/407240 unescaped (game W0 A0) */ &g_feTitleArcTexture, g_2dCorners };
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette) { g_feSink[2] = (int)palette + stage; g_feClob(); }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7710: pts=EAX, colour=ECX, origin/count/uvs on the stack; the game's declaration order (esc99/esc100:
// pts stored first, colour pinned to ECX by a shift count).
static void *volatile g_esc2;
int g_stripColourShift, g_flatColourShift;
// esc676: Draw2DTexturedStrip = the real render2d_006.cpp body (r2d6 case file).
#include "common/pin.h"
// 0x1C7C90 Draw2DStrip: pts=EAX, colour=ECX, origin and count on the stack, caller-pop.
// esc676: Draw2DStrip = the real render2d_006.cpp body (r2d6 case file).
// 0x1C7EC0 DrawFeColouredQuad: corners=EAX, origin/count/colours on the stack.
// esc676: DrawFeColouredQuad = the real render2d_006.cpp body (r2d6 case file).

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
void CFeSprite::SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const unsigned short *text, unsigned char flags, float maxWidth)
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
extern "C" char g_netSessionStorage[0x31000];   // no vtable of CLobbyClient wanted
char g_netSessionStorage[0x31000];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
UTF16 *g_feTextHeap;
#define g_fe_5A3759 IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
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

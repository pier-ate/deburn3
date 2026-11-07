// Harness driver for src/frontend/screens/C_vt_003ABFEC.cpp.
#define SS_GLOBALS
#define SS_POLL
#define SS_PLAY
#define SS_PROMPTTEXTS
#define SS_D4700
#include "screen_standins.h"
#include "net/netsession_min.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/screenmgr.h"
#include "frontend/flowscreens.h"
#include "frontend/feheap.h"
#include "frontend/femisc.h"
#include "app/feloader.h"
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "core/textbank.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
extern "C" char g_feLoaderStorage[0x300];
char g_feLoaderStorage[0x300];
#pragma comment(linker, "/alternatename:?g_frontEnd@@3UCB3FrontEnd@@A=_g_feLoaderStorage")
CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
COnlinePlayerInput g_onlinePlayers[8];
int            g_fe_4D4244;
int            g_fe_4D4248;
unsigned short *g_feTextHeap;
float          g_feMovieFadeA, g_feMovieFadeB, g_feMovieFadeC, g_feMovieFadeD;
// The per-movie tables (rdata in the game); only their loads matter here. (extern first: const has internal linkage.)
extern const int kPlayMovieB[5], kPlayTextB[5], kPlayArg3[6], kPlayMovie3[6], kPlayMovie4[6], kPlayMovie2[6],
    kPlayMovie1[6], kPlayMovie5[6], kPlayMovieA[3], kPlayTextA[3], kPlayHelpA[3], g_fe_39FB50[6], g_messageTextIds[6],
    g_modeTextIdsOn0[10], g_modeTextIdsOn1[6], kPlayText5b[10];
extern const UTF16 kPlayTextSep[];
extern const unsigned g_milestoneNeed[10];
const int kPlayMovieB[5] = { 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };
const int kPlayTextB[5] = { 0xCA5, 0xCA6, 0xCA7, 0xCA8, 0xCA9 };
const int kPlayArg3[6] = { 1, 1, 1, 2, 2, 2 };
const int kPlayMovie3[6] = { 0x23, 0x23, 0x23, 0x25, 0x25, 0x25 };
const int kPlayMovie4[6] = { 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B };
const int kPlayMovie2[6] = { 0x30, 0x31, 0x32, 0x33, 0x34, 0x35 };
const int kPlayMovie1[6] = { 0x44, 0x45, 0x46, 0x47, 0x48, 0x49 };
const int kPlayMovie5[6] = { 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D };
const int kPlayMovieA[3] = { 0x20, 0x21, 0x22 };
const int kPlayTextA[3] = { 0xF90, 0xF90, 0xD3E };
const int kPlayHelpA[3] = { 0xC38, 0xC39, 0xF90 };
const UTF16 kPlayTextSep[] = { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0 };
const int g_fe_39FB50[6] = { 0x6DA, 0x6DB, 0x6DC, 0x6DD, 0xB3D, 0xB3E };
const int g_messageTextIds[6] = { 0x697, 0x699, 0x69B, 0x69D, 0x69F, 0x6A1 };
const int g_modeTextIdsOn0[10] = { 0x6BF, 0x6C0, 0x6C1, 0x6C2, 0x6C3, 0x6C4, 0x6C5, 0x6C6, 0x6C7, 0x6C8 };
const int g_modeTextIdsOn1[6] = { 0x6ED, 0x6E4, 0x6EB, 0x6E5, 0x6E8, 0x6E7 };
const int kPlayText5b[10] = { 0x4DD, 0x4DE, 0x4DF, 0x4E0, 0x4E1, 0x4E2, 0x4E3, 0x4E4, 0x4E5, 0x4E6 };
const unsigned g_milestoneNeed[10] = { 0xDBBA0, 0x9EB10, 0x927C0, 0xC3500, 0xDBBA0, 0xB71B0, 1, 2, 3, 4 };
// esc312: re-escaped g_fe_4D4244, g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_78160Escape[] = { g_netSessionStorage, /* esc284: g_promptButtons unescaped (game W0 A0) */ g_onlinePlayers, &g_textBank,
                                   g_feLoaderStorage, &g_fe_4D4244, &g_feTextHeap };
// esc342: the screen state sits in the front-end object 0x557880 whose address the game takes
// (escapeaudit ADDR-TAKEN); escaped per driver, not in screen_standins.h (trades between TUs).
void *volatile g_esc342Fe[] = { &g_feCurrentScreen, &g_feFlag_55927F, &g_feScreenTimer, &g_feScreenPhase };

// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL; 0x17850/0x17890 MenuUp/MenuDown: this=EDX.
bool CInput::MenuAccept(char player)
{
    g_ssSink[10] = player;
    g_ssClob();
    m_b38 = (char)g_ssSink[11];
    g_ssSink[13] = (int)this + (int)pads[1].index;
    return g_ssSink[12] != 0;
}
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }

// ---- 0x782F0 (CMovieScreen::Play) callees ----
static volatile int g_plSink[32];
// 0x63670 CFeFade::Reset: this=EAX.
void CFeFade::Reset() { g_plSink[0] = (int)this; g_ssClob(); }
// 0x154A0 CB3FrontEnd::Func_154A0: this=EDI. 0x152E0 StopMovie: this on the stack (ret 4).
// esc359: the game's shape (state test at entry, movie block pointer across the calls) still gave this=ESI
// (same caller cause as Refresh below); measured with it reverted.
// esc522: the real body's register shape (src/app/feloadtask.cpp, MATCH): the movie block pointer is passed in
// ESI to CXmvMovie::Update/Close (this=ESI callees), so `this` takes EDI. PlMovieCall stands in for those: its
// param is live across a clobber call, so it lands in ESI (the esc515 lever, ESI flavour).
static __declspec(noinline) void PlMovieCall(char *movie)
{
    g_ssClob();
    g_plSink[2] = (int)movie;
    movie[0x61] = 0;
}
void CB3FrontEnd::Func_154A0()
{
    char *p = (char *)this;
    if (*(int *)(p + 0x23C) != 0x18) {
        char *movie = p + 0x1D0;
        g_plSink[1] = *(int *)(p + 0x220);
        g_ssClob();
        movie[0x60] = 1;
        while (!p[0x231])
            PlMovieCall(movie);
        PlMovieCall(movie);
        g_ssClob();
    }
    *(int *)(p + 0x23C) = 0x18;
}
void CB3FrontEnd::StopMovie() { CONV_STACK_THIS(); g_plSink[3] = (int)this; g_ssClob(); }
// 0xB9C30 Start: this=ESI, arg on the stack (ret 4). 0xBA100 Update: this=ESI.
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    ALIGN_NEED();
    g_ssClob();
    g_plSink[4] = (int)this;
    g_plSink[5] = mode;
    g_plSink[6] = (int)this;
}
void CB3BackgroundComponent::Update() { ALIGN_NEED(); g_ssClob(); g_plSink[7] = (int)this; g_plSink[8] = (int)this; }
// 0xC3370: this=ECX, flag=AL.
bool C_vt_003AB518::Func_C3370(bool flag)
{
    ALIGN_NEED();
    g_plSink[10] = flag;
    g_plSink[11] <<= (int)this;
    g_ssClob();
    return true;
}
// 0xC9240: style=EAX, this=ECX, text on the stack (ret 4).
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_plSink[12] = style;
    g_plSink[13] <<= (int)this;
    g_ssClob();
    g_plSink[14] = (int)text;
    return true;
}
// 0xC8F10 FeTitleSetStyle (both on the stack, ret 8, returns true).
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *widget, int style)
{
    CONV_STACK(widget);
    CONV_STACK(style);
    ALIGN_NEED();
    g_ssClob();
    g_plSink[2] = style + (int)widget;
    return true;
}
// 0xD3AF0: this=EDI.
// esc359: the game's opening (layer + flag stores at entry, root/layer+1 in EDI/EBX) still took this=ESI and was
// neutral (307): our 0x782F0 itself swaps ESI/EDI (its [ebp+8] lands in EDI), a caller cause. Not kept.
// esc522: the real body keeps the text layer (layer + 1) live across its calls next to `this`.
bool C_vt_003AB4A0::Refresh()
{
    ALIGN_NEED();
    int layer = g_plSink[20];
    g_ssClob();
    g_plSink[15] = (int)this;
    g_plSink[16] = layer + 1;
    g_ssClob();
    g_plSink[21] = layer + 1;
    g_plSink[22] = (int)this;
    return true;
}
// 0xCA200: this=ESI, text on the stack (ret 4).
bool CB3HelpBarComponent::Func_CA200(const unsigned short *text)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_ssClob();
    g_plSink[17] = (int)this;
    g_plSink[18] = (int)text;
    g_plSink[19] = (int)this;
    return true;
}
// 0xC9F10 SetHelpOne: this on the stack, text=EAX, b=CL, width=XMM0, ret 4.
void CB3HelpBarComponent::SetHelpOne(const unsigned short *text, bool b, float width)
{
    CONV_STACK_THIS();
    g_plSink[25] = (int)text;
    g_plSink[26] = (char)b;
    g_ssF[5] = width;
    g_ssClob();
}
// 0xB8850: this=EAX, mode=ECX (shift count), arg=EDX.
bool C_vt_003AB478::Setup(int mode, int arg)
{
    // esc359: the game's entry stores (mode and arg stored straight into members; the shift form had arg on the stack)
    // esc522: the real body's order (src/frontend/widgets/C_vt_003AB478.cpp, MATCH): arg stored once, after
    // the time, then the byte loop; the earlier double store of arg took it in ESI (conv DIFF).
    char *p = (char *)this;
    *(int *)(p + 0x7C) = mode;
    p[0x0A] = 1;
    p[0x0B] = 0;
    *(float *)(p + 0x70) = 0.0f;
    *(int *)(p + 0x78) = arg;
    for (int i = 0; i < 5; i++)
        p[0x20 + i] = 0;
    if (*(int *)(p + 0x7C) == 7)
        g_ssClob();
    g_ssClob();
    return true;
}
// 0x589E0 FormatInt: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_plSink[22] = *value;
    g_plSink[23] = (int)dst;
    g_plSink[24] = (int)fmt;
    g_ssClob();
}
// 0x1B2E60 WStrCat: dst=EAX, src=ECX; a leaf.
void WStrCat(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
}

void C_vt_003ABFEC::Slot1() {}
C_vt_003ABFEC g_screen;
volatile int g_playMovie, g_playMode, g_playNoButton;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
    ((CMovieScreen *)&g_screenMgr.m_s37E4)->Play(g_playMovie, g_playMode, g_playNoButton != 0);
}

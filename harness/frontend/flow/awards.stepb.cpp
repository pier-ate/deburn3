// Stand-ins for the callees of ShowNextAwardRace (0x655A0) in src/frontend/flow/awards.cpp.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/loadscreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/flowscreens.h"
#include "frontend/feheap.h"
#include "frontend/helpbar.h"
#include "frontend/rewardtext.h"
#include "frontend/screenviews.h"
#include "camera/cartables.h"
#include "app/feloader.h"
#include "game/savegame.h"              // SProfileArg
#include "common/conv.h"
#include "common/xmmparam.h"
#include "../flow/w4a_align.h"

static void (*volatile g_sbClob)();
static volatile int g_sbSink[40];
static volatile float g_sbF[4];
static void *volatile g_sbEsc[4];

extern "C" char g_feLoaderStorage[0x300];
char g_feLoaderStorage[0x300];
#pragma comment(linker, "/alternatename:?g_frontEnd@@3UCB3FrontEnd@@A=_g_feLoaderStorage")
void *volatile g_sbEscLoader[] = { g_feLoaderStorage };
// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_sbEscScreen[] = { &g_frontEndShared.m_screen };    // written elsewhere in the game (SetCurrentScreen callers; esc251, from ddc)

// 0x63670 CFrontEndShared::Reset: this=EAX.
void CFrontEndShared::Reset() { g_sbSink[0] = (int)this; g_sbClob(); }
// 0x154A0 CB3FrontEnd::CloseMovie: this=EDI. 0x152E0 StopMovie: this on the stack (ret 4).
// esc77: a later-created callee-saved local takes ESI, so `this` keeps EDI (it took ESI on its own).
void CB3FrontEnd::CloseMovie()
{
    int v = g_sbSink[30];
    g_sbClob();
    g_sbSink[1] = (int)this;
    g_sbSink[30] = v;
    g_sbClob();
    g_sbSink[2] = (int)this;
    g_sbSink[31] = v;
}
void CB3FrontEnd::StopMovie() { CONV_STACK_THIS(); g_sbSink[3] = (int)this; g_sbClob(); }
// 0xB9C30 Start: this=ESI, arg on the stack (ret 4). 0xBA100 LayPattern: this=ESI.
void CB3BackgroundComponent::Start(int mode) { CONV_STACK(mode); g_sbClob(); g_sbSink[4] = (int)this; g_sbSink[5] = mode; g_sbSink[6] = (int)this; }
void CB3BackgroundComponent::LayPattern() { g_sbClob(); g_sbSink[7] = (int)this; g_sbSink[8] = (int)this; }
// 0xC3370: this=ECX, flag=AL.
bool CB3CreditsComponent::Prepare(bool flag) { g_sbSink[10] = flag; g_sbSink[11] <<= (int)this; g_sbClob(); return true; }
// 0xC9240: style=EAX, this=ECX, text on the stack (ret 4).
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    g_sbSink[12] = style;
    g_sbSink[13] <<= (int)this;
    g_sbClob();
    g_sbSink[14] = (int)text;
    return true;
}
// 0xC8F10 FeTitleSetStyle: both on the stack (ret 8).
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *w, int style)
{
    CONV_STACK(w);
    CONV_STACK(style);
    g_sbSink[15] = (int)w + style;
    g_sbClob();
    return true;
}
// 0xD3AF0: this=EDI.
bool CB3PromptBarComponent::Refresh()
{
    int v = g_sbSink[32];       // esc77: the later local takes ESI, `this` keeps EDI
    g_sbClob();
    g_sbSink[16] = (int)this;
    g_sbSink[32] = v;
    g_sbClob();
    g_sbSink[17] = (int)this;
    g_sbSink[33] = v;
    return true;
}
// 0x782F0 CB3MoviePage::Play: movie=EAX, this and the two ints on the stack (ret 0xC).
bool CB3MoviePage::Play(int movie, int a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_sbSink[18] = movie;
    W4A_NEEDS_ALIGNED();
    g_sbClob();
    g_sbSink[19] = (int)this + a + b;
    return true;
}
// 0xC9F10 SetHelpOne: this on the stack, text=EAX, b=CL, width=XMM0, ret 4.
void CB3HelpBarComponent::SetHelpOne(const unsigned short *text, bool b, float width)
{
    CONV_STACK_THIS();
    g_sbSink[20] = (int)text;
    g_sbSink[21] <<= b;         // esc77: a byte-width first use sent b to the stack (ret 8); shift count = CL
    g_sbF[0] = width;
    g_sbSink[23] = (int)this;
    XmmBusy6();                 // clobbers XMM0..5 only: the caller keeps -1.0f in XMM6 across this one (esc251, ddc)
}
// 0xB8850: this=EAX, mode=ECX (shift count), arg=EDX.
bool CB3AwardTextComponent::Setup(int mode, int arg)
{
    // esc127: stores like the game's body (mode -> +0x7C, the two flags, arg -> +0x78), then calls out with
    // this unused afterwards (the old leaf `arg << mode` came out arg on the stack, ret 4).
    *(int *)((char *)this + 0x7C) = mode;
    *((char *)this + 0xA) = 1;
    *((char *)this + 0xB) = 0;
    *(int *)((char *)this + 0x78) = arg;
    g_sbSink[22] = (int)this;
    g_sbClob();
    return true;
}
// 0x158AA0 GetCarId: index=ECX, returns EDX:EAX.
CgsID GetCarId(int index) { g_sbSink[24] <<= index; g_sbClob(); return g_sbSink[25]; }   // shift count: ECX (esc77)
// 0x76430: screen and mode on the stack (ret 8).
bool __stdcall PrepareEventPointsPage(CB3EventPointsPage *screen, int mode)
{
    CONV_STACK(screen);
    CONV_STACK(mode);
    g_sbEsc[0] = screen;
    g_sbSink[26] = mode;
    g_sbClob();
    return true;
}
// 0x1E5C0: record=EAX, skip=EDI.
bool OtherRegionHasNewEvent(SProfileRecord *record, int skip)
{
    g_sbSink[27] = *(volatile int *)record;
    int v = g_sbSink[34];       // esc77: the later local takes ESI, skip keeps EDI
    g_sbClob();
    g_sbSink[28] = skip;
    g_sbSink[34] = v;
    g_sbClob();
    g_sbSink[29] = skip;
    g_sbSink[35] = v;
    return g_sbSink[28] != 0;
}
// 0x62A60 FindCarOfClass: plain=AL, req=EBX, cls=EDI, cur on the stack (ret 4).
int __stdcall FindCarOfClass(CFrontEndRequest *req, bool plain, int cls, int cur)
{
    CONV_STACK(cur);
    int v = g_sbSink[37];       // esc77: a busier local takes ESI, cls EDI, so req lands in EBX (esc251, ddc)
    g_sbSink[30] = plain;
    g_sbClob();
    g_sbSink[31] = *(volatile int *)req;
    g_sbSink[32] = cls;
    g_sbSink[37] = v;
    g_sbClob();
    g_sbSink[35] = *(volatile int *)req;
    g_sbSink[36] = cls;
    g_sbSink[38] = v;
    g_sbSink[39] = v;
    g_sbClob();
    g_sbSink[36] = cls + v;
    g_sbSink[32] = cls;
    g_sbSink[38] = v;
    *(volatile int *)req = g_sbSink[33];
    g_sbSink[34] = cur;
    return g_sbSink[33];
}
// 0x62920 NextNewSpecialGold, 0x628D0 NextNewSpecialEvent, 0x62970 NextNewVideo, 0x629C0 NextNewHeadline: plain=AL, req=ESI, cur=EDI (cdecl).
// req is used more often after the opaque calls than cur, so req takes ESI (p495_mix; the old versions had req=EDI).
// esc372: read-only copies of the matched bodies (these, FindCarOfClass, GetCarId) were neutral; kept the old forms.
static volatile int g_sbN[16];
#define NEXTLIST_BODY(base)                         \
    g_sbN[base] = plain;                            \
    g_sbClob();                                     \
    g_sbN[(base) + 1] = *(volatile int *)req;       \
    g_sbClob();                                     \
    *(volatile int *)req = g_sbN[(base) + 2];       \
    g_sbN[(base) + 3] = cur;                        \
    g_sbClob();                                     \
    g_sbN[(base) + 1] = *(volatile int *)req;       \
    return g_sbN[(base) + 2] + cur;
int NextNewSpecialGold(CFrontEndRequest *req, int cur, bool plain) { NEXTLIST_BODY(0) }
int NextNewSpecialEvent(CFrontEndRequest *req, int cur, bool plain) { NEXTLIST_BODY(4) }
int NextNewVideo(CFrontEndRequest *req, int cur, bool plain) { NEXTLIST_BODY(8) }
int NextNewHeadline(CFrontEndRequest *req, int cur, bool plain) { NEXTLIST_BODY(12) }

// 0x1E180 (profile.cpp): stdcall, the record on the stack, ret 4.
int __stdcall HighestCrashEventGroup(SProfileArg unused)      // esc692: the record in a one-member struct by value
{
    g_sbSink[1] = (int)unused.record;
    g_sbClob();
    return g_sbSink[2];
}

// 0x71000 CCarUnlockScreen::Show (this=EAX; the car id, colour and kind on the stack, ret 0x10).
struct CCarUnlockScreen
{
    bool Show(CgsID car, int colour, int kind);
};
bool CCarUnlockScreen::Show(CgsID car, int colour, int kind)
{
    CONV_STACK(car);
    CONV_STACK(colour);
    CONV_STACK(kind);
    g_sbSink[39] = (int)this;
    g_sbClob();
    g_sbSink[0] = (int)car + colour + kind;
    return true;
}

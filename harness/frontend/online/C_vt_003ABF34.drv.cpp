// Harness driver for src/frontend/online/C_vt_003ABF34.cpp.
#include "frontend/online/screens_C_vt_003ABF34.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
int g_fe_4A1D4C;
bool g_fe_5A3759, g_fe_5A375A;
#define ONL_POLL
#define ONL_CCC90
#define ONL_WIDGETMGR
#define ONL_LOBBY
#define ONL_FEFREE
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
#include "core/vec4.h"
static CVec2 *volatile g_onlAlignedPtr;
#define ONL_ALIGNED_FRAME() CVec2 onl_v(1.0f, 2.0f); g_onlAlignedPtr = &onl_v

// Library stand-ins (the 2D library's callbacks; their addresses are stored).
void FeDrawRowCell(void *spr, void *ctx) { g_onlSink[1] = (int)spr + (int)ctx; g_onlClob(); }
void FeDrawRowText(void *spr, void *ctx) { g_onlSink[2] = (int)spr + (int)ctx; g_onlClob(); }
void FeDrawBlank(void *spr, void *ctx) { g_onlSink[7] = (int)spr + (int)ctx; g_onlClob(); }
void FeDrawBlankText(void *spr, void *ctx) { g_onlSink[8] = (int)spr + (int)ctx; g_onlClob(); }
void FeDrawIcon(void *spr, void *ctx) { g_onlSink[9] = (int)spr + (int)ctx; g_onlClob(); }
void FeDrawIconText(void *spr, void *ctx) { g_onlSink[10] = (int)spr + (int)ctx; g_onlClob(); }
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (its first use is `mov cl,[edx]`), size on the stack.
void __fastcall UtfSink(int a, const char *b) { g_onlSink[29] = (int)b + a; }
PIN_FUNC(UtfSink);
static UTF16 *volatile g_utfDst;
void Utf8ToUnicode(UTF16 *dst, const char *src, int size)
{
    CONV_STACK(size);
    UtfSink(0, src);
    g_utfDst = dst;
    while (*src && size > 1) {
        *dst++ = (UTF16)(unsigned char)*src++;
        size--;
    }
    *dst = 0;
}

void *volatile g_onlEsc2[2];
void COnlineScreen3ABF34::Slot0() { g_onlSink[24] = m_state; }
COnlineScreen3ABF34 g_screenLobby;
// 0xCDDD0 C_vt_003AB5A8::Func_CDDD0: this=ECX, show=AL, arg on the stack, ret 4.
void C_vt_003AB5A8::Func_CDDD0(bool show, int arg)
{
    CONV_STACK(arg);
    g_onlSink[3] = show;
    ((COnlPinned *)this)->Touch();
    g_onlSink[4] = arg;
}
// 0x141440 CSfxPlayer::Func_141440: this=EAX, calls out.
void CSfxPlayer::Func_141440() { g_onlSink[5] = m_enabled; g_onlClob(); }

// The game's callers (the state dispatch in Slot0 0x9EE60, ...) build 8-aligned frames; two such
// callers make LTCG keep the stack aligned in the targets (the dead `push ecx` slot).
void AlignedCaller1(int n)
{
    ONL_ALIGNED_FRAME();
    g_screenLobby.ShowRows();
    g_screenLobby.Func_A01F0();
    g_screenLobby.ConfirmPrompt();
    g_screenLobby.PollPrompt();
    g_screenLobby.ShowDetail();
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, n);
    g_screenLobby.ShowRows();
    g_screenLobby.Func_A01F0();
    g_screenLobby.ShowDetail();
    g_screenLobby.PollPrompt();
    g_screenLobby.ConfirmPrompt();
}

extern "C" __declspec(dllexport) int HarnessEntry(int a, int b, int c)
{
    AlignedCaller1(a);
    AlignedCaller2(b);
    g_screenLobby.Slot1();
    g_screenLobby.AddEntry(0x4e, 7, false);     // text in ESI, this in EAX
    g_screenLobby.AddEntry(0x1f, 0xa, false);
    g_screenLobby.ScrollBack();
    g_screenLobby.SetRowCallbacks(a);
    g_onlSink[6] = OnlineAveragePing();
    OnlineLoadGameInfo();
    g_screenLobby.SetRowStyle(a, b);
    g_screenLobby.SetRowIcon(a, (CgsID)b * c, c);
    OnlineCheckLobbyReady();
    g_onlSink[12] = g_screenLobby.VehicleClass((CgsID)b * c);
    g_screenLobby.ClosePopup();
    g_onlEsc2[0] = (void *)OnPlayerListEvent;
    g_onlEsc2[1] = (void *)OnPlayerName;
    return g_screenLobby.FindEntry(b);
}

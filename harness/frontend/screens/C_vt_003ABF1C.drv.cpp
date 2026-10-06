// Harness driver for src/frontend/screens/C_vt_003ABF1C.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "common/conv.h"
#include "common/xmmparam.h"
#include "common/pin.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "assets/events.h"
#include "frontend/fecommon.h"

static void (*volatile g_clob)();
static volatile int g_sk[16];
static volatile float g_skf[4];
static CVec2 *volatile g_al;
#define g_ssSink g_sk
#define g_ssClob g_clob
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_al = &al_v

float        g_fe_572104[9];
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
int          g_feScreenPhase, g_fe_557A68, g_fe_557A6C;
bool         g_feFlag_55927F;
float        g_feScreenTimer, g_fe_557838;
CTextBank   *g_textBank;
CRaceObj     g_race;
CSfxPlayer   g_sfx;
void *volatile g_escapeBF1C[] = { &g_feScreenPhase, &g_textBank, g_fe_572104, g_widgetMgrStorage, &g_race, &g_sfx, &g_fe_557A68, &g_fe_557A6C };

// 0x8D020 (this on the stack, ret 4).
// 0x17790 MenuAccept: this=ESI, player=AL; 0x17810 MenuBack / 0x17850 MenuUp / 0x17890 MenuDown /
// 0x178D0 MenuLeft / 0x17910 MenuRight: this=EDX.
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
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(6, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }
bool CInput::MenuLeft(char player) { g_ssSink[16] = player; MenuSink(0, (int)this); return g_ssSink[21] != 0; }
bool CInput::MenuRight(char player) { g_ssSink[16] = player; MenuSink(1, (int)this); return g_ssSink[22] != 0; }
// 0x1582D0 GetEventTrack: two stack dwords (CgsID), cdecl, EDX:EAX.
CgsID GetEventTrack(CgsID event)
{
    CONV_STACK(event);
    g_ssSink[23] = (int)event;
    g_ssClob();
    return (CgsID)(unsigned)g_ssSink[24] | ((CgsID)(unsigned)g_ssSink[25] << 32);
}
// 0x141010 Play: channel=EAX, the rest on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_sk[0] = channel;
    g_clob();
    g_sk[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x141400 (this=EAX).
void CSfxPlayer::Func_141400() { m_enabled = false; g_ssClob(); }
void C_vt_003ABF1C::Func_8D020() { CONV_STACK_THIS(); ALIGNED_FRAME(); g_sk[2] = (int)this; g_clob(); }
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
void C_vt_003AB4C8::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    CONV_STACK(body);
    ALIGNED_FRAME();
    g_sk[3] = (int)header;
    g_sk[11] = header->columns;
    g_skf[0] = centreX;
    XmmBusy1();
    g_skf[1] = centreX;
    g_sk[4] = (int)body + (int)this;
    g_clob();
    g_sk[5] = (int)this;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void C_vt_003AB4C8::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    ALIGNED_FRAME();
    g_skf[2] = scale;
    XmmBusy5();
    g_skf[3] = scale;
    g_sk[6] = item + on;
    g_clob();
}

void C_vt_003ABF1C::Slot1() {}
C_vt_003ABF1C g_screen;

static __declspec(noinline) void CallerA(unsigned short count) { ALIGNED_FRAME(); g_screen.ShowMenu(count); g_sk[12] = g_sk[13]; }
static __declspec(noinline) void CallerD(unsigned short count) { ALIGNED_FRAME(); g_screen.ShowMenuTwo(count); g_sk[12] = g_sk[13]; }
static __declspec(noinline) void CallerE(unsigned short count) { ALIGNED_FRAME(); g_screen.ShowMenuThree(count); g_sk[12] = g_sk[13]; }
static __declspec(noinline) void CallerB(CScreen *s) { ALIGNED_FRAME(); s->Slot0(); g_sk[14] = g_sk[15]; }
static __declspec(noinline) void CallerC(CScreen *s) { ALIGNED_FRAME(); s->Slot0(); g_sk[13] = g_sk[14]; }

extern "C" __declspec(dllexport) void HarnessEntry(unsigned short count)
{
    ALIGNED_FRAME();
    CScreen *s = &g_screen;
    CallerB(s);
    CallerC(s);
    s->Slot1();
    CallerA(count);
    CallerD(count);
    CallerE(count);
    g_screen.ShowMenu(count);
}

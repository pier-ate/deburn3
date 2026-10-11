// Stand-ins for the callees of COnlineScreen3AC094::Slot0 (0xAE320), p472_fe.
#include "frontend/online/screens_C_vt_003AC094.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/widgetmgr.h"
#include "net/netsession_min.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "common/pin.h"
#define ONL_ALIGNED_CALLEE
#define ONL_LIST_NEXT
#define ONL_LIST_PREV
#define ONL_POLL
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_REL_AB558
#include "online_standins.h"

COnlinePlayerInput g_onlinePlayers[2];      // 0x4AE724
signed char g_onlineActivePlayer;           // 0x4AED45
float g_fe_56F20C;                          // 0x56F20C

// 0x17810/0x17850/0x17890: this=EDX, player=AL, returns AL.
static void __fastcall S0MenuSink(int a, int b) { g_onlSink[21] = a + b; g_onlClob(); }
PIN_FUNC(S0MenuSink);
bool CInput::MenuBack(char player) { g_onlSink[22] = player; S0MenuSink(1, (int)this); return g_onlSink[23] != 0; }
bool CInput::MenuUp(char player) { g_onlSink[22] = player; S0MenuSink(2, (int)this); return g_onlSink[24] != 0; }
bool CInput::MenuDown(char player) { g_onlSink[22] = player; S0MenuSink(3, (int)this); return g_onlSink[25] != 0; }
// 0x141400 CSfxPlayer::Func_141400: this=EAX; calls out (Play).
void CSfxPlayer::Func_141400() { g_onlSink[26] = (int)this; g_onlClob(); }

// 0xD5DA0 (this=ESI, three stack args, ret 0xC).
void C_vt_003AB5D0::Func_D5DA0(int a, int b, int c)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    g_onlSink[27] = a + b + c;
    g_onlClob();
    g_onlSink[28] = ((volatile int *)this)[1];
    g_onlSink[29] = ((volatile int *)this)[2];
}
// 0xF0E70 C_vt_003AB558::SetupDefault: this=ESI, items=ECX, list=EDX, width on the stack, ret 4.
void C_vt_003AB558::SetupDefault(CMenuItem *items, CFeListPos *list, float width)
{
    CONV_STACK(width);
    OnlFast((int)items, (int)list);
    g_onlClob();
    g_onlSink[2] = (int)width;
    g_onlSink[0] = ((volatile int *)this)[1];
    g_onlSink[1] = ((volatile int *)this)[2];
}
// 0xAE800 COnlineScreen3AC094::Func_AE800: this=EBX, used after an opaque call and twice after a loop.
void COnlineScreen3AC094::Func_AE800()
{
    g_onlClob();
    int *p = (int *)g_onlSink;
    for (int n = g_onlSink[3]; n; n--, p++) {
        g_onlClob();
        *p = n;
    }
    g_onlSink[4] = (int)this;
    g_onlSink[5] = ((volatile int *)this)[1];
}

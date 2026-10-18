// Stand-ins for the callees of COnlineScreen3ABE74::Slot0 (0xAA4D0), p501_fe.
#include "frontend/online/screens_C_vt_003ABE74.h"
#include "frontend/menuflow.h"
#include "frontend/felist.h"
#include "frontend/widgetmgr.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "net/netsession_min.h"
#include "cg1/lobbyclient.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_s0Clob)();
static void (*volatile g_s0Clob2)();
static volatile int g_s0Sink[32];

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
bool g_titleKeySet;

// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL; calls out, returns AL.
bool CInput::MenuAccept(char player)
{
    if (player < 0)
        g_s0Sink[2] = 1;
    g_s0Clob();
    m_b38 = padOfPlayer[0];
    return pads[1].index != 0;
}
// 0x17810/0x17850/0x17890/0x17990: this=EDX, player=AL, returns AL.
static void __fastcall S0MenuSink(int a, int b) { g_s0Sink[20] = a + b; g_s0Clob2(); }
PIN_FUNC(S0MenuSink);
bool CInput::MenuBack(char player) { g_s0Sink[16] = player; S0MenuSink(1, (int)this); return g_s0Sink[17] != 0; }
bool CInput::MenuUp(char player) { g_s0Sink[16] = player; S0MenuSink(2, (int)this); return g_s0Sink[18] != 0; }
bool CInput::MenuDown(char player) { g_s0Sink[16] = player; S0MenuSink(3, (int)this); return g_s0Sink[19] != 0; }
bool CInput::MenuPressed10(char player) { g_s0Sink[16] = player; S0MenuSink(4, (int)this); return g_s0Sink[21] != 0; }

// 0xCBDA0 CFeListPos::Prev (this=ECX) and 0xCBDC0 Next (this=EAX): the real bodies.
bool CFeListPos::Prev()
{
    if (pos == 0)
        return false;
    pos--;
    return true;
}
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

// 0x141400 / 0x141640: this=EAX; call out.
void CSfxPlayer::Func_141400() { g_s0Sink[9] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayJoinedGame() { g_s0Sink[10] = (int)this; g_s0Clob(); }
// 0x141010 CSfxPlayer::Play: channel=EAX, the rest on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s0Sink[11] = channel;
    g_s0Clob();
    g_s0Sink[12] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

// 0xD5DA0 CB3PromptsComponent::Func_D5DA0 (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::Func_D5DA0(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_s0Sink[13] = a + b + c;
    g_s0Clob();
    g_s0Sink[14] = ((volatile int *)this)[1];
    g_s0Sink[15] = ((volatile int *)this)[2];
}

// 0x1BC150 SelectRoom: this=ECX, id on the stack, ret 4.
int CLobbyClient::SelectRoom(int id)
{
    CONV_STACK(id);
    g_s0Sink[22] = id;
    g_s0Sink[23] <<= (int)this;
    g_s0Clob();
    return g_s0Sink[23];
}
// 0x1BC090 ListBuddies: this=ECX, callback and context on the stack, ret 8.
void CLobbyClient::ListBuddies(BuddyListCb cb, void *ctx)
{
    CONV_STACK(cb);
    CONV_STACK(ctx);
    g_s0Sink[24] <<= (int)this;
    g_s0Sink[25] = (int)cb + (int)ctx;
    g_s0Clob();
}
// 0x1BAD70: this=ECX (lobby client), request on the stack, ret 4; the request escapes.
static void *volatile g_s0ReqEsc;
int CLobbyClient::Join(const SLobbyRequest *request)
{
    g_s0ReqEsc = (void *)request;
    g_s0Clob();
    return m_error;
}
typedef int (CLobbyClient::*PFN_S0Join)(const SLobbyRequest *);
PFN_S0Join volatile g_s0PinJoin = &CLobbyClient::Join;
// 0x1B7E40: this=ECX, leaf: the index of the first empty player slot, -1 if none.
int CNetSession::FindFreeSlot()
{
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] == 0)
            return i;
    return -1;
}
// 0x1B81B0 CNetSession::Func_1B81B0: this=ECX, calls out.
void CNetSession::Func_1B81B0() { g_s0Sink[26] <<= (int)this; g_s0Clob(); }
// 0xFDAC0 CNetSession::Func_FDAC0: this=EDI (kept), calls out.
void CNetSession::Func_FDAC0()
{
    char *p = (char *)this;
    g_s0Clob();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; this gets EDI
        g_s0Clob();
        g_s0Sink[27] += p[i];
    }
}

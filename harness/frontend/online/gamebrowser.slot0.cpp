// Stand-ins for the callees of CB3OnlineOptimatchMenuPage::Update (0xAA4D0), p501_fe.
#include "frontend/online/gamebrowser.h"
#include "frontend/menuflow.h"
#include "frontend/felist.h"
#include "frontend/widgetmgr.h"
#include "game/b3game.h"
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
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
bool g_titleKeySet;

// 0x17BB0 CInput::GetPads: the real body (input/menuinput); this=EDX, out=EDI, player=AL.
void CInput::GetPads(CPad *out[kNumPads], char player)
{
    if (player < 0) {
        for (char i = 0; i < kNumPads; i++)
            out[i] = &pads[i];
        return;
    }
    if (padAssigned[player]) {
        memset(out, 0, sizeof(CPad *) * kNumPads);
        out[padOfPlayer[player]] = &pads[padOfPlayer[player]];
        return;
    }
    for (char i = 0; i < kNumPads; i++)
        out[i] = &pads[i];
    for (char p = 0; p < kNumPlayers; p++) {
        if (padAssigned[p])
            out[padOfPlayer[p]] = 0;
    }
}
// 0x17790 MenuAccept (this=ESI), 0x17810/0x17850/0x17890/0x17990 (this=EDX): the real bodies (game_001/002),
// player=AL passed straight on to GetPads, returns AL.
bool CInput::MenuAccept(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[4].pressed) {
            acceptPad = i;
            return true;
        }
    }
    return false;
}
bool CInput::MenuBack(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[6].pressed)
            return true;
    }
    return false;
}
bool CInput::MenuUp(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[2].pressed)
            return true;
    }
    return false;
}
bool CInput::MenuDown(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[3].pressed)
            return true;
    }
    return false;
}
bool CInput::MenuPressedY(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[10].pressed)
            return true;
    }
    return false;
}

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
void CSfxPlayer::PlayVertical() { g_s0Sink[9] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayJoinedGame() { g_s0Sink[10] = (int)this; g_s0Clob(); }
// 0x141010 CSfxPlayer::Play: channel=EAX, the rest on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s0Sink[11] = (int)bank;
    g_s0Clob();
    g_s0Sink[12] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

// 0xD5DA0 CB3PromptsComponent::SetPrompts (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::SetPrompts(unsigned __int64 ab, int c)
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
// 0x1BC090 ForAllLobbys: this=ECX, callback and context on the stack, ret 8.
void CLobbyClient::ForAllLobbys(BuddyListCb cb, void *ctx)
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
    return m_loginState;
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
// 0x1B81B0 CNetSession::ClearBufferedMessages: this=ECX, calls out.
void CNetSession::ClearBufferedMessages() { g_s0Sink[26] <<= (int)this; g_s0Clob(); }
// 0xFDAC0 CNetSession::ResetNATStatusData: this=EDI (kept), calls out.
void CNetSession::ResetNATStatusData()
{
    char *p = (char *)this;
    g_s0Clob();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; this gets EDI
        g_s0Clob();
        g_s0Sink[27] += p[i];
    }
}

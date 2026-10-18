// Stand-ins for the callees of COnlineScreen3ABE7C::Slot0 (0x9D580), p526_fe: the CInput menu queries
// (real bodies), the 0xF40 dialog's page selectors, the sound cues, the lobby/session leaves.
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "frontend/felist.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB5A8.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "net/netsession_min.h"
#include "cg1/lobbyclient.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_s0Clob)();
static volatile int g_s0Sink[32];

// CInput menu queries (matching callees in game_001 / game_002): the real bodies.
volatile float g_timeNow;
#include "../../../src/game/game_002.cpp"
#include "../../../src/game/game_001.cpp"
bool CPad::IsComboHeld() { g_s0Clob(); return g_s0Sink[13] != 0; }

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

// 0x141400 / 0x141440 / 0x141480 / 0x141640 / 0x1413A0 / 0x1413D0: this=EAX; call out.
void CSfxPlayer::Func_141400() { g_s0Sink[0] = (int)this; g_s0Clob(); }
void CSfxPlayer::Func_141440() { g_s0Sink[1] = (int)this; g_s0Clob(); }
void CSfxPlayer::Func_141480() { g_s0Sink[2] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayJoinedGame() { g_s0Sink[3] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayKbMove() { g_s0Sink[4] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayKbSelect() { g_s0Sink[5] = (int)this; g_s0Clob(); }
// 0x141010 CSfxPlayer::Play: channel=EAX, the rest on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s0Sink[6] = channel;
    g_s0Clob();
    g_s0Sink[7] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

// 0xD5DA0 CB3PromptsComponent::Func_D5DA0 (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::Func_D5DA0(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_s0Sink[8] = a + b + c;
    g_s0Clob();
    g_s0Sink[9] = ((volatile int *)this)[1];
    g_s0Sink[10] = ((volatile int *)this)[2];
}

// 0x1B7E40: this=ECX, leaf: the index of the first empty player slot, -1 if none.
int CNetSession::FindFreeSlot()
{
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] == 0)
            return i;
    return -1;
}
// 0x1BB020 CLobbyClient::CancelRequest: this=EAX, leaf getter (request+0x18, 0 without a request).
extern int LobbyRequestGetId(void *request);
int CLobbyClient::CancelRequest()
{
    void *req = m_request;              // first use of this: EAX, dead afterwards
    g_s0Clob();                         // the game's tail-calls the getter: callers keep values in EDI, not ECX
    if (req)
        return LobbyRequestGetId(req);
    return 0;
}

// 0xD0120 CB3OnScreenKeyboardComponent::Func_D0120: this=ECX, value=EAX; calls out.
void CB3OnScreenKeyboardComponent::Func_D0120(int value) { g_s0Sink[14] = value; g_s0Sink[15] = (int)this; g_s0Clob(); }
// 0xD0060 CB3OnScreenKeyboardComponent::SetText: this on the stack, text=ECX, flag on the stack, ret 8.
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_s0Sink[16] <<= (int)text;         // first use as a shift count: text in ECX
    g_s0Clob();
    g_s0Sink[17] = flag + (int)this;
}
// The dialog's page selectors (this=EAX, call out) and CF2E0 (type and index on the stack, ret 8).
void CB3OnScreenKeyboardComponent::SelectPage2() { g_s0Sink[18] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::SelectPage3() { g_s0Sink[19] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::SelectPage4() { g_s0Sink[20] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::Func_CDF80() { g_s0Sink[21] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::Func_CE080() { g_s0Sink[22] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::Func_CE140() { g_s0Sink[23] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::Func_CE200() { g_s0Sink[24] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::Func_CE250() { g_s0Sink[25] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::Func_CF2E0(int type, int index)
{
    CONV_STACK(type);
    CONV_STACK(index);
    g_s0Sink[26] = (int)this;
    g_s0Clob();
    g_s0Sink[27] = type + index;
}

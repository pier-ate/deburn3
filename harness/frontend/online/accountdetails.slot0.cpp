// Stand-ins for CB3CreateAccount1MenuPage::Update (0x8E0C0): the CInput menu queries, the keyboard widget's page
// selectors and cursor moves, the sound cues, the list cursor and the separator toggle.
#include "frontend/online/createaccount.h"
#include "frontend/onscreenkeyboard.h"
#include "frontend/voptionsselect.h"
#include "frontend/felist.h"
#include "frontend/widgetmgr.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "common/pin.h"
#include <string.h>

static void (*volatile g_s0Clob)();
static void (*volatile g_s0Clob2)();
static volatile int g_s0Sink[40];

// 0x17810/0x17850/0x17890/0x178D0/0x17910/0x17A70/0x17AB0: this=EDX, player=AL, returns AL.
static void __fastcall S0MenuSink(int a, int b) { g_s0Sink[20] = a + b; g_s0Clob2(); }
PIN_FUNC(S0MenuSink);
bool CInput::MenuBack(char player) { g_s0Sink[16] = player; S0MenuSink(1, (int)this); return g_s0Sink[17] != 0; }
bool CInput::MenuUp(char player) { g_s0Sink[16] = player; S0MenuSink(2, (int)this); return g_s0Sink[18] != 0; }
bool CInput::MenuDown(char player) { g_s0Sink[16] = player; S0MenuSink(3, (int)this); return g_s0Sink[19] != 0; }
bool CInput::MenuLeft(char player) { g_s0Sink[16] = player; S0MenuSink(4, (int)this); return g_s0Sink[21] != 0; }
bool CInput::MenuRight(char player) { g_s0Sink[16] = player; S0MenuSink(5, (int)this); return g_s0Sink[22] != 0; }
bool CInput::MenuPressedLeftTrigger(char player) { g_s0Sink[16] = player; S0MenuSink(6, (int)this); return g_s0Sink[23] != 0; }
bool CInput::MenuPressedRightTrigger(char player) { g_s0Sink[16] = player; S0MenuSink(7, (int)this); return g_s0Sink[24] != 0; }
// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL; calls out, returns AL.
bool CInput::MenuAccept(char player)
{
    if (player < 0)
        g_s0Sink[2] = 1;
    g_s0Clob();
    acceptPad = padOfPlayer[0];
    return pads[1].index != 0;
}

// 0x17BB0 CInput::GetPads: the real body (input/menuinput).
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

// The keyboard widget (this=EAX, call out).
void CB3OnScreenKeyboardComponent::SelectCapsLock() { g_s0Sink[0] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::SelectSymbols() { g_s0Sink[1] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::SelectAccents() { g_s0Sink[2] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::SelectShift() { g_s0Sink[3] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::SelectNextLeft() { g_s0Sink[4] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::SelectNextRight() { g_s0Sink[5] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::SelectNextUp() { g_s0Sink[6] = (int)this; g_s0Clob(); }
void CB3OnScreenKeyboardComponent::SelectNextDown() { g_s0Sink[7] = (int)this; g_s0Clob(); }
// 0xCF2E0: this=EAX, type and index on the stack, ret 8.
void CB3OnScreenKeyboardComponent::PressKey(CFeIdPair page)
{
    CONV_STACK(page);
    g_s0Sink[8] = (int)this;
    g_s0Clob();
    g_s0Sink[9] = page.type + page.index;
}
// 0xD0120: this=ECX, value=EAX; calls out.
void CB3OnScreenKeyboardComponent::SetAllowableCharacters(int value) { g_s0Sink[10] = value; g_s0Sink[11] = (int)this; g_s0Clob(); }
// 0xD0020 SetTextUtf8: this on the stack, text=EDX, flag on the stack, ret 8.
static void __fastcall S0Utf8Sink(int a, const char *src) { g_s0Sink[28] += *src + a; g_s0Clob2(); }
PIN_FUNC(S0Utf8Sink);
void CB3OnScreenKeyboardComponent::SetTextUtf8(const char *text, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    S0Utf8Sink(1, text);
    g_s0Sink[29] = flag + (int)this;
}
// 0xF0CF0 SetSeparatorOn: this=EDX, item=EAX, value on the stack, ret 4.
static void __fastcall S0SepSink(int a, int b) { g_s0Sink[30] = a + b; g_s0Clob2(); }
PIN_FUNC(S0SepSink);
void CB3VOptionsSelectComponent::SetSeparatorOn(int item, bool value)
{
    CONV_STACK(value);
    g_s0Sink[31] = item;
    S0SepSink(1, (int)this);
    g_s0Sink[32] = value;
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
// 0x1B99D0 CLobbyClient::GetLobbyStatus: virtual, standard thiscall (pinned).
int CLobbyClient::GetLobbyStatus() { g_s0Clob(); return m_error; }
typedef int (CLobbyClient::*PFN_S0GetRequestStatus)();
PFN_S0GetRequestStatus volatile g_s0PinGRS = &CLobbyClient::GetLobbyStatus;
// The sound cues (this=EAX).
void CSfxPlayer::PlayKbMove() { g_s0Sink[33] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayKbSelect() { g_s0Sink[26] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayKbDelete() { g_s0Sink[27] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayVertical() { g_s0Sink[34] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlaySelect() { g_s0Sink[35] = (int)this; g_s0Clob(); }
// 0x141010 CSfxPlayer::Play: channel=EAX, the rest on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s0Sink[36] = (int)bank;
    g_s0Clob();
    g_s0Sink[37] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

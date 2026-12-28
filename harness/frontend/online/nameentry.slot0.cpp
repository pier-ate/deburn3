// Stand-ins for CB3OnlineDupNameMenuPage::Update (0x919F0): the CInput menu queries, the keyboard widget's page
// selectors and cursor moves, and the keyboard sound cues.
#include "frontend/online/nameentry.h"
#include "frontend/onscreenkeyboard.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "common/pin.h"
#include <string.h>

static void (*volatile g_s0Clob)();
static void (*volatile g_s0Clob2)();
static volatile int g_s0Sink[32];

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
// 0xD0060: this on the stack, text=ECX, flag on the stack, ret 8.
struct S0Pinned { void Touch(); };
void S0Pinned::Touch() { g_s0Sink[12] = (int)this; g_s0Clob(); }
typedef void (S0Pinned::*PFN_S0Touch)();
PFN_S0Touch volatile g_s0PinTouch = &S0Pinned::Touch;
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_s0Sink[13] = *text;
    ((S0Pinned *)text)->Touch();
    g_s0Sink[14] = flag;
}
// The keyboard sound cues (this=EAX).
void CSfxPlayer::PlayKbMove() { g_s0Sink[15] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayKbSelect() { g_s0Sink[26] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayKbDelete() { g_s0Sink[27] = (int)this; g_s0Clob(); }

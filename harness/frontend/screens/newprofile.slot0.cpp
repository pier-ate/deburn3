// Stand-ins for CB3MyBurnoutProfileCreateNewPage::Update (0x7CF30): the CInput menu queries, the name keyboard's cursor and page
// calls, the keyboard sound cues, the screen fades and the save helpers it calls (ported from ddc, esc260).
#include "frontend/newprofile.h"
#include "frontend/onscreenkeyboard.h"
#include "frontend/online/signin.h"
#include "game/b3game.h"
#include "game/savegame.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "common/pin.h"
#include <string.h>

static void (*volatile g_s0Clob)();
static void (*volatile g_s0Clob2)();
static volatile int g_s0Sink[48];

CSaveGame g_saveGame;                   // 0x00420C88
void *volatile g_s0Escape[] = { &g_saveGame, &g_timeStep };

// 0x17790 CInput::MenuAccept and 0x17850/0x17890/0x178D0/0x17910/0x17A70/0x17AB0: the real bodies
// (game_001/input/menuinput): player and this go straight on to GetPads.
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
#define S0_MENU_QUERY(NAME, REP)                                        \
    bool CInput::NAME(char player)                                      \
    {                                                                   \
        CPad *list[kNumPads];                                           \
        GetPads(list, player);                                          \
        for (char i = 0; i < kNumPads; i++) {                           \
            if (list[i] && list[i]->menu.rep[REP].pressed)              \
                return true;                                            \
        }                                                               \
        return false;                                                   \
    }
S0_MENU_QUERY(MenuUp, kMenuUp)
S0_MENU_QUERY(MenuDown, kMenuDown)
S0_MENU_QUERY(MenuLeft, kMenuLeft)
S0_MENU_QUERY(MenuRight, kMenuRight)
S0_MENU_QUERY(MenuPressedLeftTrigger, 12)
S0_MENU_QUERY(MenuPressedRightTrigger, 13)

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

// 0xD0120 CB3OnScreenKeyboardComponent::SetAllowableCharacters: this=ECX (as a shift count), value=EAX; calls out.
void CB3OnScreenKeyboardComponent::SetAllowableCharacters(int value)
{
    g_s0Sink[10] = value << (int)this;
    g_s0Clob();
}
// 0xD0060 CB3OnScreenKeyboardComponent::SetText: this on the stack, text=ECX, flag on the stack, ret 8.
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_s0Sink[11] <<= (int)text;         // first use as a shift count: text in ECX
    g_s0Clob();
    g_s0Sink[12] = flag + (int)this;
}

// The keyboard sound cues and 0x141480 (this=EAX).
void CSfxPlayer::PlayKbMove() { g_s0Sink[15] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayKbSelect() { g_s0Sink[26] = (int)this; g_s0Clob(); }
void CSfxPlayer::PlayBack() { g_s0Sink[29] = (int)this; g_s0Clob(); }

// 0x18AC0 StartFormat: no arguments, calls out.
void StartFormat() { g_s0Sink[30]++; g_s0Clob(); }
// 0x63B00 FeStartScreenBack / 0x63A80 FeStartScreenForward: fade=EAX, result=ECX, flag=DL; call out.
void FeStartScreenBack(CFrontEndShared *fade, int result, bool flag)
{
    g_s0Sink[33] = (int)fade;
    g_s0Sink[34] = result;
    g_s0Sink[35] = flag;
    g_s0Clob();
}
void FeStartScreenForward(CFrontEndShared *fade, int result, bool flag)
{
    g_s0Sink[36] = (int)fade;
    g_s0Sink[37] = result;
    g_s0Sink[38] = flag;
    g_s0Clob();
}

// 0x1B5C0 ResetProfile: record=EBX, calls out.
bool ResetProfile(SProfileRecord *record)
{
    int p = g_s0Sink[44];               // two longer-lived locals take ESI and EDI, leaving EBX
    int q = g_s0Sink[45];
    g_s0Clob();
    g_s0Sink[46] = (int)record->name[0] + p + q;
    g_s0Clob();
    g_s0Sink[47] = (int)record->name[1] + q + p * q;
    g_s0Sink[39] = p - q;
    g_s0Sink[31] = p + q + p * q;
    return true;
}

// 0x21CE0 CSaveJob::StartSlot: this=EDX, slot=EAX, name and resetProfile on the stack, ret 8.
static void __fastcall S0SinkEdx(int dummy, int b) { g_s0Sink[32] = b + dummy; g_s0Clob2(); }
PIN_FUNC(S0SinkEdx);
void CSaveJob::StartSlot(int slot, const unsigned short *name, int resetProfile)
{
    CONV_STACK(name);
    CONV_STACK(resetProfile);
    g_s0Sink[13] = slot;
    S0SinkEdx(0, (int)this);
    g_s0Sink[14] = (int)name + resetProfile;
}

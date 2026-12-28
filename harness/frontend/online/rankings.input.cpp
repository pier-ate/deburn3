// Stand-ins for the CInput menu queries and the 0xB08A0 tail call used by
// CB3OnlineRecordsDisplayMenuPage::UpdateMenu (0xB1080), p129_hot.
#include "frontend/online/rankings.h"
#include "game/raceobj.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_inClob)();
static void (*volatile g_inClob2)();
static volatile int g_inSink[24];

// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL; calls out (GetPads), returns AL.
bool CInput::MenuAccept(char player)
{
    if (player < 0)
        g_inSink[2] = 1;
    g_inClob();
    acceptPad = padOfPlayer[0];
    return pads[1].index != 0;
}
// 0x17810/0x17850/0x17890/0x17990: this=EDX, player=AL, returns AL.
static void __fastcall InMenuSink(int a, int b) { g_inSink[20] = a + b; g_inClob2(); }
PIN_FUNC(InMenuSink);
bool CInput::MenuBack(char player) { g_inSink[16] = player; InMenuSink(1, (int)this); return g_inSink[17] != 0; }
bool CInput::MenuUp(char player) { g_inSink[16] = player; InMenuSink(2, (int)this); return g_inSink[18] != 0; }
bool CInput::MenuDown(char player) { g_inSink[16] = player; InMenuSink(3, (int)this); return g_inSink[19] != 0; }
bool CInput::MenuPressedY(char player) { g_inSink[16] = player; InMenuSink(4, (int)this); return g_inSink[21] != 0; }
bool CInput::MenuLeftTrigger(char player) { g_inSink[16] = player; InMenuSink(5, (int)this); return g_inSink[22] != 0; }
bool CInput::MenuRightTrigger(char player) { g_inSink[16] = player; InMenuSink(6, (int)this); return g_inSink[23] != 0; }
// 0x141400 CSfxPlayer::PlayVertical: this=EAX; calls out (Play).
void CSfxPlayer::PlayVertical() { g_inSink[9] = (int)this; g_inClob(); }

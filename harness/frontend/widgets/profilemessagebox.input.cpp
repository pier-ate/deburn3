// CInput menu-query stand-ins for src/frontend/widgets/profilemessagebox.cpp (0xD1660): Up/Down/Back have
// this=EDX, player=AL; Accept/Select have this=ESI (kept), player=AL; all return AL.
#include "game/raceobj.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_inClob)();
static void (*volatile g_inClob2)();
static volatile int g_inSink[24];

bool CInput::MenuAccept(char player)
{
    if (player < 0)
        g_inSink[2] = 1;
    g_inClob();
    acceptPad = padOfPlayer[0];
    return pads[1].index != 0;
}
bool CInput::MenuSelect(char player)
{
    if (player < 0)
        g_inSink[3] = 1;
    g_inClob();
    acceptPad = padOfPlayer[1];
    return pads[2].index != 0;
}
static void __fastcall InMenuSink(int a, int b) { g_inSink[20] = a + b; g_inClob2(); }
PIN_FUNC(InMenuSink);
bool CInput::MenuBack(char player) { g_inSink[16] = player; InMenuSink(1, (int)this); return g_inSink[17] != 0; }
bool CInput::MenuUp(char player) { g_inSink[16] = player; InMenuSink(2, (int)this); return g_inSink[18] != 0; }
bool CInput::MenuDown(char player) { g_inSink[16] = player; InMenuSink(3, (int)this); return g_inSink[19] != 0; }

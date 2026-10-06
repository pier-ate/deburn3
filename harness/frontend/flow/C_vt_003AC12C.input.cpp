// CInput::MarkActive (game_006) / GetPads (game_002) as stand-ins: the real bodies give the real
// conventions (MarkActive: this=EDX, player=AL). ReleasePlayers (0x21920, this=EDI) is a stand-in.
#include "../../../src/game/game_006.cpp"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "../../../src/game/game_002.cpp"

// Unused by the case; defined so the included files link.
static volatile int g_inSink;
static void (*volatile g_inClob)();
void CMenuInput::Update(CPad *, float) { ASM_OPAQUE(); g_inSink = 1; }
void CInput::SetRumbleEnabled(bool) { g_inSink = 2; }
void CInput::OutputRumble() { g_inSink = 3; }
bool CPad::IsComboHeld() { return g_inSink == 4; }
bool CPad::AnyButton() { return g_inSink == 5; }

// 0x21920: this=EDI (kept across the call-outs), no stack arguments.
void CInput::ReleasePlayers()
{
    int n = g_inSink;                   // as CGameObjStartup::Shutdown: this reaches EDI
    g_inClob();
    g_inSink = ((int *)this)[2] + n;
    g_inClob();
    g_inSink = ((int *)this)[3] + n;
}

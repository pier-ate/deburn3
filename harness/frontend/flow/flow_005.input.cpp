// CInput::IdleTime / MarkActive (game_006) with their GetPads (game_002) as stand-ins: the real
// bodies give the real conventions (this=EDX, player=AL, IdleTime returns XMM0).
#include "../../../src/game/game_006.cpp"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "../../../src/game/game_002.cpp"

// Unused by the case; defined so the included files link.
static volatile int g_inSink;
void CMenuInput::Update(CPad *, float) { ASM_OPAQUE(); g_inSink = 1; }
void CInput::SetRumbleEnabled(bool) { g_inSink = 2; }
void CInput::OutputRumble() { g_inSink = 3; }
bool CPad::IsComboHeld() { return g_inSink == 4; }
bool CPad::AnyButton() { return g_inSink == 5; }

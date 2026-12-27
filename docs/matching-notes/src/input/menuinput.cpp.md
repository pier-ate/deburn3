# Matching notes: src/input/menuinput.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00017750 CInput::ActivePadsConnected

---- game_001.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00017750

## 0x000179D0 CInput::ButtonAPressed

FUNCTION: 0x000179d0 ?ButtonAPressed@CInput@@QAE_N_ND@Z
esc11 constant-hoist order: matches with the dead zone as an extern const (g_k384A80, defined in a nogl harness file), not the kPadDeadZone constexpr (ddcb5)
Analogue value 12 of the player's pads, optionally only on the frame it was pressed.

## 0x00017BB0 CInput::GetPads

---- game_003.cpp until q2x (tools/filemerge.py) ----

## 0x00017C50 CInput::UpdateRumble

---- game_004.cpp until q2x (tools/filemerge.py) ----

## 0x00017FF0 CInput::SetLargeHold

---- game_005.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00017ff0

## 0x00018110 CInput::ResetMenus

---- game_006.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00018110
Clears every pad's menu axes and auto-repeat states.

# Matching notes: src/frontend/screens/screens_002.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000722C0 C_vt_003AC054::Open

FUNCTION: 0x000722c0 Open@C_vt_003AC054  (esc674 MATCH 13 -> 0, harness only: the real FindVehicleIndex 0x157720 loop in the driver instead of the SS_FINDVEHICLE leaf model; history: game takes this=ECX and canRestart=AL (copied to BL); harness this=EAX, canRestart direct; remaining: vehicle pair loaded into EAX/ESI vs game EAX=[+0x74], ECX=[+0x70], and the text/help register order; tried: case 4/5 labels swapped (0xFD/0xFC, from the jump table), if/else for index<0 (score 43), CgsID local (worse), ternary on the mask vs if/else on m_04 (0x10 vs 0: score 20, kept); suspect: convention/register homes; esc297 20 -> 19: the Show 0xC4AC0 stand-in (SS_C4AC0) read `this` after its clobber call, so it took this=ESI; with this dead before the call it takes EAX as the game; left: the CgsID pair (ours reuses ESI=link for the high half, which forces the low half to load first; the game keeps ESI and loads high, low into EAX, ECX) and the text-bank load registers; best score 19)
The title shown depends on the game mode (slot 13 of the mode object).

## 0x00072480 FeExitScreenWhenIdle

---- screens_003.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00072480
Called from the game-mode code at 0x2A5C2: leave once the current screen is idle (phase 5).

## 0x00072500 C_vt_003AC054::Slot0

---- C_vt_003AC054.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00072500
While idle: after three seconds in the menu state, a restartable menu resets the front end;
a closable one leaves on pad 0's confirm, or pad 1's while the special mode is running.

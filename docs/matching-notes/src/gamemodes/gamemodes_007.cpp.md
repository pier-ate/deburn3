# Matching notes: src/gamemodes/gamemodes_007.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00026050 C_vt_003A9170::V02

FUNCTION: 0x00026050 ?V02@C_vt_003A9170@@UAEXXZ
w49h 399 -> MATCH: (1) the harness stand-ins of CB3HUDManager::Setup (this=EBX, the esc77 loop recipe) and
BreakerRefresh (real body over a BreakerId stand-in) now have the game's conventions: `this` stays in EBP;
(2) the racer-timer loop is `i = 0; if (i < numRacers) do {} while (++i < numRacers)` (the for form unrolls x4);
(3) the music mode 6 is the forwarded SetMode (the game skips the m_mode == 4 test on the default path);
(4) `hidden` is declared before the m_52 block (the zero register is shared), m_40 = 4 before Func_72A30.
The game tests AL after NoFlowActive, hence the (char) cast: its body sets all of EAX (`mov eax,1`), and
race_003.cpp's definition loses its MATCH as `bool` (0 -> 6, checked 2026-11-22), so it stays int.
Slot 2 of the single-race modes. State 1: with the intro flag (m_50) the music switches to mode 6
and, once the front end has released the flows, the race starts (state 2); without it the front
end screen is left when the music state is 13. State 2: music mode 6, then the view flag.
State 3: arms the racers' timers (3 s) and ends the race once every local racer has finished
(hud hidden; laps; or the delay), going to state 4 or 5. State 5: back to the front end.
Every state ends with the per-racer score update.

## 0x00026A30 C_vt_003A9170::V09

The kick of OnV21: its CVec4 sits in an inlined helper, so OnV21's own body holds no aligned object
(esc44) and Func_111750 keeps racer=EBX (without it: 27).

## 0x00026A70 C_vt_003A9170::V21

FUNCTION: 0x00026a70 ?V21@C_vt_003A9170@@UAEXPAUCRacer@@H@Z
esc144: MATCH once the 0x111750 stand-in has the game's registers (racer=EBX, mgr=ESI, two own values in EDI/EBP).
Slot 21 (ret 8): the other car's flags say it was hit hard; flag the racer and kick the slot car.

`CRacer *other = (CRacer *)arg;`
q31x: slot 21 hands a racer over as an int

## 0x00026B90 C_vt_003A9048::V23

q31x: slot 23 of the 0x3A9170 family, the same body once more; the linker folds the two.

q31x: slot 18 of 0x3A9170 and 0x3A9650, the body of CModeCRacing's 0x2BFE0 once more; the linker folds the two.

## 0x00026C20 C_vt_003A9170::Func_26C20

FUNCTION: 0x00026c20 ?Func_26C20@C_vt_003A9170@@QAEXXZ (m48x 7 -> MATCH, 12 builds: only the session's register was left,
EDX in the game, EAX in ours; see the call of OnQuit. The inlined copies at 0x25271 / 0x26F51 have it in EAX, the vtable in EDX.)

m48x, only for the match: mode->OnQuit() (slot 7) through the vtable, with the session as an EDX argument that the callee
does not read. It costs no instruction and makes the session want EDX, as in the game; the plain call gives it EAX.

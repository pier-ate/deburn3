# Matching notes: src/race/incamerastate.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00168360 Flow_PickSubState

esc526: taken at each use (the game reloads the flow per arm; locals at the top hoisted `lea edi,[flow+0x2F0]`).

## 0x00168380 C_vt_003A9398::OnMessage

FUNCTION: 0x00168380 ?OnMessage@C_vt_003A9398@@UAEXHHHH@Z
h8a (385 -> MATCH): the real playerflow.cpp bodies in the harness (385 -> 102), CFlowTimer::Start expanded, the start
view begun in each arm instead of through a flag, and +0x18 is a CRandom (seed), not a state id. Only notify 0xB
restarts the start-view timer; notify 9 does not.

esc526: arms in the game's layout order (jump table 0x1689EC via the byte map 0x168A20: 0x14, 0x15,
7, 8, 9, 0xA, 0xB, 0, 0xF, 0x12, 0x16, 0xE); 9 and 0xB are two separate copies in the game.

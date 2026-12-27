# Matching notes: src/frontend/flow/inevent.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00067420 C_vt_003AC148::OnMessage

FUNCTION: 0x00067420
(esc311: matches again once 0x674A0's CVec2 sits in a call-free forceinline helper: a CVec2 in
0x674A0's own body re-homed the shared callees' register params - SetState's EDI arg, FindState's
EBX this - on the stack, and this function then tail-jumped into SetState.)
Sub-state at +0x58: 0 = waiting for the options dialog's result, 1 = result handled through slot 1.

## 0x000674A0 FlowOptionsResult

FUNCTION: 0x000674a0
esc515 15 -> MATCH: the driver's 0x82FC0 stand-in ends with a call to a noinline EDI-param callee (the game's
`mov edi,0x5509AC; call 0xD3AF0`), so it writes EDI and takes this in EAX like the game.
History (was NONMATCHING frame/alignment): the game has an and esp,-8 frame (push ecx, ebx saved; the switch dispatch runs after the pushes) and our build has no frame; CONV_ALIGN_OBJ() in a call-free forceinline helper (esc311: 204 -> 180; directly in the body it scored 196 but re-homed SetState/FindState's register params on the stack and cost 0x67420 its match) does not realign it; tried: CONV_ALIGN_NEED() at top (204), CONV_ALIGN_NEED() in each W arm (204, worse), ALIGN_NEED in driver stand-ins for 0x828F0/0x82FC0 (no change); suspect: provider count is 3 (self + 0x828F0 + 0x82FC0), needs a 4th W callee (0x146E0 SetState is ALIGNED in alignscan, not tested as W); best score 196; esc513: frame back, 15, see below)
esc504: the driver's 0x828F0 stand-in now takes this in EBX as the game (two locals across its calls take ESI/EDI):
174 -> 145. Tried: CONV_ALIGN_OBJ() in the body with the two SetState calls through a forceinline wrapper (172:
still no `and esp,-8`, and 0x828F0's EBX this re-homed again). Left: the frame, and g_raceMusicId's two halves
stored high first (game low first).
esc513 145 -> 15: the frame came from the driver's 0x828F0 stand-in using W4A_NEEDS_ALIGNED() (escaping CVec2 + shared
aligned leaf) instead of ALIGN_NEED(); FlowAlignObj() is still needed (without it 145: two W are enough, self + 0x828F0).
Then the case 76/77 arms before case 65 (the game's block order) and one g_raceMusicId store before the mode test
(low half first). Left: 0x82FC0's stand-in takes this in ESI where the game passes EAX (its own frame copies it to EDI).
Result of the options dialog (code = the button / message id).

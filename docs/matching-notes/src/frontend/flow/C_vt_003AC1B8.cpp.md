# Matching notes: src/frontend/flow/C_vt_003AC1B8.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00066490 C_vt_003AC1B8::OnMessage

Through EventView() itself, not the `ev` reference: stores through the reference may
alias the (escaped) screen manager and force the car on show to be re-read (esc242).

## 0x00066AC0 C_vt_003AC1B8::ShowCar

FUNCTION: 0x00066ac0  (h5p 38 -> MATCH: EventView() written at every use, no reference local for it (with one: 51-65).
History: esc394 124 -> 38: OpenCarShow's isTeam/flag/one are bool in the header now (the int declaration made our call widen both with movzx; the flag now lives in the game's byte slot read back as a dword); left: allocation, the game keeps the mode in ESI and the owner id in ECX:EDX, ours mode ECX, owner EDX:ESI, and the shade load sits after the IsTeamEvent call in the game; tried: switch, if-chain, int flag, mode local, owner declared first (38), `flag = true; if (..) flag = false;` (69); esc396: the IsTeamEvent stand-in now clobbers only EAX like the game (xmmclobber GP row gone): no change, 38; `ev.m_mode` re-read for the switch and/or the `== 3` test gives the game's mode=ESI, owner=ECX:EDX but the zero register becomes owner.hi instead of owner.lo (the `0x463C64` / null tests and `false` stop using it) and the `== 1` compare shares the `1` of `flag = true` (51 both ways))
f11b (38, no change): the whole diff is one rotation (game owner.lo/zero ECX, owner.hi EDX, mode ESI; ours EDX,
ESI, ECX). `owner = 0` after the m_phase store: identical code (38). No mode local (ev.m_mode in the switch and
in the `== 3` test) with m_phase before owner: mode ESI, owner ECX:EDX as the game, but the shared zero is again
owner.hi and the flag set-up changes (53, 61 instructions).
f40b (38, no change; 19 variants): two basins. 38 (rotation): mode declared first / after the m_phase store,
`CgsID owner; .. owner = 0;`, a `team` local for IsTeamEvent, a `slot` local, flag as `!(a && b)`. 51 (mode ESI,
owner ECX:EDX, but zero = owner.hi and a shared `1`): any re-read of ev.m_mode (switch, test, or both), with the
flag as `!(..)`, `!= ||`, inverted if/else. Worse: a `case 3:` arm for the flag 87-89, nested ifs 53-123.
IsTeamEvent 0x5EB90 takes no register argument (convprobe), so mode's ESI is not an argument home.
Shows the car chosen for the current slot on the car-selection screen. `this` is unused (the
original is a member; LTCG dropped it and the callee keeps the member's `ret 0xC`).

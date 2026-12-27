# Matching notes: include/score/scoreprogress.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x00197680 / 0x001976D0 (CB3Score::RegisterNetworkSlam / RegisterNetworkTradingPaint):
flag in AL, racer in EDX, two stack arguments (ret 8): the other racer's progress ([esp+4], read at +0xC8)
and a value passed through to the impl (esc223/esc226: Slam has the same declaration as TradingPaint).

Same-TU callees of the registration functions (placeholder names).
0x001989A0 (mine=EAX, other/arg/flag on the stack, caller-pop). esc226: `mine` is declared between the first
stack param and the rest; (other, arg, flag, mine) built RegisterNetworkSlam 0x197680 with racer=EAX/flag=EDX
(18), (other, mine, arg, flag) gives the game's flag=EAX/racer=EDX (with CONV_STACK on its value: MATCH).
esc479: returns bool like TradingPaintImpl (the game ends `mov al, 1` at 0x198E4E; no caller reads it).

The pass-through arguments of the paint-trade path are one-member PODs passed by value (esc384 / esc688): LTCG
drops an unread scalar parameter but keeps an unread aggregate, and an aggregate never takes a register.
Func_197F90 0x197F90 never reads its SMeetArg, TradingPaintImpl never reads its SMeetFlag, yet every game
caller pushes them (0x197708: `push eax` flag, `push ecx` arg, then b and a; `add esp,0x10`).

0x001987A0: plain cdecl, a / b / arg / flag all on the stack (esc688: with `int arg, bool flag` LTCG took arg in
EAX and dropped flag, so RegisterNetworkTradingPaint 0x1976D0 lost its flag=AL / racer=EDX convention in the
whole-program link).

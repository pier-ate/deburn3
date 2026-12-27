# Matching notes: src/frontend/flow/C_vt_003AC10C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AC10C: the game's source file of row 129 of config/xcu/header_profiles.csv. Part of flow_003.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`#include "frontend/loadscreen.h"`
g_frontEndRequest (p3x: its bytes were 14 globals here)

## 0x00064500 __declspec

An empty helper called from the inner switches' empty cases (likely a trace call compiled out in retail):
without a call there the compiler folds `switch (g_flowSaveScrState)` away, the game keeps its `sub eax,2`
tests and the `dec eax` of cases 3 and 4 (esc413, h19c, 0x64580).

## 0x00064580 C_vt_003AC10C::OnMessage

FUNCTION: 0x00064580 ?OnMessage@C_vt_003AC10C@@UAEXHHHH@Z
Matching (h19c 19 -> 0): the three inner state switches have a case 4 like their case 3 (compiled out): two such cases
keep the first `je` and one `dec eax`, one case alone folds both.
History: h1l 85 -> 19: results 0x31 and 0x32 leave through `break`, not `return` (0x31's tails become the kept copy, 0x32 jumps back). Left: result 0x30 loses its `je` to the common exit and the case-3 `dec eax`: the game's case 3 holds something the compiler removes only after the branches are laid out (a real store there keeps both: 20). No change: a dead load, an if or a loop or a nested switch over FlowSaveNop, a self store, a parameter store, `__asm {}`, a default arm, either case order, if chains (51). SUPERSEDED history: all instructions match but block layout: the game keeps the first copies of the shared FlowPickNext() call (right after the case-2 SetState arm; ENTER jumps back to it) and of the open-save-flows tail (inside case 0x31; 0x32 jumps into it), we merge both at the last copy; tried: noinline FlowPickNext, goto label pickNext, OpenSaveFlows written twice (needed for the esi=3 constant), goto open; esc413 183 -> 149: results 0x30/0x31/0x32 are `switch (g_flowSaveScrState)` with cases 2 and 3 (the game's `mov eax,[g]; sub eax,2; jne` and the leftover case-3 `dec eax` that 0x31/0x32 cross-jump into), the empty cases calling FlowSaveNop() so the switch survives (173 without it); left: 0x30's `je` to the common exit and its `dec eax` (ours folds both), and the first-copy placement of FlowPickNext and of the 0x31 tails; esc511 149 -> 85: the ENTER arm as an if / else if / else chain puts FlowPickNext at the game's first copy; left: 0x32's `g_flowSaveScrState = 0x10` and OpenSaveFlows tails are kept in 0x32 and 0x31 jumps forward to them (the game keeps 0x31's, 0x32 jumps back); tried for that: both dev tests as if/else chains with no return (either polarity), no change; esc623: only 0x32 as `if (dev == 0 || dev == 0xD) OpenSaveFlows(); else state = 0x10;` (the game's 0x32 shape), identical build)
The load-confirm flow state (g_menuFlow+0x4D8): forwards screen results to the screen at
g_screenMgr+0x3174 and, when the memory unit check passes, opens the save flows.

`break;`
not `return`: the copy of the 0x31 / 0x32 tails the game keeps is this one (h1l)

esc511: one if / else if / else chain with no returns in the arms: its FlowPickNext() copy
cross-jumps back into case 2's (the game's first copy); `goto pickNext` or an arm with its
own `return` placed the shared copy here (149 -> 85)

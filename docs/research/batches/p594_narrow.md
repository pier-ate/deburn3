p594_narrow

va | size | status | attempts | note
0x6E4C0 | - | NONMATCHING | 9 | OnMessage AL load unchanged (49 diff lines before and after). Tried: local char/bool at top of case 3 (zero reg flips to EBX, worse), local in the else block, `&` with bool, forceinline helper (state, char/bool flag) with &&, ?:, early-return, inverted `!=0x17 || !flag`. MSVC always sinks the byte load after the jne; the game's unconditional hoisted `mov al,[flag]` (+ `cmp al,dl`) was not reproduced. Source restored to the original shape (plus a nested else block, same code).
0x1AE340 | 0x3AE | NONMATCHING (convention fixed) | 9 | Entry now flag=EBX, mgr stack, ret 4. Cause: the game's frame is `push ebp; mov ebp,esp; and esp,-8` (ebp = frame pointer), so only EBX/ESI/EDI hold values and the flag param keeps EBX instead of EBP. Fix: CONV_ALIGN_OBJ (dead CVec2) in a __forceinline helper with real work (PrepareReflect: cam/fov + ReflectView), plus the lit-stream call through a __forceinline wrapper (PrepareDrawStreamLit). CONV_ALIGN_NEED does not realign; CONV_ALIGN_OBJ in the body cost RenderGroup 0x1AD050 and RenderStreamLit 0x1AD7A0 (fixed by the helper form). Callers 0x1AE2A0/0x1AE2F0 MATCH with the real body. Real body now always compiled (B3_PREPARE_CASE guard dropped in src and harness; stand-in removed). Remaining ~226 diff lines in the body, not analysed.

TU counts (progress.py --force): debug/entitymgr 24/39 -> 25/39; frontend/flow/C_vt_003AC170 8/11 -> 8/11.
(No other TU includes entitymgr.cpp as harness code; other harness files only mention it in comments.)

New matching rule: an own-body deleted CVec2 realigns the frame and gives a direct EBX param (ebp becomes the frame pointer), but takes EBX from callees (R11); put CONV_ALIGN_OBJ in a forceinline helper with real work and wrap the subtree-root calls in forceinline wrappers (esc73/esc44); this kept RenderGroup/RenderStreamLit. When our function has 4 callee-saved values live and the game only 3 + spills, look for `and esp,-8` in the game's prologue.

Files changed:
src/debug/entitymgr.cpp
src/frontend/flow/C_vt_003AC170.cpp
harness/debug/entitymgr.prep.cpp
harness/debug/entitymgr.standins.cpp

Merge items: none. symbols.csv rows: none. Pack gaps: none.

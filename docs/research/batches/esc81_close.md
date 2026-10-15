esc81_close report

Result: 2 MATCH of 17 assigned (14 attempted with variants or analysis, 3 not attempted). No TU lost a match:
per-function match sets compared before/after (build/agent_esc81/before.json vs after.json; every edited TU rebuilt
with progress.py --force, plus C_vt_003AC03C, whose driver #includes C_vt_003AB4E0.cpp: 4/5 before and after).

va | size | status | score before -> after | attempts | cause / note
0xBD5E0 | 332 | MATCH | 8 -> 0 | 1 | FeVehicleIndexInClass(GetNthOfClass(cls,n), true): the game pushes the constant 1 AFTER the inner call (CgsID in EDX:EAX); the nested form pushes it first. Fix: CgsID id = GetNthOfClass(..); FeVehicleIndexInClass(id, true). (The old note about EBP was stale.)
0xD4180 | 350 | MATCH | 9 -> 0 | 3 | button pivot {0.5,0.5}: the game hoists the identical pivot stores (and mov ecx,5) above `je` into the slot the text arms' pivot used ([ebp-0x1c]), i.e. the pivot is declared inside each arm: `if (alt) {CVec2 pivot(..); SetupButton(pos5,..)} else {CVec2 pivot(..); SetupButton(pos1,..)}`. One btnPivot in a block before the if got its own slot ([ebp-0xc]); one function-scope pivot reassigned: 57 lines.
0xCFDE0 | 351 | NONMATCHING | 7 -> 7 | 1 (4 variants) | the width-loop head: the game loads cursor (EDX) and end (EAX), then `add edx,2`; ours `lea edx,[eax+2]` before the end load. Tried: mirror of the matching sibling CFCC0 (`Raw(0x30CC)++; if (Raw(0x30D0) == Raw(0x30CC))`), cur/end locals in either order, `+= 1` inside the compare: all the same or worse. Temp-register tie.
0x70ED0 | 274 | NONMATCHING | 8 -> 8 | 1 (3 variants) | `mov edx,3` is scheduled between `push 0x108` and `push this` for Func_D4700 (all ~60 other call sites of 0xD4700 set EDX after `push this`). Tried: a forceinline ShowHint(flags,c) with Release-if-active + D4700 (with and without the widget as a reference arg), widget pointer local: same or worse.
0x84CF0 | 216 | NONMATCHING | 8 -> 8 | 1 (4 variants) | tail: the game keeps the screen in ECX and builds the 1/2 mode in EAX; ours swaps. Tried: g_options.m_3A by name, mode local + player pointer local, screen copy local, direct g_options index in the loop: all identical (8). NextSoundtrack 0x84BA0 ends with the same tail.
0x8AB50 | 275 | NONMATCHING | 8 -> 8 | 0 (analysed) | pushed-address temps EDX/ECX swapped (lea this+8); same tie as ResetDetail 0x8B180. Not tried further.
0xBA990 | 356 | NONMATCHING | 8 -> 8 | 1 (3 variants) | `xor ebx,ebx` scheduled after the m_67/m_66 stores (game: before). Tried: m_65 = false first, between the two flag stores, before the layer locals: worse (store order is kept).
0xBF860 | 628 | not attempted | 8 | - | 8 regalloc.
0xCB040 | 420 | not attempted | 9 | - | regalloc only (xmm2/3/4 rotated); tryfn failed twice on a race with another agent's variant file in the shared harness folder.
0x6A100 | 47 | NONMATCHING | 11 -> 11 | 1 (4 variants) | lazy save (ltcg-matching "Lazy saves"): the game pushes ESI in the entry block (after cmp, before jne) and pops it on both exits; ours shrink-wraps it into the arm that calls 0x8C920 (this=ESI). Tried: negated if/else, switch with default, plain if/else, mode local. Only one path uses ESI; matched siblings with entry pushes (0x64500, 0x67880, 0x67B40) use the register on every path.
0xB5AE0 | 658 | not attempted | 11 | - | 10 regalloc + 1 operand.
0xB8730 | 284 | NONMATCHING | 11 -> 11 | 2 | caller-side: its callee CFeTallySprite::Setup 0xB6ED0 gets this on the stack (ret 0xC) instead of EAX. Setup improved: +0x28 is a float store (xorps/movss) in the game, now `*(float *)&m_28 = 0.0f` (removed 1 different + 1 extra in Setup). Tried: ALIGNED_FRAME noinline callers for AddTallyRow/Rebuild in the driver: no change, reverted. Left in Setup: this=stack, and the game stores draw (+0x3C) before invY/invX.
0xEA640 | 784 | not attempted | 11 | - | 4 regalloc + 2 moved (triaged only).
0x61E00 | 56 | NONMATCHING | 12 -> 12 | 1 (4 variants) | scheduling: the game pushes b, stores m_dirty = 0, loads g_profile (ESI), pushes a; ours loads g_profile before the pushes. Tried: store then profile local, store then direct g_profile reads, guard-clause form: 5-7 lines (base 5). A forceinline helper variant did not build.
0x6E410 | 102 | NONMATCHING | 12 -> 12 | 0 (analysed) | the same lazy save as 0x6A100: EDI (SetState's state register, value 1) pushed at entry, popped on every exit; only one arm uses it. Annotation's list of tried forms already covers the if/switch shapes.
0x85DB0 | 428 | NONMATCHING | 12 -> 12 | 1 (6 variants on the callee) | the old note (EDI/frame) is stale: the only diff now is the call to Func_85880 0x85880 (game this=EAX, ours pushes this) plus movzx vs xor/mov dx. Root cause in 0x85880: its this lands in EBP (stack param) where the game has EDI. Found in 0x85880: the game writes body fields directly off this (not through a body pointer), stores count and then columns through a header pointer (lea ebp,[edi+0x10]) first, and reads each range row's style through the items pointer. A header-pointer + direct-body variant gets the body offsets right but this stays in EBP (58 -> 60 lines). Notes in the 0x85880 annotation.
0x98370 | 85 | NONMATCHING | 12 -> 12 | 0 (analysed) | game copies this into EBX at entry (988D0 takes this=EBX); ours keeps ECX and copies only in that arm. Same family as the lazy saves; the annotation already lists many tries.

New rules (docs/RULES.md esc81 line; docs/research/ltcg-matching.md "esc81_close"):
- `f(g(..), K)` where the game pushes K after g's call (ours before): g's result is a named local first (0xBD5E0).
- Identical stores hoisted above a branch into a slot an earlier arm's local used: declare the local inside each
  arm; a block-scope local before the `if` gets a slot of its own (0xD4180).
- Observation: 0xB6ED0 stores CFeSpriteDef+0x28 as a float (the field is an int for text/icon sprites).
- Lazy saves: two more cases (0x6A100, 0x6E410), both where only one path uses the register; survey script
  build/agent_esc81/lazy.py (callers of a register-param callee: entry pushes + harness status).

TU counts (before -> after):
frontend/widgets/C_vt_003AB4E0.cpp 23/29 -> 24/29
frontend/widgets/C_vt_003AB5D0.cpp 6/12 -> 7/12
frontend/widgets/widgets_002.cpp 10/20 -> 10/20
frontend/screens/screens_024.cpp 2/6 -> 2/6 (annotation only)
frontend/screens/C_vt_003AC03C.cpp 4/5 -> 4/5 (its driver #includes C_vt_003AB4E0.cpp)
unchanged (not edited): C_vt_003AB5A8 15/30, C_vt_003AC0E8 3/4, C_vt_003ABED4 5/12, C_vt_003ABF04 14/21,
C_vt_003AB4F0 2/8, C_vt_003AB578 5/7, C_vt_003AB568 3/5, C_vt_003AC1F0 2/3, C_vt_003AB488 1/3, widgets_007 3/17,
loadscreen 37/44, C_vt_003AC170 8/11, C_vt_003ABE54 4/10

Split corrections: none.
Merge items: none (no shared header changed; harness/frontend/widgets/widgets_002.drv.cpp was edited for one
experiment and restored, git diff is empty).
Proposed symbols.csv rows: none.

Files changed:
src/frontend/widgets/C_vt_003AB4E0.cpp
src/frontend/widgets/C_vt_003AB5D0.cpp
src/frontend/widgets/widgets_002.cpp
src/frontend/screens/screens_024.cpp
docs/RULES.md
docs/research/ltcg-matching.md

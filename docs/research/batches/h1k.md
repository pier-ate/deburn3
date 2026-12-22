Batch h1k (Opus), wave h

Result: 4 new MATCH, 2 improved, 6 tried of 16 assigned; 0 lost. src/race/race_001.cpp 33/41 -> 37/41 matched.
Checked with `progress.py --force --no-map src/race/race_001.cpp` and `tuscore.py --cmp` after the last edit.

va | size | status (old -> new score) | attempts | note
0x164ad0 | 0x15f | MATCH (105 -> 0) | 48 | FlowQueryCb: a pointer local named between two guards on the same bool
0x1662a0 | - | MATCH (91 -> 0) | many | CFlowPartState::Func_1662A0: FlowSnapCopy(dst, src), key tangent copied as a struct, PickOtherShot wrapper
0x1664e0 | - | MATCH (42 -> 0) | many | CFlowSnapshot::Func_1664E0: slot local in FlowOffTrack, owner re-read into a local after the branch
0x165fa0 | - | MATCH (30 -> 0) | many | CFlowPartState::Func_165FA0: FlowSnapCopy, slot local
0x1659a0 | 316 insns | NONMATCHING (157 -> 18) | about 90 | CFlowPartState::Func_1659A0; left: EAX/ECX at the StartShot call, operand order of the last addss
0x166c90 | 56 insns | NONMATCHING (63 -> 28) | about 65 | CFlowPartState::Func_166C90; left: EAX/ECX/EDX one step off after KeyLookup, two points in crossed XMM registers

not-attempted: race_001 0x164DB0 (51), 0x1645A0 (79); gamemodes_007 0x25CC0 (31); eventrecords 0x5F7B0 (32),
0x5F0A0 (122); gamemodes_013 0x2A720 (85), 0x2AF10 (90), 0x2A180 (129); game_010 0x5DD40 (120); strikeout 0x55150 (147).
The five other TUs are unchanged (only base scores were taken).

Permuter, 0x1659A0 (3 workers): best 10 against 18. Not applied: it duplicates the timer block for m_2C == 3 and == 2 and
adds meaningless temporaries. Its duplicated block, flags local, flow local and state local tried by hand: 18 each.
The variant is in build/permuter/race__race_001__0x1659a0/best.cpp.

## New rules
1. Two adjacent guards on the same bool whose shared test is hoisted / threaded in our build but lazy in the game:
   there is a statement between them. A pointer local (`float *score = &e->score;`) separates them and costs no code.
   0x164AD0: guards adjacent 105-183 (about 35 forms), `w = score` between 34, `f = 1.0f` 53, pointer local 0.
2. The game sets ECX before EAX for a two-pointer callee and ours EAX first: the argument roles are crossed. Declare the
   callee (dst, src), source last; argorder.py's REG-DIFF rows show it. 0x15B170 FlowSnapCopy: 0x1662A0 21 -> 9,
   0x165FA0 30 -> 16, 0x1659A0 157 -> 149.
3. A copy function with dst=EAX, src=ECX returns dst (operator= shape). Camera harness, 0x15B170: (dst, src) returning void
   scores 42 (registers swapped), returning dst scores 0. The old member form (this = src) also scores 0, so the callee
   alone does not decide between them; the callers do (rule 2).
4. A pure EAX/ECX/EDX rotation can come from an unnamed value earlier: name the converted argument
   (`int slot = ...->m_19BC;`). 0x165FA0 16 -> 0; 0x1664E0 42 -> 17. Naming another value or a signed char did not do it.
5. A forceinline wrapper that takes a loaded value by value rotates the registers after it. Read it inside the wrapper or
   take it by reference. 0x1662A0 9 -> 0; `const CVec2 &half` 0, a typed read without the reference 67.
6. A one-float struct copy gives an integer `mov` and makes the next access re-read the pointer; a float copy goes
   through XMM0. 0x1662A0.
7. `mov eax,ecx` copy of a pointer: re-read the OWNER into a local after the branch and go through it at each use.
   0x1664E0: owner local 0, shot local 17, no local 21.
8. A float parameter the game keeps in XMM5 while ours folds `[ebp+8]` needs more uses: repeat the short tail
   (`m_18 = dt + m_18; return;`) at two early exits instead of `goto done`. 0x1659A0 149 -> 118; one exit 149-181, all 489.
9. The first field store of an inlined helper that is re-read before the next store, and not tail-merged with the other
   call of the helper: the caller sets the field through the owner before the call and the helper reads it back through
   its own pointer. 0x1659A0 98 -> 24 (FlowTimerRestart).
10. `mov al,1; jbe; xor al,al` with earlier exits jumping to the xor: an inline helper with a bool local, called after
   an early `return false`. `&&` forms and direct returns do not give it. 0x166C90 (58-64 -> 35, 28 with the table pointer
   read before the index pair).

## Merge items
1. REQUIRED before a whole-program link. src/camera/C_vt_003A93D0.cpp still defines 0x15B170 as
   `CFlowSnapshot::Apply(void *dst)`, but race_001 now calls `FlowSnapCopy`, which has no definition outside the harness.
   In that file: `extern inline __declspec(noinline) void *FlowSnapCopy(void *dst, const CFlowSnapshot *src)`, `s` from
   src, `return dst;` at the end, and the FUNCTION annotation naming FlowSnapCopy. In
   harness/camera/C_vt_003A93D0.drv.cpp HarnessEntryApply calls `FlowSnapCopy(dst, s)`. Then remove the `Apply` declaration
   from include/race/flowrecord.h. Tested in a scratch copy under another name: 0x15B170 stays at score 0. The rest of the
   camera TU's scores in that form were not reviewed: run tuscore --cmp on it when landing.
2. Check 0x164AD0, 0x1662A0, 0x1664E0, 0x165FA0 in the next ltcgfull run; no whole-program link was run here.
3. include/race/flowrecord.h gained one free-function declaration. The other TUs that include it were not rebuilt.

## symbols.csv rows
None new. 0x15B170's name changes to FlowSnapCopy if merge item 1 lands.

## Split corrections
None.

## Behaviour bugs
None found. `datacheck.py --all` has one race_001 row, INFO for 0x164480 (same value, unlisted static).

## Files changed
src/race/race_001.cpp
harness/race/race_001.standins.cpp
include/race/flowrecord.h
build/reports/h1k.txt

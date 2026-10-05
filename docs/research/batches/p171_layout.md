p171_layout - block-layout retries

va        | size  | status       | attempts | note
0x0007AB90| 0x8A  | MATCH        | 1 | StoreName: put the whole tail (SetItemOn/m_keyboard=0/Func_CDDD0) + return inside each switch case (no shared `item` local); the game's single deferred `add esp,4` then appears
0x001C9C80| 0x15C | NONMATCHING  | 8 | Load: 88 -> 2 differing lines. Fixes: second loop tests `if (!(state & 0x100))` (we had it inverted) and the list link is `if (!head) fresh->next = 0; else {fresh->next = head; head->prev = fresh;}` (puts the head!=0 arm out of line like the game). Left: in the BankRead(0,...) block the game emits `xor ecx,ecx` before `xor edi,edi` (we swap); tried none/noname locals
0x001B4CF0| 0x1DB | NONMATCHING  | 8 | Poll: case layout now equal (source order default,4,7/8,5,1,11,0; every case returns `m_state = m_current->m_state`) and HighPart test as `if (High > 0 || Low > 0x7FFFFFFF) {clamp} else {..}`; left 6 lines: `wait` is in EDX (WaitIO has CONV_STACK(wait), now added) where the game keeps it in ECX and loads the state into EDX
0x0008B370| 0xCA  | NONMATCHING  | 5 | CompareBoardRows: unchanged (A/B goto labels 59 vs 61 baseline; two-ifs flag pairs 78). Game shares ESI-saving exits across the a[1] and a[1]==0 paths (push esi hoisted before the split); we push late. Last score compare becomes setle/dec in ours (jl/jg in the game). Permuter candidate
0x000AC760| 0x1BC | NONMATCHING  | 8 | Func_AC760: 96 -> 52 differing lines. The bool result of `BuddyRosterIsBlocked(entry)==1` is stored to the parameter slot ([esp+14h]) in the game: reproduced by keeping `bool blocked` and using it in the final condition (`error == 0 && blocked`). Left: game hoists `mov ecx,&w0E70` above the jne (both prompt arms start with it) and the null/not-blocked paths use a `mov ecx; jmp` stub; ours has no hoist/stub
0x0014FC30| 0x45  | MATCH        | 2 | Func_14FC30: `if (t==0) goto A; if (t==1) goto A; if (t==2) goto B; if (t==3) goto B; if (t==4) goto A; if (t==5) { A: callA; return; } if (t==6) { B: callB; }` (goto INTO the if blocks). switch with merged cases 22 lines.

Counts: 2 matched / 6 attempted / 6 assigned. Per-TU: screens_014 2->3 of 4, audioengine 55/71 (same), savedevice 9/12 (same), C_vt_003ABF04 9/16 (same), C_vt_003AC0F0 8/10 (same), audio_015 9->10 of 23. No match lost.

New rules (ltcg-matching candidates):
1. Goto targets INSIDE the later `if (x == K) { label: ... }` blocks reproduce a compare chain where each handler is laid out after the last test that reaches it and the following test follows it (0x14FC30). A switch with merged case labels does not.
2. When the game has ONE `add esp,4` after a join following two cdecl calls in separate arms, put the join's code (tail + return) in each arm: cross-jumping then defers the pop to the common tail (0x7AB90). Setting a shared `item` variable and breaking out gave a per-arm pop.
3. `if (A || B) {rare} else {common}` puts the rare arm last (esc23 rule) - also true for `High > 0 || Low > 0x7FFFFFFF` (0x1B4CF0) and `if (!head) x=0 else {link}` (0x1C9C80: single-condition, else-arm ordering decides which side is out of line).
4. A bool local that is live across several calls but only read by an early branch is stored to the (dead) stack parameter slot when no register is free: `mov byte [esp+14h],al` after dec/neg/sbb/inc. To get it, USE the bool again after the calls (`error == 0 && blocked`); a plain `if (blocked)` makes the compiler branch on the flags and drop the store (0x0AC760).
5. A reversed polarity in one test (`state & 0x100` vs `!(state & 0x100)`) shows up as jne/je swaps all through the function: check jcc direction before blaming block layout (0x1C9C80).
6. Jump-threaded shared failure arm: if the failure block starts with the same instruction as the success block (mov ecx,imm) the game hoists it above the branch and gives the other predecessors a `mov ecx; jmp` stub (0xAC760, not reproduced).

Split corrections: none.

Merge items for header owners: none (no include/ file edited). Note: CONV_STACK(wait) added to CSaveDevice::WaitIO (0x1B4F00, src only; it was NONMATCHING before and is still).

Proposed config/symbols.csv rows: none.

Context pack issues:
- 0x1B4CF0: the pack's jump-table dump did not list the table targets; I read them with xbedata.py (case order 0->1b4e83, 1->1b4dc8, 4->1b4d3e, 5->1b4d99, 7/8->1b4d8c, 11->1b4e40). A "jump table targets" line would have shown the case layout immediately.
- variants.py replaces everything up to the next `// FUNCTION:`, so a static helper defined after the target (ReleaseStream in audio_015) must be copied into each variant block; the pack/hints could mention it.
- 0xAC760: the pack's "alignment: push ecx pad" hint is misleading here; [esp+14h] is the dead parameter slot being used as a spill.

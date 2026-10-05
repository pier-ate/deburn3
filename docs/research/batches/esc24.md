esc24 - callee-saved register homes (ESI/EDI swapped) in src/ai/ai_016.cpp
=========================================================================
Result: 6/7 assigned targets MATCH (+1 extra: FollowLink 0x1750C0, StepLink 0x175020 were not
assigned but blocked AdvanceNode/RoadAdvanceNode). ai/ai_016: 25/47 -> 32/47, no regression (before/after
MATCH sets compared per function: build/agent_esc24/before.txt, after.txt).

va        | size | status      | attempts | note
0x1727C0  | ~0xB0| MATCH       | 3  | dropped `int n = g_raceState.numRacers`; re-read the global (CSE temp -> EDI)
0x174FE0  | 0x38 | MATCH       | 4+6 perms | param order (node, seg, link) + re-read seg->m_track->m_nodes[*node] at both uses (no nodes/n locals)
0x174EE0  | 0x8E | MATCH       | 12 | n declared after early returns, wrap re-reads m_track->m_count, link-0 step expanded as null-result var, nested `if (!r) {..; if (!r) return 0;}`
0x174F70  | 0x68 | MATCH       | 14 | same shape as 0x174EE0 calling StepLink twice
0x175020  | ~0xA0| MATCH (extra)| 9 | direct m_track chain (this=ECX, link=EAX), null-result var + ok flag (entry pushes, one return 0), ClearAhead count declared before cursor
0x1750C0  | ~0xD0| MATCH       | 1  | same building blocks as 0x175020 in a while(seg) loop
0x178D20  | 0xE3 | MATCH       | 6  | looped arm uses `node` directly (no `int p = node` copy)
0x178520  | 0x9A | NONMATCHING | 14 | CRoadNode *nd form: 56 -> 21 lines; orig pushes ESI at entry for the node array; `r = 0` first moves this to the stack. Note updated.
0x175190  | -    | not assigned, tried 3 | -  | RoadStepFind: same blocks did not converge (58+ lines); left as is

New rules (written to docs/research/ltcg-matching.md "Copy locals move register homes (esc24)", RULES.md R3b + one line):
1. R3b: identical ops with ESI/EDI swapped, or scratch params arriving in the wrong EAX/ECX/EDX = a named
   copy local the original did not have (copy of a global, member chain, parameter or *param). Remove it
   (re-read the expression / use the param), declare remaining locals after the early returns, THEN fix
   callee-saved homes by parameter order. Scratch arrival order (EAX/ECX) follows the body, not only the
   declaration: 0x174FE0 matches with (node,seg,link) and (node,link,seg).
2. R3 confirmed by a 6-permutation experiment (research/esc24/perm4fe0.py): with the fixed body, the
   function matches iff `link` is declared after `node` (last-declared callee-saved param gets ESI).
   The earlier worker tried every order but with the copy local; both changes are needed.
3. Lazy saves (partial answer to esc23's open question): game pushes at entry + one shared `return 0`
   while ours shrink-wraps = early `return 0`s in our source; write the lookup as a null-result variable
   (`s = 0; if (id != 0xFF) {..; s = &..;} if (s) { ..bool ok.. if (ok) {..return s;} } return 0;`)
   (0x175020 55 -> 2 -> 0 lines, 0x1750C0).
4. Dead `test eax,eax; jne <next>` after the last call = `if (!r) { r = f(1); if (!r) return 0; } return r;`
   (0x174F70, 0x174EE0).
5. A reg-reg `mov ecx,edx` copy of a pointer just loaded = the source re-reads the member chain instead of an
   `int c` local (0x174F70: `(v + seg->m_track->m_count) % seg->m_track->m_count`).
6. Expanded ClearAhead(next,1): `unsigned short left = 1; unsigned short k = next;` (count first) gives
   ESI=count, EDX=cursor; the reverse swaps them.

Experiments: research/esc24/ (variant files v1727, v4fe0, perm4fe0.py, v5020c/d, v4f70d, v8d20b, v8520c;
run with python tools/variants.py ai/ai_016 0x<va> research/esc24/<file>).

Files touched:
- src/ai/ai_016.cpp: 0x1727C0, 0x174FE0, 0x174EE0, 0x174F70, 0x175020, 0x1750C0, 0x178D20 rewritten and
  marked MATCH; 0x178520 improved body + note.
- include/ai/airoad.h: RoadNextOnLink signature now (unsigned short *node, CRoadSeg *seg, int link).
  Only users: src/ai/ai_016.cpp (AdvanceNode), harness/ai/ai_016.drv.cpp HarnessEntry3 (updated).
- harness/ai/ai_016.drv.cpp: HarnessEntry3 call order.
- docs/research/ltcg-matching.md (new section), docs/RULES.md (2 lines).

Other notes the rule may fix (from nmclusters convention; not edited, try "remove copy locals" first):
- 0x001B3CD0 src/cg1/fs/filedevice.cpp (this ESI vs ECX; game re-reads m_numFiles: re-read m_next/m_files too)
- 0x000A3420 src/frontend/online/C_vt_003ABF34.cpp (this=ECX/difference=EAX vs ours this=EDX)
- 0x00097E30 src/frontend/online/C_vt_003ABE04.cpp (this ECX, m_mode EDX, constant 1 EAX)
- 0x001357E0 src/audio/vehicleaudioai.cpp (this/bank ESI/EDI swapped)
- 0x00158080 src/assets/assets_011.cpp (EAX/ECX swapped)
- 0x00153230 src/audio/audio_020.cpp (this ECX not EAX)
- 0x00011030 src/core/loadqueue.cpp (this EAX not EDX)
- 0x00175190 src/ai/ai_016.cpp RoadStepFind (re-read g_roadSegs[id].m_track; partial attempt, 58 lines)
Checked and NOT this rule: 0x00084DD0 (the CMusicPreset copy is real: the game does rep movsd).

Split corrections: none.
Merge items for header owners: include/ai/airoad.h RoadNextOnLink parameter order changed (above).
symbols.csv rows: none new (all touched addresses already present).

i3s: offline menu screens and game flow (Opus)

Result: 2 new harness MATCHes (0x7F1E0, 0x6C410), 3 improved (0x73CE0, 0x73490, 0x8C920), 1 link-only repair (0x66C40),
no harness match lost. The changes also swap two loads in two functions of other TUs in the whole-program link
(0x186030, 0x1B64E0: see "Relinks", coordinator's decision).

va       | status      | before -> now | note
0x7F1E0  | MATCH       | 87 -> 0   | screens_019.cpp: keyboard block whole at its first arm (result 0 case 12) and again in result 11; result 10 `goto have`;
         |             |           | result 9 stores s->slot in both arms after the compare
0x6C410  | MATCH       | 17 -> 0   | flow_018.cpp: f38l's / f42l's twin applied (FlowStepDEnter = FlowStepD 0x6C720's body, called from ENTER; `return` after
         |             |           | result 0's call). Link 17 -> 2: two addresses for one, no /OPT:ICF
0x73CE0  | NONMATCHING | 127 -> 60 | C_vt_003ABEBC.cpp + driver ALIGN_NEED (rule 1). Left: [edx+eax+4] index order in the 4 block takes (9 address forms no
         |             |           | change), the bar tail's gain register (21 forms no change). Link 116 -> 60
0x8C920  | NONMATCHING | 77 -> 68  | C_vt_003ABF1C.cpp: twin ShowMenuMode2 of ShowMenuTwo (the game's two state tables are equal). 380 climbed. Link 81 -> 74
0x73490  | NONMATCHING | 142 -> 106| C_vt_003AC0A4.cpp: row entry a byte through inlined setters with an `unsigned char` parameter; mode read before the
         |             |           | split-screen test. ~3,000 climbed. Link 142 -> 106. With `a` itself unsigned the movzx rows are right, all homes turn (239)
0x759F0  | NONMATCHING | 43 = 43   | 36 found in the harness (no CONV_EXPOSE, g_session read in the compare), NOT kept: 50 in the link against 41 for the old form
0x837F0  | NONMATCHING | 389 = 389 | `CVec2 q[7]` 372, with ~590 climbed store orders 370; ~35 forms of the seven vectors no change; not kept
0x82FC0  | NONMATCHING | 6         | 90 more forms (setters, AssignRef, pointers, ints): 6 at best; items before style always moves the loop pointer (12)
0x1B2F90 | NONMATCHING | 36        | 358 climbed: 28 with the END stores swapped against the game (*fmt before *dst), not kept
0x1B33A0 | NONMATCHING | 10        | 159 climbed, 10 at best
0x66C40  | MATCH (harness) | link 2 -> 0 | flow_004.cpp: the group count read in the loop condition instead of a local `ngroups`; same behaviour. 15 other
         |             |           | forms also match in the harness; 5 of them relinked, all still 2
Read only, no new idea tried: 0x6D4C0 79 (about 1,000 forms by h15c; online), 0x8BFF0 33, 0x82010, 0x828F0, 0x85F70 17, 0x7C060 15, 0x6A130 8,
0x84CF0 8, 0x84570 4.

== Rules
1. Early `add esp` right after a cdecl call: the NEXT callee has an aligned entry (it holds an 8-aligned object), so stale arguments
   may not stay on the stack. Harness fix = ALIGN_NEED in that callee's stand-in. 0x73CE0: sprintf then Utf8ToUnicode, 127 -> 116; the
   snapshot's link already scored 116. Leads, not tested: 0x57040; 0x4E450 (callee 0x1C0FE0 after 0x4ED40's `add esp,8`).
2. A block reached from several switch arms: whole at the first arm and again in the last one, the middle arm `if (!c) {..; break;} goto
   have;`. A store the game places after a compare = the store written in both arms (0x7F1E0 87 -> 0).
3. Twin functions for two arms that call one address: 0x6C410, 0x8C920 (there two equal data tables support it). Inference, not proof.
4. `movzx r,al` at every use of a small counter: pass it to an inlined helper with an `unsigned char` parameter. The local's own type
   decides the register homes separately (0x73490: signed char 106, unsigned char 252).
5. Two reloads swapped only in the whole-program link: try the loop bound in the condition instead of a local (0x66C40).

== Relinks (snapshot build/ltcgfull_i1, 3,814; a NULL relink with today's tools already loses 0xFF650)
all changed TUs        gained 0x66C40; lost 0x186030, 0x1B64E0 (+ 0xFF650 as the null relink): 3,812
Both losses are link-only (both still match in their harness). 0x186030 is two independent instructions swapped (score 6, diff read);
0x1B64E0's diff I did not read (f42l describes it as two independent loads swapped).
0x186030 (physics/corona): caused by C_vt_003AC0A4.cpp (0x73490) alone; not by ABEBC or screens_019 alone.
0x1B64E0 (cg1/online, lowprio): not lost with ABF1C without flow_018, nor with flow_018 without ABF1C; lost when both twins are in.
Without C_vt_003AC0A4.cpp and C_vt_003ABF1C.cpp the link should lose neither (inference: that combination was not linked). Those two give
improvements only (36 and 9 points), so leave them out if the link count matters more than the scores.
0x7F1E0 matches in the harness but NOT in the link (one site): CB3MessageBoxComponent::Func_D0860 0xD0860 (NONMATCHING 27) takes textId on the
stack and `a` in ECX there, the game textId in EDX.

== Merge items
include/frontend/screenmgr.h: one declaration added (C_vt_003ABF1C::ShowMenuMode2), no size change.
Owner of C_vt_003AB538.cpp: 0xD0860's convention (textId alone in EDX, four stack arguments); fixing it should give 0x7F1E0 in the link.
Split corrections: none. Symbols rows: none. Behaviour bugs: none found.

== Files changed
src/frontend/screens/screens_019.cpp, C_vt_003ABF1C.cpp, C_vt_003ABEBC.cpp, C_vt_003AC0A4.cpp; screens_008.cpp (note only)
src/frontend/flow/flow_018.cpp, flow_004.cpp
include/frontend/screenmgr.h
harness/frontend/screens/C_vt_003ABEBC.drv.cpp

== Checks
progress.py --force --no-map on the 7 TUs: flow_018 11/11, flow_004 2/2, screens_019 19/19, ABEBC 3/4, AC0A4 7/8, ABF1C 6/7, screens_008 4/5.
tuscore --cmp against build/coord/base_i on six of them: 0 lost. flow_004 has no baseline file; 2/2 matched.
switchcheck: SAME 23 + 1. constset: 0 rows on the four NONMATCHING ones. argroles: ran, but it covered 1 function only (15 sites, no crossed
argument), so it does not clear the others. annbind: no hit. websubst_check: not run (no such file in tools/).
Only the TUs above were rebuilt; other TUs that include screenmgr.h were not re-run.
Scratch: build/agent_i3s/, build/relink/i3s_* (can be deleted).

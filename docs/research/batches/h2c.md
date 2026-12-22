h2c: vehicle/playercarrumble, vehicle/surfaces, vehicle/vehiclemodel (continuation of h1c)
Baselines: build/agent_h2c/{playercarrumble,surfaces,vehiclemodel}.base.json (43/56, 24/37, 29/34 at score 0)
After (tuscore --cmp on each TU's own harness build): 44/56, 24/37, 30/34; 0 lost, no function worse.

va | size | status (old -> new score) | attempts | note
0x109EA0 | 1435 | MATCH (139 -> 0) | ~75 scripted variants | one work vector v, driven as one bool expression, push + pair buffer one record
0x18E3E0 | 655 | MATCH (153 -> 0) | ~190 scripted variants | no pointer locals for the tables; dead CMatrix; names; real LookBasis stand-in
0x18CBC0 | - | NONMATCHING (181 -> 2) | ~50 forms at the end | left: SIB base/index of two leas ([p + nbytes] vs [nbytes + p])
0x110AF0 | 1585 | NONMATCHING (182 -> 68) | ~75 | left: one dead dword at the bottom of the frame (54 rows) and the last loop's set-up
0x114910 | - | NONMATCHING (97, source unchanged) | 9 | 0 in a scratch build with Func_10E580's real parameter order: merge item 1
0x111750 | 256 | NONMATCHING (37, unchanged) | 8 | nothing kept
0x110420 | - | not-attempted (73) | 0 | budget
0x11F890 | - | not-attempted (28) | 0 | budget
0x18D790 | - | not-attempted (27) | 0 | budget

New rules
1. The game reloads p->a->b after a switch / if join with no store between: our draft has a named pointer for the
   LAST link (`pts = seg->m_track->m_points; q = &pts[n]`). Written out per use, the CSE'd base no longer gets a
   register across the join and VC re-reads it (0x18E3E0 146 -> 107; the point table global per use 107 -> 38).
2. Dead 16-byte slots around one vector local (two below, one above) = the vector is row 2 of a whole CMatrix (38 -> 26).
3. A local whose slot is an inlined operator's temporary slot belongs to another inlined helper (`up` in UprightBasis).
4. An inlined arena Alloc that reads the member it just stored (`align`) and not its parameter changes the whole
   register assignment (0x18CBC0 160 -> 35).
5. A call result kept in one local shared by both arms and then stored makes the member be re-read after the join
   (0x18CBC0 181 -> 160). Independent locals after an inlined Init: sweep every permutation (35 -> 2).
6. Matrix copied row by row through a pointer puts the following call's push after the third store (0x18E3E0, as
   InitRacerSlot 0x111230). Stack order of asm-exposed CVec4 locals follows their names.
7. The game parks one arm of `if (a || b || c) flag = true; else { work; flag = false; }` after later code: the source is
   `bool flag = a || b || c; if (!flag) work;` (0x109EA0 139 -> 86).
8. A vector slot reused for later results = one local assigned again, not a local per result (0x109EA0).
9. `float & / CVec4 &` locals for a member hold the pointer: where the game shares the tail of two arms or reloads the
   member, access that one use through the object (0x109EA0: spin 86 -> 59, speed +0xBC 59 -> 16). Same for a reference
   to a member of a local struct: contact.push direct 8, through `CVec4 &push` 46.
10. Two CVec4 slots swapped although no declaration order or name moves them: one of them can be a member of the
   neighbouring buffer's struct (0x109EA0 16 -> 8).
11. A counter that always equals n - 1, initialised between the loop test and the loop head: VC's strength reduction of
   the expression `n - 1`, not a variable (0x110AF0).
12. `mov ax,[p]; mov cx,[q]; movsx; movsx` with the pointers copied per call argument = `short` index locals and
   slots[ia] / slots[ib] at each use; int locals or element pointers cost 80-130 (0x110AF0 175 -> 157).
13. Two loops that each run a 64-bit bit need their own variable, shifted at the end of the body (157 -> 99).
14. Induction pointer on the element base: bind `T *w = &arr[i]` and store in each arm of an if (0x110AF0 78 -> 68; the
   ternary keeps the base on the flag field).
15. Rotation that starts at one call, with a load between two halves of another argument, = the callee's parameter order,
   also for register parameters the conv line calls SAME (0x114910 97 -> 0). A forwarding inline does not imitate it.

Behaviour bugs
none found

Merge items
1. vehicle/crashprops.h, src/vehicle/crashprops.cpp, harness/vehicle/crashprops.drv.cpp (not mine): change Func_10E580 to
   `void Func_10E580(CRecordTable *table, ICrashSlotOwner *owner, int index)`, reorder its two calls in
   src/vehicle/surfaces.cpp (0x112E70 and 0x114910), its stand-in in harness/vehicle/surfaces.drv.cpp and the call in
   crashprops.drv.cpp. Scratch results: 0x114910 97 -> 0, 0x112E70 381 -> 375, 0x10E580 stays MATCH, no other change in
   either TU. (owner, index, table) and (owner, table, index) also give 0 for 0x114910 but leave 0x112E70 at 381.
2. Check 0x109EA0, 0x18E3E0 and 0x18CBC0 in the next ltcgfull run; no whole-program link was run here.
3. The LookBasis copy in harness/vehicle/vehiclemodel.p217.cpp must stay in step with src/frontend/widgets/carstats.cpp.
   The old stand-in had crossed registers while conv said SAME; LookBasis stand-ins of other TUs may have the same fault.

Split corrections
none

symbols.csv rows
none

Files changed
src/vehicle/playercarrumble.cpp (0x109EA0; unused forwarder Mvp_CrashParts_123000 deleted as asked)
src/vehicle/surfaces.cpp (0x110AF0; annotations of 0x111750 and 0x114910)
src/vehicle/vehiclemodel.cpp (0x18E3E0, 0x18CBC0)
harness/vehicle/vehiclemodel.p217.cpp (real LookBasis 0xBFB50 and NormaliseLook 0x40AE0 bodies)

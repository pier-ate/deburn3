m5b (Opus): what decides the register of a value (scratch functions), then used on real functions
Worktree D:/Projects/b3-alloc. NOTHING in src/, harness/ or include/ was changed. Everything is a merge item.
3 new MATCHes, in scratch builds AND in one relink of the i15 snapshot: 0x828F0 (2), 0xC24E0 (2), 0x23DE0 (42).
0x12AD60 (the callee of 0x23DE0) stays a MATCH with the changed signature. No other function of the four files moved.

== TABLE ==   (builds = hand-chosen variants of the real function; "over" = past the limit of 60)
va | before -> best | status | builds | note
0x828F0  | 2 -> 0   | MATCH (merge item 1) | 18 | equal-arm ternary on the title load (commented form)
0xC24E0  | 2 -> 0   | MATCH (merge item 2) | 37 | plain C++: pointer indexed from the counter
0x23DE0  | 42 -> 0  | MATCH (merge item 3) | 50 | plain C++: PlayEffect takes a CgsID; the detach is one || test
0x175190 | 17 -> 11 | note only | 20 | `if (!R2(next, c0[id].m_track->m_loops))`; left: loop-head nop, [esi+edx], CL/AL
0x365D0  | 68 (67)  | NONMATCHING | 15 | 67 = `CTrail *b = this; if (big) b = (CTrail *)((char *)b + 0x54); pool = b->pools;` (not kept: a hack for 1)
0xBBB90  | 9 (2)    | NONMATCHING | 45 | 2 = m4x's form; m_scroll stays in ESI, 20 forms no effect
0x56DB0  | 3        | NONMATCHING | ~75 over | the game's zero is rotation class: memset(&m_138,0,6) gives the class but a lea (13)
0x103150 | 2        | NONMATCHING | ~99 over | tag load written in each arm gives the right AL/CL, plus an extra mov ecx,esi (17)
0xDDCF0 2 (24) | 0xA76D0 3 (~42) | 0xC8F10 2 (20) | 0xA3460 2 (28) | 0x4E960 8 (18; its loop equals 0xC9B00's and 0x1C1CB0's)
0x1EFE0 10 (21; 33-492) | 0x1B2F90 16 (21) | 0x1CC130 22 (15) | 0x169E80 29 (15) | 0xA9D10 19 (36) | 0x178E10 44 (13): all unchanged
own folders, unchanged: 0xF59B0 31 (18) | 0x2EF90 22 (49) | 0x33130 19 (55) | 0x4D310 16 (18)
looked at, not tried: 0xF2010 6, 0x194A80 8, 0x198E60 9, 0x1935F0 3, 0x461C0 59, 0x2F650 74, 0x488A0 62, 0x32020 95,
  0x34130 42, 0x2C640 4, 0x9BF20 2, 0x12C860 4, 0x9C360, 0x1B58E0, 0x1B6E10, 0x4FCA0, 0x1C1060, 0x11ECF0, 0xC9B00, 0x1C1CB0
NOT attempted, although the task named them: 0x48C00 326, 0xF9CE0 198, 0x195DD0 306. No turns left.
23 functions worked with the rules (15 asked).

== RULES (scratch cases build/agent_m5b/t1.py .. t11.py; names in quotes are variants there) ==
A. EAX / ECX / EDX: two classes of value.
 A1 Single-use values take the next register in the rotation EAX -> ECX -> EDX, skipping a busy one, and advance it: loads,
    computed values, address leas, widened bytes, each link of a load chain, each word of a two-word struct copy, call
    arguments loaded from memory, reloads and first stores of spilled values (t1, t8, t10).
 A2 Values with two or more uses (also a pointer read twice, a constant zero stored twice, a value living across blocks) take
    the FIRST FREE register in the fixed order EAX, ECX, EDX, are placed before the single ones and do not advance the
    rotation. Of overlapping ones: more uses first, then the earlier definition (t8 'two', 'overlap', 'zero2').
    This corrects esc642 ("they take the current rotation register").
 A3 No advance: memory inc, float work, cvt from memory, cmp mem,imm, a load only tested, a 16-byte copy, calls and their
    results, constants, loops, float words copied one by one (the same two as a struct copy advance by 2) (t1).
 A4 LEVER: a single-use value put in a local z and used as `z ? z : z` (any condition; also `if (c) D = z; else D = z;`) emits
    nothing and leaves the rotation; everything behind it turns back by one (t2, t3, t4). Works for pointers, arguments,
    widened values, bytes, loads, leas, sums, shifts. For a short use another condition (z ? z : z gives neg/sbb).
    None at a two-use value, or on the last temp in front of the rows.
    Real case 0x828F0; 0xA3460 (one turn FORWARD needed) shows what it cannot do.
 A5 No effect on the rotation: a named local, const reference or copy, by-value / by-reference helper, volatile read or store,
    pun, union, do-while(0), for/break, dead read, chained assignment, + 0, ~~.
 A6 A 64-bit value (CgsID) or struct copy passed in two words is expanded late: its pointer and both words sit in the rotation.
    The same words passed as two ints give other registers. So a two-int argument pair with turned registers can mean a CgsID
    parameter (0x23DE0).
 A7 memset(&x, 0, 6) on the destination gives a zero that IS in the rotation; every other spelling of a zero stored twice is A2.
B. ESI / EDI / EBX / EBP
 B1 Between equals the order of definition decides (t4). A statement written in both arms at the end counts its values double.
 B2 Raising lever: `T t = v ? E : E; use(v ? t : t);`, E a load through a pointer already dereferenced or tested just before:
    no instruction, v gets one more use and rises (t6 'twice', t7). One ternary alone leaves +9 instructions; E behind a call
    leaves +3 / +4. Real case: only 0x175190 17 -> 11.
 B3 No effect: ternaries that fold early, x - x, copies, const refs, a condition around registers, constants or globals.
 B4 `if (n > 0) { do { } while }` against `for` changes the homes with the same instructions.
 B5 A pointer indexed from the counter in the loop body (`T *p = base + i * 2;`) is initialised BEHIND the addresses the loop
    hoists, a walked pointer before them; the hoisted address then gets EAX (0xC24E0, 2 -> 0).
C. XMM homes: equal-arm ternaries on floats and operand swaps in products do nothing; only the order in which the values are
   defined moves them (t11). In a real function: 0x4D310, 7 single-line ternary forms all 16.
D. 0x33130 (evidence, not solved): with the second bind before the colour, volatile blue and red give the game's load / store
   order (blue EDX, bind stored before the last conversion) but red and green exchanged and the two binds loaded in the other
   order: 25. Volatile blue and green: 30.

== MERGE ITEMS ==
Patched copies of the real files are in D:/Projects/b3-alloc/build/agent_m5b/rl/ (written by build/agent_m5b/mkrl.py, which
asserts that each old text occurs exactly as often as expected). gamemodes_003.cpp and physics_002.cpp have changed in wave-i
since: apply the edits, do not copy these two files.

1. src/frontend/screens/C_vt_003ABFD4.cpp, 0x828F0 (2 -> MATCH):
   `body->title = g_textBank->strings[0x187];`  becomes
       {
           // matching: the equal arms emit no instruction, but take this load out of the EAX / ECX / EDX rotation (m5b)
           const unsigned short *t = g_textBank->strings[0x187];
           body->title = t ? t : t;
       }

2. src/frontend/widgets/C_vt_003AB5B8.cpp, 0xC24E0 (2 -> MATCH), the last loop (`FE_B8_STATE[0] == 6`):
   delete `pp = (CFeSpriteDef **)((char *)this + 0x34);` in front of the loop; the loop head becomes
       for (int i = 0; i < 4; i++) {
           CFeSpriteDef **pp = (CFeSpriteDef **)((char *)this + 0x34) + i * 2;

3. CPartEffects::PlayEffect takes one CgsID, not two ints; 0x23DE0 (42 -> MATCH), 0x12AD60 stays MATCH. All parts together:
   include/gamemodes/carparts.h   void PlayEffect(CCarEntity *car, CgsID id, float intensity, float duration);
   src/gamemodes/gamemodes_003.cpp
      the call in the function before UpdateCarParts: `racer->progress.snapA, racer->progress.snapB` ->
          `*(const CgsID *)&racer->progress.snapA`
      both calls in UpdateCarParts: `car->m_racer->progress.snapA, car->m_racer->progress.snapB` ->
          `*(const CgsID *)&car->m_racer->progress.snapA`
      phase 1's detach (if / else if with two equal stores) ->
          if (CarDamage(car)->m_partState[part] == PART_ATTACHED || CarDamage(car)->m_partState[part] == PART_LOOSE) {
              CarDamage(car)->m_partState[part] = PART_DETACHED;
          }
   src/physics/physics_002.cpp, 0x12AD60: annotation ?PlayEffect@CPartEffects@@QAEXPAUCCarEntity@@_KMM@Z; parameter
      `CgsID id`; CONV_STACK(a) and CONV_STACK(b) -> CONV_STACK(id); the two stores ((int *)&fx->m_owner)[0] = a / [1] = b ->
      `*(CgsID *)&fx->m_owner = id;`
   harness/gamemodes/gamemodes_003.drv.cpp, the PlayEffect stand-in: `CgsID id`, `CONV_STACK(id);`
   harness/physics/physics_002.drv.cpp, CallPlay: `e->PlayEffect(car, *(CgsID *)&e->m_a, 1.0f, t);` (the form tested)
   Better, not tested: declare progress.snapA/snapB as one CgsID in the header instead of the casts.

== RELINK (one of two used) ==
build/relink/m5b1: i15 with the four patched files. Gained 0x23DE0, 0x828F0, 0xC24E0. The tool prints two as lost; neither is
a code difference: 0x458C0 is the known rename (other wave reports list it too); 0x12F9B0 AddHit is "ambiguous" (its annotation
has no mangled name and two map symbols contain it), dllcmp.py scores it 0 against the game in i15 and in this link.
Do not use the tool's summary line "4031 -> 4092": it does not fit 3 gained / 2 lost and I did not look into why.

== CHECKS ==
Done: whole-TU scoring of every variant (v.py); the relink; dllcmp.py on 0x12F9B0.
NOT run: progress.py, branchmap.py, fieldcheck.py, annbind.py, gate.py. No file of the tree changed, so they have nothing to
read yet; run them after applying the merge items. The exact merge text was compiled in the relink; in the harness the same
forms were scored in separate specs (f_828w.py, f_c24.py, f_23f.py, f_12a.py).
Behaviour: none of the three edits changes any. The id is the same eight bytes in the same order.
Limits: 0x103150 (~99 builds) and 0x56DB0 (~75) went over 60. I noticed only afterwards.

== SPLIT CORRECTIONS / symbols.csv rows ==
none

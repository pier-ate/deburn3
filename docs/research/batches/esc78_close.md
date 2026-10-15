esc78_close report

Result: 5 MATCH of 13 functions attempted (19 assigned). No TU lost a match (per-function match sets compared before/after,
build/agent_esc78/before_counts.txt vs after_counts.txt).

va | size | status | score before -> after | attempts | cause / note
0x137D90 | 142 | MATCH | 1 -> 0 | 5 variants | exit-block layout: guard clauses (null return; not-playing: Stop + clear + return; id mismatch: clear + return; SetParams falls off the end). The nested if/else with `return` after SetParams sent the null exit to the clear's epilogue, not the last one.
0x310F0 | - | MATCH | 2 -> 0 | 13 variants | blob[0]/blob[1] fix-up through a pointer to the entry (forceinline RelocBlob(SData *b, void *f)). With `f->blob[k].field` the scheduler knew the fields were disjoint and hoisted blob[1].flags above blob[0].data's store. The esc46_sib list16c0 pair came right with the same edit (it flips with unrelated edits in this function).
0x61370 | - | MATCH | 2 -> 0 | 9 variants | `movsx ecx,[mode]; dec ecx; je` = a switch with `case 1:` + `default:` (switch temp in ECX). Every `if` form gave EDX or cmp.
0x84E20 | - | MATCH | 2 -> 0 | 6 variants | `CFeListPos *l = &v->m_list; l->pos = 0; l->count = 2;` keeps the game's +4-then-+6 store order (same rule as 0x310F0).
0x1C9C80 | - | MATCH | 2 -> 0 | 1 | BankRead (0x1C9660, same TU) declared `(name, slot, owner, bank, size)` instead of `(slot, owner, name, ...)`: register args are set up right to left in declaration order (R9), and the game sets slot (ECX) before name (EDI). 0x1C9660 kept its MATCH; 3 call sites updated.
0x119C00 | 144 | NONMATCHING | 1 -> 1 | 0 (read only) | esc46_sib branch-context SIB; nothing new tried (already 13+10 forms in its note).
0x6AE80 | - | NONMATCHING | 2 -> 2 | 7 | vcall vtable temp EDX (game) vs EAX. Tried: separate for, mode load inside the case, mode copy, chained stores, while, unsigned i, Slot54 returning int (header change, reverted).
0x8B180 | - | NONMATCHING | 2 -> 2 | 6 | p8 lea temp EDX (game) vs ECX. Tried: c/d/b &RawAt order (as the matching sibling sites), int stores, early return, bool arg, ECB60 stand-in with `void *volatile` c/d instead of CONV_STACK (reverted).
0x13FA60 | - | NONMATCHING | 2 -> 2 | 7 | replay-arm listener temp EDX (game) vs ECX. Tried: level local, bool local, SetLevel per arm, listener local per arm, `== false`, swapped arms.
0x168D60 | - | NONMATCHING | 2 -> 2 | 5 | m_racer reload EAX (game) vs EDX before Func_167CE0. Tried: store swap, inline racer, ternary, direct member stores, int local. Callee stand-in convention is SAME (standinaudit); the real 0x167CE0 (race_003.cpp, MATCH) wasn't tried as the stand-in.
0x17DBE0 | - | NONMATCHING | 2 -> 2 | 8 | the layout is already right; left: XMM1/XMM3 swap of the 5000/20000 constants. All 6 case orders, an if-chain, const locals: no change. Note updated.
0x1C4750 / 0x1C4850 | - | NONMATCHING | 2 -> 2 | 0 (analysed) | case 3: pivot lea goes into ECX where the game uses EAX for every arg temp; same in both. Not tried beyond reading.
0x1B6D40 | - | NONMATCHING | 3 -> 3 | 5 | `sub ax,cx` (ours) vs `sub eax,ecx` in the second path. Tried: return-expression forms, int casts, one ushort d, diff before the branch, two ushort locals.
0x12D310 | - | NONMATCHING | 3 -> 3 | 0 (analysed) | b/out ESI/EBX swap; nothing new tried.
not attempted: 0x1C4950 (XMM6 vs XMM5), 0x1C67D0, 0x1C6850, 0x135DC0.

New rules (docs/RULES.md esc78 lines, docs/research/ltcg-matching.md "esc78: closest near-misses"):
- A load of field B scheduled above the store to sibling field A of the same struct (game: store first) = the game writes through a pointer to the sub-object (0x84E20, 0x310F0).
- `movsx ecx,[w]; dec ecx; je` = one-case switch (0x61370).
- Swapped register-arg setup order with equal constants = reorder the callee's declaration (R9) (0x1C9C80).
- Null exit sharing the last epilogue = guard clauses with the main path falling off the end (0x137D90).

TU counts (before -> after):
audio/vehicleaudio.cpp 15/25 -> 16/25
render/radialblur.cpp 16/28 -> 17/28
frontend/loadscreen.cpp 36/44 -> 37/44
frontend/screens/C_vt_003AC04C.cpp 0/2 -> 1/2
cg1/audio/audioengine.cpp 56/80 -> 57/80
unchanged: playercarrumble 25/58, C_vt_003AC150 8/16, C_vt_003ABF04 14/21, C_vt_003AD188 42/50, C_vt_003A964C 1/2, C_vt_003B122C 13/21, render2d_005 22/51, render2d_006 15/35, physics_002 16/58, vehicleaudioai 6/9, online_001 32/44

Split corrections: none.
Merge items: none (the header edit to include/frontend/C_vt_003AC150.h was reverted).
Proposed symbols.csv rows: none.

Files changed:
src/audio/vehicleaudio.cpp
src/render/radialblur.cpp
src/frontend/loadscreen.cpp
src/frontend/screens/C_vt_003AC04C.cpp
src/cg1/audio/audioengine.cpp
src/fx/C_vt_003B122C.cpp (annotation only)
docs/RULES.md
docs/research/ltcg-matching.md
(include/frontend/C_vt_003AC150.h and harness/frontend/screens/C_vt_003ABF04.drv.cpp were edited and restored byte for byte)

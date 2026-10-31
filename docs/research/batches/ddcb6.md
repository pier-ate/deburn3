ddcb6 report

va | size | status | attempts | note
0x4E1B0 | 0x136 | skipped | 0 | ddc's copy is itself NONMATCHING
0x4DA90 | 0x270 | skipped | 0 | ddc's copy is itself NONMATCHING
0x4DD00 | 0x3FD | MATCH | 2 | ddc FindInline2 (entry-pointer form) for the boostfireover loop + char name[16] + harness_escape_hudTextures in the driver (g_hudTextures is written elsewhere)
0x12E3A0 | 0xA8 | NONMATCHING (score 4 kept) | 0 | ddc's body identical; it matched only because its Func_1293D0 is an external stand-in (no in-TU definition). Needs harness that leaves our 0x1293D0 out
0x129640 | 0x124 | MATCH | 1 | ddc: `CVec4 back = r.row[2]; back *= k;` and r.row[3] = sub(add(pos, off), back) in one statement
0x129770 | 0x13C | MATCH | 2 | ddc PartBox6/WheelPartPos helpers (added above the function, CVec4 box[2]); needed g_k3925A4 defined in physics_002.drv.cpp
0x129FF0 | 0x212 | NONMATCHING (231 kept) | 3 | ddc body worse here: its 3-arg FindPartId is not inlined under our inline_depth(0) (297), hand-expanded 275; reverted to prior best
0x1314D0 | 0x2AD | NONMATCHING | 3 | ddc triangle loop: 130 -> 21; left only the call-tail store order (probe+0x28 computed before the g_partVerts stores)
0x127340 | 0x97F | skipped | 0 | ddc's copy is itself NONMATCHING
0x219C0 | 0x90 | skipped | 0 | ddc's copy is itself NONMATCHING

hud\hudsigns.cpp: HEAD 4 -> now 5 (of 7)
physics\physics_002.cpp: HEAD 25 -> now 27 (of 58)
profile\profile_003.cpp: HEAD 1 -> 1 (untouched; no edit)

Rules learnt:
- A ddc "matched" function can depend on a callee being an external stand-in where we define the callee in the same TU (0x12E3A0 / 0x1293D0): LTCG then sees the real callee body and changes the call shape.
- Under inline_depth(0) a new __forceinline helper is NOT inlined; loops must be hand-expanded (0x129FF0).
- hudsigns: the entries-index vs index-entries address operands of an inline dictionary scan depend on writing it as `CTexDict::Entry *e = &dict->entries[i]` (FindInline2).

Merge items: none (no shared header edited).
Stray file: harness/physics/physics_002.consts.nogl.cpp (defines g_k3B1684[] = {0.5f}) is unused after the revert of 0x129FF0; safe to delete.

Proposed symbols.csv rows: none.
Pack gaps: none significant; the pack did not show that ddc's stand-in for a same-TU callee is the reason a function matches there.

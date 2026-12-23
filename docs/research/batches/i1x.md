i1x: front-end widgets, the pass after h18w

before = build/agent_i1x/base.json (tuscore of the 457 widget functions, 373 at 0)

== Results (harness scores)
va | size | status | builds | note
0xEC2E0 | 0x61C | MATCH (234 -> 0) | ~140 | each bar's three vectors as temporaries of its own block (194); the bar height in steps
0xD6320 | - | MATCH (107 -> 0) | ~260 | colour and the whole SetupIcon call once per arm (92); CONV_EXPOSE(index) (0)
0xBAB00 | 0x819 | MATCH (122 -> 0) | ~150 | full indexed paths instead of reference locals (rule 3), cell[j] in the arms of j, m_2C before the pivot
0xBA1C0 | 0x4D6 | NONMATCHING 147 -> 137 | ~305 | the quads' UV pairs as assigned CVec2 temporaries, the first before the alphas
0xE33B0 | - | NONMATCHING 53 | ~120 | FadeArrows arm/select/override/pointer/helper forms: none better
0xD19F0 | - | NONMATCHING 223 | ~150 | separate counters, goto-free first loop, `ok` scope, CONV_STACK/EXPOSE(sel) (loses 0xD0890)
0xE5B90 | 0x5A7 | NONMATCHING 113 | 64 | recB / id / result / tag declaration places neutral; the tag stored through w in case 0x40's second arm 205
0xB5D80 | 0xB6C | NONMATCHING 279 | 20 | case 6 loop forms neutral; writing `extra` in case 17 is 406 (f26a had both already)
0xBCBA0 | - | NONMATCHING 14 | ~160 | SetupIcon parameter orders, the two-call form
Read only, no builds: 0xCE140 0xCE080 0xCF820 0xE3980 0xCD7F0 0xCF2E0 0xE5570 0xEAC60 0xEBE20 0xEB5E0 0xF1DB0 0xED6C0
0xCC080 0xBBB90 0xE9C50 0xE99A0 0xEDDC0 0xE8BC0. Assigned and not reached: 0xB53F0 0xBDD90 0xC07E0 0xED140 0xBF860.

== Matching rules
1. Vectors of a repeated set-up call: temporaries in the call's own block, not named locals shared by the block
   (0xEC2E0 234 -> 194). A sum the game computes twice where ours reuses it: add one of the two up in steps
   (`e = s.size.y; e += s.pos.y;`), VC then does not see the common expression (194 -> 0).
2. Argument pushes standing in front of a test whose arms only choose one argument: the whole call is written once per
   arm; VC hoists the common set-up and merges the tail (0xD6320 107 -> 92). An int parameter reloaded from its stack
   slot at every use: CONV_EXPOSE(param) (92 -> 0).
3. A loop that fills several arrays of records: `T &r = m_rows[i];` changes the strength-reduction bases, the constant
   offsets and which register holds zero. Write every member by its full path, m_rows[i].x (0xBAB00 122 -> 67, all
   four arrays; one array left as a reference costs 17). In an inner loop that tests j == k, index with j, not with k
   (8 -> 0 for the order of the base leas). Opposite of the usual advice to name the row once.
4. Two white vectors in one loop body share a stack slot as block locals and get a slot each as results of an inlined
   helper returning CVec4 (0xBAB00 67 -> 61, on top of rule 3).
5. An inlined helper returning a reference to a member at a raw offset is not free: HeaderText as a helper 44, as a
   macro 32 (0xBAB00).

== Behaviour bugs
None found. switchcheck, argroles and constset are clean on the four changed functions.

== Merge items
None. No header, harness or config file changed.

== Files changed
src/frontend/widgets/widgets_007.cpp, C_vt_003AB570.cpp, C_vt_003AB560.cpp, C_vt_003AB4F0.cpp

== Checks
progress.py --force --no-map on the four TUs, tuscore --cmp against build/coord/base_i: 3 gained, 1 better, 0 lost.
Whole-program relink (i1x_a on ltcgfull_h20, the four files replaced): 3799 -> 3802, gained 0xBAB00 0xD6320 0xEC2E0,
lost 0. 0xBA6A0 still matches only in the harness: read, no form tried (its history has ~100; each needs a relink).

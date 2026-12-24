l1x (Opus): menu widgets. STATUS: done
Result: 0 new MATCH, 2 better in the harness (0xBA1C0 105 -> 16, 0xDB4E0 282 -> 237), 0 lost; 10 tried without a change kept.

va | size | status | before -> now | builds | note
0xBA1C0 | 282 insns | NONMATCHING | 105 -> 16 | 56 | the four sprites' vectors are temporaries in the helper calls' argument lists (rule 1). Left: one `xor edx,edx; mov [eax+0x34],edx` pair 14 rows late in the first image
0xDB4E0 | - | NONMATCHING | 282 -> 237 | ~65 | first box sum before the clock read; event first id as named ternaries at three places; the item list written through its full path. Left: 12 unaligned rows, then slots (game frame 0x74, ours 0x54: every by-value result has a slot of its own)
0xDAED0 | - | NONMATCHING | 1 | 17 | second GetLayoutBoxPosAt temporary at slot 0x50 (ours 0x48), the same fault as 0xDB4E0; 17 forms, none better
0xE5570 | - | NONMATCHING | 115 | 10 | zero variable for the 0.0f arguments 115; the row tail written in each arm (k4x's rule) 139-156
0xD8530 | - | NONMATCHING | 169 | 32 | see lead 1
0xC6720 | 1242 insns | NONMATCHING | 395 | 54 | see lead 2; position copy before the angles 466-738, angles in the other order 401 / 403, blend forms 395-445, text buffer 6-32 bytes 387-395 (6 is smaller than sprintf may need: not kept), Lerp result passed straight on 489-505
0xD2020 | 592 insns | NONMATCHING | 32 | 11 | the table header (+0xF8..+0x114) as a struct, or set by an inline helper: 84-163; the four stores in the game's order: 39
0xC4AC0 | 713 insns | NONMATCHING | 82 | 21 | accessors, reference helpers and casts for the three text[i] reads: 82-93; a volatile read 77-79 (not kept: no match); case 15 in the game's order 112
0xB6F90 | 593 insns | NONMATCHING | 217 | 17 | glyph character as UTF16 / read straight from the buffer: 263-269; glyph scale in one expression 252; font not kept in a local 217
Read only (diffs and source, nothing built): 0xCCC90 0xEB5E0 0xF1410 0xEDDC0 0xE33B0 0xE84E0 0xB8BC0 0xD4C80 0xB53F0 0xEBE20 0xE7A70
0xC9460 0xBEC10 0xC1BD0 0xCA8F0 0xBCBA0 0xC07E0.
Not attempted: 0xE5B90 0xB5D80 0xBDD90 0xEF600 0xE0250 0xE8BC0 and the rest of the tail list.

BUDGET: the limit of 40 builds was exceeded on 0xDB4E0 (~65), 0xBA1C0 (56) and 0xC6720 (54).

RULES
1. When an inlined sprite helper builds its CVec2 values inside its body from float parameters, try the matched out-of-line
   function's own signature instead (const CVec2 & for position, pivot, size and both uvs) and build every vector as a temporary in
   the caller's argument list. VC evaluates the arguments right to left before the first store, which gives the game's order of
   the uv, size and position work for all four calls at once. Evidence: 0xBA1C0 105 -> 16 in one build. The order of the
   helper's parameters matters: texture / alphas before the uvs or after them 16, size first 45, uvs first 127.
   One function so far: a lead until two more confirm it.
2. (weak) 0xDB4E0: a two-step lookup used three times (`id < n ? table[id][0] : id`) is a named local at each use, not a shared
   helper or one expression.

LEADS
1. 0xD8530: the game addresses the layer array as [layers + offset + 4]. Scaling the layer index in place
   (`l6 *= sizeof(CFeHeapLayer);` and then a byte offset from m_layers) gives those operands at every site and removes the
   unaligned rows there, but moves the frame slots: 207-262 in all, not kept. A separate offset variable is folded away (169).
   The same operand order is what 0x73CE0 (screens) and 0xDDCF0 have left.
2. 0xC6720: slots, game -> ours: uv1 / text scale 0x28 -> 0x20 / 0x30, first uv / text buffer 0x30 -> 0x30 / 0x40, state 1's white
   0x40 -> 0x30, the turn's white and operator='s result 0x50 -> 0x40. So the game has one more 16-byte slot, used only by state
   1's white. State 3's blend `b * yaw[from]` is done in place in the game; written in both arms VC merges the arms (421).
3. 0xD2020: the game loads -1.0 before the four pointer stores of the table header and spills the header's address
   right after taking it; the header is probably set up in one inline call that we do not have the shape of.
4. 0xC4AC0: the game reads text[i] three times with nothing between the first two reads, and keeps the new sprite in EDI, where
   ours keeps text[i].

BEHAVIOUR: no difference found. 0xBA1C0 and 0xDB4E0: branchmap --slack 0 no rows, constset no rows, argroles no rows,
fieldcheck no rows; switchcheck on both files: all the same.
UNSAFE FORMS: none added. MERGE ITEMS: none.
CHECKS: progress.py --force on both files; tuscore --cmp: 0 lost, 0 worse in both; annbind clean; websubst_check 16 replacements, 0 bad.

LINK: one relink (l1x_a on build/ltcgfull_i12, both files replaced): 3988 -> 3988, 0 gained, 0 lost.
In the link 0xBA1C0 105 -> 16, 0xDB4E0 335 -> 295 (58 worse than in its harness; it was 53 worse before). gate.py l1x: 0 errors.

FILES CHANGED
src/frontend/widgets/C_vt_003AB4D0.cpp (0xDB4E0)
src/frontend/widgets/C_vt_003AB4F0.cpp (0xBA1C0, LoaderImage, LoaderQuad)

m5v (Opus): exchanged XMM operands as a class, then vehicles, maths and audio
STATUS: finished. 1 MATCH in scratch (merge item, also in a relink), 1 function better in src, 0 lost.

va | size | status | before -> now | builds | note
0x1792F0 | 304 insns | MATCH in scratch and in the relink, NOT applied (ai/) | 2 -> 0 | ~58 | merge item 1
0x1AF280 | 428 insns | NONMATCHING, src changed | 8 -> 6 | 61 (+4 that did not compile) | side 2 through a named column pointer; one store one row off (6 in the link too)
0x1CC910 | 363 insns | NONMATCHING | 17 | 26 (+3 not compiled) | rule C; no form
0x10FCE0 | - | NONMATCHING | 89 | 33 | first dot is `w.x * d1.x + d1.y * w.y`: its copies are then right, but the whole is 115
0x183140 | 227 insns | NONMATCHING (scratch) | 6 | 31 | borders at the loop's top / end 6, inside 37-60; the reload pair at the back edge is no scheduling matter
0x1CBE00 | 94 insns | NONMATCHING | 6 | 21 | BLOCK_BORDER behind the store 21-36
0x1CC130 | 102 insns | NONMATCHING | 22 | 30 | the copy in both arms of an `if` gives the game's registers (45), not kept
0x1AF980 | 222 insns | NONMATCHING | 15 | 14 (+2 not compiled) | order of the argument copies in the first two ClipAxis
0x1AFC90 | 206 insns | NONMATCHING | 10 | 0 | same cause as 0x1AF980, diff read only
0x11ECF0 | 573 insns | NONMATCHING | 23 | 37 | -
0x18D790 | 169 insns | NONMATCHING | 27 | 17 | -
0x105BD0 | 249 insns | NONMATCHING | 51 | 14 | zero ECX / z BL exchanged
0x10AC20 | 426 insns | NONMATCHING | 36 | 24 | stack slots only; no declaration order moves them
0x11A810 | 53 insns | NONMATCHING | 18 | 0 | read only: 45+ forms in earlier notes cover it
0x1B24A0 | - | NONMATCHING | 46 | 0 | diff read only
not attempted (scores as before): 0x112E70 119, 0x18F060 373 (note says 389), 0x1084E0 56, 0x118410 116, 0x11AEF0 144, 0x123FD0 338,
  0x5AC20, 0x5B670, 0x194A80, 0x115130, 0x11C7C0, 0x11D460 (no turns left).
Build counts include forms of the first half counted from the spec files; "base" builds are left out.

MERGE ITEM 1 (owner of src/ai/), AISplineEval 0x1792F0, 2 -> 0 (full TU: no other function of ai_016 changed)
src/ai/ai_016.cpp, lines 3500-3502, replace
    powers.z = ClampF(s->m_racer->m_t, 0.0f, 1.0f);
    powers.y = powers.GetZ() * powers.GetZ();
    powers.x = powers.GetY() * powers.GetZ();
with
    // m5v: the late `* one` gives the clamped value a new number, the equal arms on the flag tested right behind raise its
    // register rank; both arms are the same product. Each part alone 8.
    float one = 1.0f;
    powers.z = ClampF(s->m_racer->m_t, 0.0f, 1.0f) * one;
    powers.y = (int)p8 > 0 ? powers.GetZ() * powers.GetZ() : powers.GetZ() * powers.GetZ();
    powers.x = (int)p8 > 0 ? powers.GetY() * powers.GetZ() : powers.GetY() * powers.GetZ();
Plain defined C++, no change of behaviour (the port gets the same values). The edited file is build/agent_m5v/s/ai_016.cpp
(before the comment). Other conditions (p8, !p8, p5-p7, seg, nodes) 8-82: they cost a test.

RULES (for ltcg-matching.md / RULES.md); labs in build/agent_m5v (mx.py builds hundreds of small functions in one link)
A. Commuted product `movaps x,a; mulss x,b` with both factors live afterwards: the copied factor is the one whose value was
   numbered LATER. For locals the later defined one, whatever the spelling (x8.py, ~35 forms). For factors read from memory the
   number is given at the first read, so the source order counts: the factor read second is copied, and in `P1 + P2` the second
   product is the add's destination (y1.py, ~280 forms).
B. A new number for a value: `v = expr * one` with `float one = 1.0f` (folds late). Needed when the value comes out of ClampF,
   i.e. has several definitions (x9.py / x10.py: 108 of 560 forms, all with `* one` or a plain if-clamp). 0x1792F0.
C. Which of two values gets the lower XMM register: references divided by the blocks that hold a reference (about 95% of 448
   pairs, fit.py on x5.json); empty blocks, distance and integer code do not count, ties go to the first use. To raise a value:
   put its COMPUTATION in equal arms, on a condition that costs no instruction (a flag tested right behind, spelled differently:
   `(int)p8 > 0` in front of `if (p8)`). Ternaries on locals already in registers fold and do nothing. 0x1792F0 is the one
   function where this reached 0; a fitted rule, not a proven model.
D. Two vectors reloaded at a loop's back edge (0x183140): a block edge between the computation of a vector and its use turns the
   order in the lab (z1-z4.py), in the function those forms score 6-188. BLOCK_BORDER at the loop's top or end does nothing.
E. BLOCK_BORDER cannot separate a store from the `xor eax,eax` of the memset behind it (0x1CBE00): the length's shift and copy
   fall behind the border too (21 at best).
F. A single store through a pointer to the member (`float *nx = &out->m_nx[i]; *nx = ..`) moves its neighbour stores by a few
   rows, where volatile, references to the other members and source order do not (0x1AF280 8 -> 6, side 2 only).

UNMATCHED FUNCTIONS WHOSE ROWS ARE MOSTLY XMM NUMBERS (rows left with XMM masked / rows), xs.py:
0x1792F0 0/2 (solved), 0x1CC910 0/32, 0xC07E0 0/12, 0x50F60 0/17, 0x12A210 0/2, 0xBDD90 2/31, 0x130C80 2/16, 0x488A0 4/50,
0x2EF90 4/8, 0x5DFD0 5/11, 0x16EC70 6/30, 0xF59B0 7/25, 0x5DD40 7/18, 0x73CE0 8/34, 0x184BE0 9/18, 0x1C8870 21/46,
0x10FCE0 24/62, 0xF9CE0 81/162. sumorder.py --all lists only 0x11C7C0 (4 sites) and 0x4A740 (1).
0x194A80 is not one of them: a base / index row and a load order (`g60EA1C + m_564`, the game loads the global first).
0x5AC20: the numbering order needed is yAxis.x < h.x < xAxis.x and xAxis.y < h.y (read off the diff, not built).

WHOLE PROGRAM: 1 relink on build/ltcgfull_i15 (ai_016 scratch copy + geometry.cpp): gained 0x1792F0; the compare also lists
0x458C0 (render_022) as lost. The relink logs of m4v and m4x list it too, so it probably does not come from this batch; the
cause was not looked into.

BEHAVIOUR: unchanged. 0x1AF280 stores the same four values. argroles, fieldcheck, constset, switchcheck, branchmap: no row.
UNSAFE FORMS IN SRC: none. No volatile, no border, no assembler added.
FILES CHANGED: src/cg1/math/geometry.cpp (code + note). Notes only: src/cg1/audio/audioengine.cpp, src/cg1/math/math_001.cpp,
src/vehicle/{playercarrumble,vehiclemodel,vehicle_001,vehicle_004}.cpp. Nothing in include/ or harness/.
SPLIT CORRECTIONS: none. SYMBOLS: none.

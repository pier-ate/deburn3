esc50_slots report

Harness TU counts (MATCH/results), before -> after: cameratuning 20/42 -> 20 (untouched), math_001 13/27 -> 13 (untouched),
ai_014 8/20 -> 8, physics_002 15/58 -> 15, C_vt_003AB368 10/27 -> 10 (untouched), surfaces 15/36 -> 15. No match lost.
Note: harness.py's default flags lack /Ob1. Run it with --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" (as progress.py
does), otherwise surfaces shows 12 instead of 15 matches.

va | size | status | attempts | note
0x114F30 | 0x200 | NONMATCHING | 5 | every stack slot now equals the game (slot diff 12 lines -> 0): the dot product's `float r` and the scale's `float t` are written as one { } block each (the inlined Dot / operator*(float) bodies), so they share slot 0x1C and dot is a register value. Left (12 lines): the out-of-line CVec4::operator- (0x11570) is thiscall in the surfaces harness (game: this pushed, slot in EAX), plus the lea registers of block 2 that follow from it. Tried: extra operator- callers in the driver, -inlT56 link flags (both reverted).
0x128A20 | - | NONMATCHING | 2 | not slot-only (the old note was wrong): the game re-reads *nearA through ESI and copies PartMatrix(..).row[3] straight from the result, ~95 non-slot lines. A block around the loop did nothing; `pa = PartMatrix(*nearA).row[3]` shrank the frame to 0x78 (worse). Both reverted, note updated.
0x129040 | - | NONMATCHING | 1 | a/b nested in an inner block: no change. Slot webs differ: game {a, Normalise v}@0x10 and {b, row temp}@0x20, ours {b, temp, v}@0x10. Note updated.
0x16FCD0 | - | NONMATCHING | 0 | analysis only: 0x1C/0x24 are the caller's dead incoming stack-parameter homes, not locals. Note updated.
0x111850 | - | NONMATCHING | 0 | analysis only: instructions, ref counts and first refs are identical, so the swap is spill colouring of webs. Untried: drop `s` and use t->slots[i] at all 23 uses. Note updated.

The law (labs research/esc50_slots/lab1-5.cpp):
- Address-taken scalars (pointer passed to code LTCG can see): slots ascend in the order of each variable's first
  DIRECT memory reference ([esp+x] load or store; lea does not count) in the final code. Declaration order, take order
  and lexical scope have no effect (lab1 A/B/I, lab4 X/X2). Changing only the uses changes the order (lab1 G, lab2 L/M).
  Doubles were placed above the 4-byte locals (lab1 E). CVec4s ascend the same way (lab3 W).
- Aligned frames: same order, with scalars packed against the 16-byte objects and the padding at the bottom (lab3 T, lab4 Z).
- Slot sharing follows memory live ranges, including function-scope vs block locals (lab3 R/U/V, lab4 X3/Y,
  lab5 F1). This refines esc47 rule 1 (lexical-scope packing), which applies when the pointer escapes.
- Ruled out as the decider for spills and coalesced CVec4 copies: 0x111850 and 0x129040 have the same first
  references and counts as the game but the opposite slots, so the webs decide there (esc46). 0x114F30's game layout
  (len below r/t although r is referenced first) does not fit the first-reference rule either. It was matched
  structurally (one block per inline-helper local), not from the formula.
- Under #pragma inline_depth(0), a static __forceinline helper is NOT inlined (it is called out of line). Imitate an
  inlined helper's locals with { } blocks instead.

Files changed:
- src/vehicle/surfaces.cpp: 0x114F30 body (blocks for r/t) + note; 0x111850 note
- src/physics/physics_002.cpp: notes of 0x128A20, 0x129040 (code unchanged in the end)
- src/ai/ai_014.cpp: note of 0x16FCD0
- harness/vehicle/surfaces.drv.cpp: an experiment added and removed again (net: blank line only)
- research/esc50_slots/lab1.cpp .. lab5.cpp (new)
- docs/research/ltcg-matching.md: section "esc50_slots"; docs/RULES.md: one line (esc50_slots)

Further candidates (not done):
- 0x121F80 (src/traffic/C_vt_003B1188.cpp, another agent's file): three MaxF results permuted; check whether they are
  dead parameter homes like 0x16FCD0, and try one block per MaxF result.
- 0x49E40 (src/render/C_vt_003AB368.cpp): colour vs corners swapped, plus constant scheduling.
- 0x1B1370 and 0x1B1780 (src/cg1/math/math_001.cpp): scalar and triangle slot layout. Apply the first-direct-reference rule to the
  address-taken triangles; one block per inlined helper local.
- 0x162440 (cameratuning): a/b pair swapped (CVec4 webs).
- 0x111850: try with no `s` variable.
- 0x114F30 remainder: give the surfaces harness the game's CVec4::operator- convention (find what makes
  harness/core/vec4.drv.cpp build it with this pushed and the slot in EAX).
- Members in other agents' files: 0xA30D0 (C_vt_003ABF34.cpp), 0x121F80 (C_vt_003B1188.cpp).

Merge items: none in shared headers.
symbols.csv rows: none (no new addresses).

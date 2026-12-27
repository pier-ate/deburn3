# Matching notes: src/physics/physics_r381.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

physics_r381. Part of physics_002.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`#include "core/deadlocals.h"`
DEAD_LOCALS_64 (t1x)

## 0x00131780 PartProbeExtents

The part matrices come back through a plain 4-byte-aligned slot (RwMatrix layout, not the forced-alignment CMatrix)
and the anchor row is copied in an inline helper: a forced-alignment object in this function's own body would
re-home the EBX `out` parameter of PartProbeExtents (0x131780) and ModelPartMatrix (0x128680) to the stack (esc43).

The row is passed by reference (esc249): the reference forms &row[3] in EAX, which leaves the game's dead
`add eax,0x30` after the movaps load (a `const CMatrix *` parameter reading m->row[3] did not).

## 0x001318F0 SCarPartFx::Func_1318F0

FUNCTION: 0x001318f0 ?Func_1318F0@SCarPartFx@@
esc560: 6 -> MATCH: PartProbeExtents declared (mesh, probe, out) instead of (out, probe, mesh). Arguments are
evaluated right to left, so `out`'s lea now comes first and the scheduler hoists the mesh load above it (the
game's load / lea / add); PartProbeExtents 0x131780 keeps its registers and MATCH.
History (score 6 (esc323): only `lea ebx,[edi+0x28]` scheduled between the mesh load and its `add esi,0x1060` in the game; tried: mesh via inline helper, via a model local, an int* index, a 0x1060 member overlay, &m_028[0], an `ext` local, out as probe+0x28: all 6; class: esc281 load-use "ready" tie, skip; esc232 (by-value `CMatrix ModelPartMatrix(int)` tried 3 ways, all reverted): through a `return fx->ModelPartMatrix(part)` forwarder ModelPartMatrix keeps EBX and its MATCH but the rows are read from the slot ([esp+0x40]) and the two temporaries share one slot (24); `CVec4 f() { return ModelPartMatrix(part).row[3]; }` helper: EAX read + EBX, but PartProbeExtents 0x131780 loses MATCH (94); the same returning __m128: 33, PartProbeExtents lost; direct `*dst = ModelPartMatrix(part).row[3]` in a forceinline helper: slot pushed (44). The game keeps a dead `add eax,0x30` after each row[3] load from ModelPartMatrix and puts `lea ebx,[edi+0x28]` before `add esi,0x1060`; tried: a pointer-to-row copy helper (61); suspect: how ModelPartMatrix's row is addressed; best score 14)
older: best score 14: our body = game except the game's dead `add eax,0x30` after each ModelPartMatrix row[3] load and `lea ebx,[edi+0x28]` scheduled before `add esi,0x1060`; tried: pointer-to-row copy helper, worse 61; suspect: the row copy was a CVec4 member operator returning a pointer/ref in the original; note tryfn's --show text for this VA prints Func_129640's diff, read --dump instead. Older note esc43: enabled; PartProbeExtents 0x131780 keeps EBX `out` and its MATCH, zero now in EAX as in the game; left: ModelPartMatrix 0x128680 still takes `out` on the stack (its own open problem: probably another caller of it in this harness holds a forced-alignment object, ltcg-conventions.md R11 / esc15) and the call set-up scheduling that follows from it
Binds the effects object to a car definition: fits the part box extents from the model's mesh, takes the
two anchor rows from part matrices 2 and 3, then resets everything (0x12FEE0).

`CVec4F g_partProbeT[7] = {`
0x0040B050 (q33x: from core/vecdata.cpp)

`CVec4F g_partProbeTZero(0.0f, 0.0f, 0.0f, 0.0f);`
0x004A38F0 (q34x: a constructor with zeros, LTCG's block 0x4A1F70-0x4A4390)

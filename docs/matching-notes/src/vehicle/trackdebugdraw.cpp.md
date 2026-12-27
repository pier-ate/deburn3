# Matching notes: src/vehicle/trackdebugdraw.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00116E30 CDebugDisplay::DrawCollisionTris

h8v 96 -> 60: the two ends through SetEnd (or q declared after line.a's stores: the same code). Every row left follows
from k's stack slot, which the whole-program link already has; there the old source's other rows were exactly these
address computations, so a MATCH in that link is expected (not run).
h5v (96 holds in the harness, 37 in the whole-program link): not one real callee: 24 whole-program objects linked in front
one at a time and all together, the link order, -inlT56 and the whole-program object of this file all give 96.
FUNCTION: 0x00116e30  (i5v MATCH 60 -> 0, harness only: the real caller DrawDebug 0x13FB0 and the real second pass 0x1171F0 linked, in
the order TU, vehicle/hulldebugdraw, app/appstate; 0 in the whole-program link since h8v. History: k kept in a register in the first inner loop where the game spills it to [esp+0x2c], so every slot sits 4 higher; esc403: score 145; esc509: 96 = the pending triangle indexed straight off tris[slot] (a `CDebugTriList &list` local stopped VC folding v's +0x30 into the index: 145 -> 119) and the g/a stores inside an `if (i < numTriCars)` guard over a do-while (the game stores them after the jbe guard; 119 -> 96); a for loop under an if guard: 160; k declared once per car: no change)
f43k (96, nothing kept): CONV_EXPOSE(q) in the first loop gives 66 but only by parking q (stored 0x2c) in the slot where the game keeps k (edx after the div, 0x116F5F); a coincidence, not the game's variable.
f10a (96, nothing kept): the k spill is not reached by the loop's spelling: k stepped in the for increment,
a `next` local copied into k at the top, unsigned j, q before p, `k++; k %= 3`, `k = (j + 2) % 3`: 96 each;
k stepped before Draw: 143.
Draws the triangles recorded for each car this frame in green, then the pending triangle of the
car's own list in white, and clears the list of cars.

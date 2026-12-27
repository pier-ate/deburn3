# Matching notes: include/physics/partfx.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc42: canonical layouts of the objects every view below covers: the object is SCarPartFx (damage+0x300),
m_pose/m_box is SCarDamage, m_model/m_state is SCarPartModel, m_owner/m_matrix is SCarDefinition.

---- added by p215_phys ----
0x12D310 (a=EAX, b on the stack, angle=EDI, return slot=ESI, ret 4): axis and signed angle from a to b.
i4p: returned by value (the old form took the return slot as an explicit out pointer).

0x131780 (probe=EDI, out=EBX, mesh=ESI, caller-pop): four extents of the mesh along the probe axes, at least 0.05.
Parameter order (mesh, probe, out) from the one game caller's set-up order (esc560: 0x1318F0 MATCH).

0x130700 (n=EAX, v2=EDX, v1=ESI, out=EDI, p/v0/maxSq on the stack, caller-pop; src/physics/physics_002.cpp):
projects p onto the plane of triangle (v0,v1,v2) with normal n; true when within maxSq of the plane and inside.
Declared with n after the stack pointer v0 (esc221): n and v0 tie for the scratch registers at entry and the
later-declared one wins EAX, as in the game (the esc210/esc219 rule); (v1, v2, n, out, p, v0, maxSq) gave the
reverse (TriProject 82 -> 78, MeshClosest 0x1309F0 4 -> 3, then MATCH).

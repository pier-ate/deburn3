# Matching notes: include/vehicle/entitycontacts.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

A contact between two entity slots, as the contact handlers see it (0x001135E0, 0x00113890, 0x00113960,
0x00112E70): the contact result first, then the two slots. Formerly named CCollisionPair here, which clashed
with vehicle/collisionhull.h's CCollisionPair (the 0x210-byte hull-pair work block filled by SetupPair
0x10A9D0, a different object); esc42 renamed this one. Evidence: 0x1135E0 reads point/normal/depth/hit
through the same pointer (src/vehicle/entitytable.cpp CHitResult), a/b by every handler.

0x00113960 (ret 8; holds an aligned frame). The body never reads the world, but the game's callers still push it: a
one-member struct by value keeps its stack slot under LTCG, a plain pointer is dropped (h7v, 0x1135E0).

The cue table is ONE object (w30a; f13a: the game reloads the count after a `cues[count]` store): the count at
+0x00, the handles from +0x10. It lies inside the 0x737674 g_crashPropTable (debug/entitymgr.h: +0xC looseCount,
+0x1C loose[]; the +0x06/+0x08/+0x0C bytes are entitytable.cpp's g_cueRows / g_cueCounts / g_cueRecs).

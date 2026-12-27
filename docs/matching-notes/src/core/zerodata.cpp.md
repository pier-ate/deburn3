# Matching notes: src/core/zerodata.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Game data that is zero or a start-up value in the file (b7x): buffers the renderer and the front end fill, and constants the game
computes in its start-up code (StartValue makes our compiler do the same). Every extent ends at or before the next named object.
Data only, and no game header: the structs carry the tags and sizes of the ones the users declare, their members do not matter here.

`struct C2DVertex { float raw[6]; C2DVertex() {} };`
cg1/render2d/render2d_006.cpp (dp1: the vectors' constructors put g_2dVerts into LTCG's block of start-up objects)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

# Matching notes: include/render/viewrender.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x40660 (same TU, not decompiled): refreshes the shader-constant block of the manager at +0x500
from the active render target's description (block in EDX, manager pushed, ret 4). Declared
(gm, block): the callers set EDX before `push gm` (R9; esc86, 0x3D9E0 MATCH). LTCG still gives
block EDX; the old __fastcall(unused, block, gm) form pushed gm first.

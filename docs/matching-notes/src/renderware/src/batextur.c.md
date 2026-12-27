# Matching notes: src/renderware/src/batextur.c

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001E3140 TextureDefaultMipmapRead

FUNCTION: 0x001E3140
The loops over the levels are `while` loops: with `for` CL takes the end of the function for a place that runs often and expands
RwTextureCreate there, which the game calls (docs/research/renderware-matching.md, "Rules from the open core files (rw3b)", rule 6)

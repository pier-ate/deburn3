# Matching notes: include/render/instancedmesh.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x00038C60 (src/render/trackmesh.cpp). Inline: the out-of-line copy is a COMDAT, and a COMDAT
callee counts as clobbering every scratch register, so Setup holds `rotate` in BL (esc31).
The box's eight corners: the bottom face min, +z, +x+z, +x, then the top face (+y).

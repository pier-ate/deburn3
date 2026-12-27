# Matching notes: include/cg1/viewcamera.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x1C8870: the matrix that maps a world point to texture coordinates of the camera's view (with
`offset` in texels of the inverse view window). Column 3 is left unset.
cam=ECX, invWindow=EDX, return slot and offset on the stack, caller-pop.
esc656 (tools/paramswap.py): the names follow the definition (movieplayer.cpp); they were (cam, invWindow, offset).

# Matching notes: include/frontend/feheaploop.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CFeTexDict::Free (0x1C68C0) for loops over one layer (h13w, f38n's two-pointer body): with the layer slot and its
block list as two pointers VC hoists only layer * 16 out of the loop, as the game does (0xCD560, 0xEEFD0). The
same operation as CFeTexDict::FreeInline; the straight-line sites keep FreeInline.

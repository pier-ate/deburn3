# Matching notes: include/frontend/fetextures.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The front end's icon textures: one array inside g_carSlots (g_carSlots+0x63C), filled by
LoadFeSlotTextures and indexed by icon number (kRowIcon in C_vt_003AB480.cpp, the title icons in
C_vt_003AB490.cpp, the goal marks in widgets_007.cpp). h9w: this was declared as one pointer, with
further externs for single elements, so indexed reads returned neighbouring globals in a linked image.

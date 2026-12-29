# Matching notes: include/render/bitmapfonts.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The three bitmap fonts that are linked into the program (q36x; defined in render/carmeshdraw.cpp, one behind the other at 0x3E7B98).
CGraphicsManager::Construct 0x3C8A0 copies the pictures of each into the graphics memory, InitBlurEffects 0x2EF90 hands the
fonts to the manager and looks their textures up in the font's own dictionary.
Three objects, not a table: VC moves the load of a member of a plain struct object over stores through pointers (the four loads
at 0x2F008-0x2F0AB), but not that of an array element or of a struct inside a struct (39 instead of 0). Nor may any function take
the address of one of them, not even for a reference parameter of an inline function.

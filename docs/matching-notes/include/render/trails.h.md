# Matching notes: include/render/trails.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`float f58, f5C;`
+0x58 (q3x: typed, the table's start values need it)

`float f6C, f70;`
+0x6C (0; floats: the start-up code 0x261360 stores them from the register of its 0.0f, q25x)

AllocTrailMemory walks 6 defs: the game's loop ends at 0x4191EC = &g_trailDefs[6].pointsBig (esc290; 7 read
past the end, which the address-masking harness still called a MATCH)

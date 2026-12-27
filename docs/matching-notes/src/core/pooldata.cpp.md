# Matching notes: src/core/pooldata.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

WHOLE-PROGRAM: native
A literal of the compiler's constant pool that src/ reads by name and that matches only while the compiler does not see its value
(b7x: 0x380D0 and 0xC6720 lose their match in the whole-program link otherwise). So this file is compiled without /GL there
(tools/ltcgfull.py tu_mark). The literals that must be visible are in core/gamedata.cpp.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

q31x: their readers take them from memory (core/rdataconst.h, traffic_r378.cpp, C_vt_003B1108.cpp, cameratuning.cpp); nothing defined them, so
the final link read the original's words.

q3x: 54 loads and no store in compiled code, so its value must stay hidden too (it was a zero stand-in: no number showed its minus).

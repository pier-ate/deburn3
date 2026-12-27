# Matching notes: src/cg1/valuedb/valuedb.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`CValueDB *g_valueDB = 0;`
0x004A1E94 (q33x: from game/gameobj.cpp, which sets it)

`int g_valueDBCrcTable[256] = {`
0x003F7700 (q30x: not const, it stands in .data)

## 0x001AF250 ValueDBCrc

(q32x) Not in the game's code, and what it did is not known: the game has the text "\n" at 0x3B12BC, in front of "GtCommVa%04d" (0x3B12C0,
Register above), so a function of this file behind Register had it, or an early one of valuedb/cgsid. The linker dropped the function; the text
stayed because D3D's debug output reads the same one (0x357155). This stands in for that function.

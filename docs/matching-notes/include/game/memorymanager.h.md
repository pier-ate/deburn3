# Matching notes: include/game/memorymanager.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CStatusTable: the game's shared memory buffers. Slot 0 (0x22F60) of the derived C_vt_003AAE48 allocates three blocks and lays them
out as a list of CLock entries behind the vtable pointer; a loader takes an entry with TryAcquire(mode) and gets its buffer.
Entries are selected by (type, index) and by the table's mode (+0x984: 0, 1 or 2), so that the front end and the two race modes
share the same memory. Both methods are virtual and are reached only by tail jumps from derived overrides (0x23A64 and 0x23B6C).
Types 1, 3 and 5 have one entry per mode; types 2, 6, 7, 9 and 13 one for mode 2 and one for the others; types 1, 2, 6, 7
and 21 are arrays indexed by the second argument.
p8x: the entries begin at +4 and are CLocks (they were 16-byte records from +0x10 on, shifted by a word against game/memoryblock.h).

`CLock m_rec904;`
+0x904 the globe / scratch buffer (fe3d)

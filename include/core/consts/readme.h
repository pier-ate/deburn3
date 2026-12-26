// core/consts/*.h: the game's header constants, written so that every file that includes them leaves the same data
// as in the game (docs/research/header-constants.md). NOTHING IN src/ INCLUDES THEM YET: the final link turns them on
// per file (config/xcu/header_profiles.csv says which headers a file has, in which order).
//
// What a file gets from them, in this order of the headers:
//   .rdata      one copy of each literal `const float` that an initialiser, an inline function or the file's own code
//               reads (0x3830E8-0x3AA000);
//   .CRT$XCU    one entry and one small function per derived constant (`= krA - krB`, `= 1.0f / krA`, `= krA`,
//               `= (float)knA`): the compiler does not fold those under /GL;
//   .bss        one float per derived constant. Its place follows from a hash of its NAME and of its number in the
//               file: never rename, add or remove a derived constant or a CConstVector without
//               `python tools/hdrconsts.py check` (3 minutes, compares all 580 files with the XBE);
//   .data/.bss  the constant vectors.
// Names in this style (kr = const float, kn = const int) are our own: the PS2 map keeps no float constants of
// headers. A wrong meaning can be corrected for literals at any time, for derived ones only with a new name search.
#ifndef CORE_CONSTS_README_H
#define CORE_CONSTS_README_H
#endif

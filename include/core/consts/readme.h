// What the headers in this folder are for. The game's source files all included the same common headers, and those held
// constants: unit conversions, screen margins, axes. A constant of a header is not shared in C++: every file that
// includes it gets its own copy in memory. So nearly every .cpp of src/ begins with a list of core/consts/ headers. They are there to
// put the same copies in the same places as in the game, not because the code below needs them: most files read few of these
// constants or none, and many of the constants have no reader at all. A .cpp with nothing but this list is a file of the game of
// which only the constants are known here.
// If you only want to read the code, skip the list; if you change a file, leave the list and its order as they are.
//
// The headers are written so that every file that includes them leaves the same data as in the game
// (docs/research/header-constants.md). Every file of src/ with a row in config/xcu/link_order.csv includes
// those of its row in config/xcu/header_profiles.csv, in that order, in front of everything else.
//
// What a file gets from them, in this order of the headers:
//   .rdata      one copy of each literal `const float` that an initialiser, an inline function or the file's own code
//               reads (0x3830E8-0x3AA000);
//   .CRT$XCU    one entry and one small function per derived constant (`= krA - krB`, `= 1.0f / krA`, `= krA`,
//               `= (float)knA`): the compiler does not fold those under /GL;
//   .bss        one float per derived constant. Its place follows from a hash of its NAME and of its number in the
//               file: never rename, add or remove a derived constant or a CConstVector without
//               `python tools/hdrconsts.py check` (3 minutes, compares all files with the XBE);
//   .data/.bss  the constant vectors.
// "Optional" behind a constant: only some files of the game have it, those whose own code reads it.
// Small inline functions such as BetweenEightAndFiveHundred are called by nobody: they stand for functions of the game's headers
// that read these constants, and keep them in every file.
// Names in this style (kr = const float, kn = const int) are our own: the PS2 map keeps no float constants of
// headers. A wrong meaning can be corrected for literals at any time, for derived ones only with a new name search.
#ifndef CORE_CONSTS_README_H
#define CORE_CONSTS_README_H
#endif

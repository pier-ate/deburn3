# Matching notes: include/core/consts/barrier.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

For the harness only (q6x): in the game a start-up function that LTCG cannot run at link time (g_game's constructor, which
registers a destructor with atexit) stands in front of every file, so the derived constants (`= krA - krB`) of the files behind
it stay start-up code and are read from memory. A harness links one file without g_game: without this object the
compiler would fold those constants into the functions that read them. Include it in front of the header constants.
The whole-program link (B3_WHOLE_PROGRAM, B3_HEADER_CONSTS) has the real one; no other compiler needs it.

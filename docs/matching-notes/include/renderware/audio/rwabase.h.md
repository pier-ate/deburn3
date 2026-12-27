# Matching notes: include/renderware/audio/rwabase.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

/* o = a x b. One spelling for all seven functions that use it (rwalistener.c, rwaphyslistener.c). Every pair of brackets around a float operation
   counts: it is a step of its own for the compiler, though it leaves no code (docs/research/renderware-matching.md, "rwaH"), so this macro says
   how many the library's had: two around a product, one around the difference. */

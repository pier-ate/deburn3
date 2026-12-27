# Matching notes: include/vehicle/slottables.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The per-slot tables (six racer slots): separate globals in the game, adjacent in declaration order.
w57b: one struct made a store to value[slot] alias the generator key, so 0x104E20 reloaded it every step.

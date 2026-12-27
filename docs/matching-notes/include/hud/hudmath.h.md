# Matching notes: include/hud/hudmath.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

core/maths.h Min/Max (MMX asm, HAND-ASM there) forced inline. With plain `inline` the harness
calls the out-of-line copies in 0x51970, but the game inlines them there; a __forceinline wrapper
that only calls the core helper expands it (esc18; the same as profile/profile's MaxI/MinI).
MaxInt(a, b) is core Max(b, a): 0x51B10 stores the lap before the 0, so with right-to-left
argument evaluation the movd'd zero is the *first* argument.

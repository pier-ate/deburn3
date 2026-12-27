# Matching notes: include/profile/calculateddata.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

What the game works out from a profile record (game/savegame.h): which cars, events and tracks are open, and the
counts the profile screens and the online ranking show. ApplyProfile 0x1BE60 fills it.
ONE object of 0x278 bytes in the game (0x0044CFC8; the PS2 build calls it gCalculatedData): 0x1B5C0 copies it whole and
its first 0x162 bytes once more. As globals of their own its parts could not alias each other (Profile_1C340), and in a
link of ours 0x1B3A0 and the copies would run over whatever the linker puts behind the first of them. (n17x, o5x)

Open race and crash events together. (q36x: read through `this` the two loads have a fixed order. A sum of two members named
directly is a load-order tie: 0xD2020 crossed them at 25 of 64 symbol pads.)

Copies made whole (ResetProfile 0x1B5C0: rep movsd of 0x9E dwords, then of 0x58 dwords and a word), one object each (p3x).

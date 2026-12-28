# Matching notes: src/track/roaddebug.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Structs of vectors, not CVec4 arrays: an array of a class with a constructor goes through the vector constructor iterator
(0x11000), which the game does not call here.
The upper / lower end of a ribbon, then the link's two ends 5 below it (their upper points are locals of their own).
s1x: matching: this grouping gives the game's stack slots; a second one does too, so it is not proven to be the original.

## 0x00043EC0 DrawShadowConst5

A strip of `count` vertices of 0x20 bytes with the shadow constant in vertex shader register 0x70. p5x: an inline function whose only user is
the function below (the game lays it out between render/shadow.cpp's functions): the picked link calls the copy at 0x2C9E2 and 0x2CC8F, the
loop has it expanded. render/shadow.cpp held a second body of it.
FUNCTION: 0x00043ec0 ?DrawShadowConst5@@YAXHH@Z

## 0x0002C640 DrawTrafficDebug2C640

FUNCTION: 0x0002c640 (MATCH s1x 4 -> 0: one stack slot more in front of the two last float slots, tools/slotorder.py. Older: m8r unchanged, ~20 forms: dead vectors, scaled temporaries, len split, all 4; h14c: 4 holds, but the whole-program link falls from 283: the vectors as members of two structs
instead of CVec4 arrays (the link calls the array constructor iterator, the game does not; the harness hid it). 100 more
forms of the ribbon sums: 4. h13c 162 -> 4: 16-byte aligned vertices, and one pair for the two green colours, reused for
the ribbon's ends. Left: only the slots of the two scaled-`dir` temporaries in the loop's last arm (0x158 / 0x15c) are
exchanged; about 240 forms. h12c 207 -> 162: one `dir` for the function, the link's node record read afresh for the
flags and the next link. h11c 1036 -> 207: the picked link and the loop are two hand-written copies in the game;
they differ: the picked link's start ribbon begins in colour0, the loop's in colour1 (ours used colour0 in both, a visible
difference). DrawShadowConst5 expands in the loop only, as an inline at -inlT56 does.)
Called from CAppState::DrawDebug (0x13FB0) when the app's debug flag at +0x25F1 is set.

(q27x) This file is the first to use CVec4::NormaliseLength (as app/carviewer.cpp for Normalise). A discardable COMDAT, removed by /OPT:REF.

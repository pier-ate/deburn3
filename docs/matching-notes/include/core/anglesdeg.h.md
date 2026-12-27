# Matching notes: include/core/anglesdeg.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Angles in degrees out of a tangent or a sine (q24x). The game reads 180 / pi everywhere from the constants of row 289 (carstats.cpp, 0x395D78):
a value has one address in the program, the one its first compiled reader names, and an inline function's constant is that of the first file
that USES the function. carstats.cpp uses AtanDeg, so the conversion stands in one function under AtanDeg and ASinDeg.
Include it behind the file's constant headers (core/consts/allmaths.h) and in front of everything that includes core/maths.h.

Pitch or roll in degrees of a unit vector's y (q19x). The product is a value of its own: written out as
`0.0f - ATan2(..) * krRadToDeg` VC folds the sign into the constant, the game subtracts from zero.

# Matching notes: include/net/ipoctets.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

i3n: `int` members set by a constructor make VC compute all four octets before the first push; the 16-bit cast of
the top octet keeps the game's redundant `and ecx, 0xff` behind `shr ecx, 24`.

# Matching notes: include/world/trafficaxle.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The axle's four edge-vertex indices. A named union, not an anonymous one: CTrafficAxle's implicit copy
moves it as two dwords (0x1A8A59-0x1A8A62), and VC7.1 copies an ANONYMOUS union member by member
(word moves for the shorts, then dword moves for the pair: both emitted, esc448).

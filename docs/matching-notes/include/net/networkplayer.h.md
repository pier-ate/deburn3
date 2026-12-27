# Matching notes: include/net/networkplayer.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The player record seen through its virtual interface (vtable 0x003AC6E8, bodies in net/C_vt_003AC6E8.cpp; the session's constructor
0x0FC3D0 builds the eight records). CNetPlayer in net/netsession_min.h has the same layout but no virtuals, so it can be embedded in
aggregates. (q28x: moved here from C_vt_003AC6E8.cpp for net/netsession.cpp.)

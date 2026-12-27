# Matching notes: include/app/feloadtask.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The packet buffer at CB3FrontEnd+0x264: a bump allocator over a memory block, with an optional block of its own.
q1x: the class has a constructor and a destructor. The evidence: 0x18CBC0 has one as a local, whose failure exits call
Release twice (0x18CD57 by hand, 0x18CD5C the destructor); g_game's constructor 0x15790 stores the same three fields for the
member (g_game + 0x2D0CC); and g_game's atexit function 0x2CC1F0, the only one of the game's 13,958 start-up
functions, is the destructor of that member.

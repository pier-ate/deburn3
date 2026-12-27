# Matching notes: include/core/loadqueue.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x11030 is a void Init() (this=EDX), not a constructor: as a ctor its implicit `return this`
pulls `this` into EAX (esc285: MATCH as Init). CB3Game::Init (0x15C42) calls it on its member.

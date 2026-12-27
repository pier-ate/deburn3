# Matching notes: include/render/flare.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`CFlareVertex() {}`
(q34x) puts the arrays of them into LTCG's block of start-up objects, as in the game

`struct CFlareQuadVertex { float x, y, z; unsigned int colour; float u, v; CFlareQuadVertex() {} };`
(q34x) the constructor: LTCG's block of start-up objects

0x32DC0: sun flare set-up (a=EAX, p=EDI, height and size on the stack; caller-pop). esc230: p is declared
first: with it the four CEnvironment callers (environment.cpp) get the game's local slot order, and LTCG still
homes a in EAX and p in EDI (SetupFlareA's own harness state unchanged).

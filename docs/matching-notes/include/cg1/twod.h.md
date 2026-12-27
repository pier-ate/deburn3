# Matching notes: include/cg1/twod.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The 2D library's shared scratch arrays for rectangle corners and UVs (508 each). They are ONE object in the game:
a corner store and a UV load may alias, and UV addresses are derived from the corners' (+0xFE0)
(h9d: 0x4E960 173 -> 8, 0x1C1CB0 169 -> 8, 0x1C28E0 17 -> MATCH).

`#define g_2dTexelBias (*(CVec2 *)&g_2dVSConst[6])`
0x004A1AF8, UV bias added to the rectangles (Set2DTexelBias, 0x001C8650) (b6x)

0x001C7430: count axis-aligned rectangles, corners corners[2i]/[2i+1], offset by origin.
esc99/esc100: the REAL declaration orders of 0x1C7430, 0x1C7710 and 0x1C7C90 (every caller converted
in esc100; the old (corners, colour, origin, ...) declarations are gone). colour=ECX (forwarded to
Pack2DColour), the corners=EAX, origin/count/uvs on the stack. The declaration order shows in every
caller (R9): the corners (EAX) are set up before the colour (ECX) when the colour is a stack local
(game: 47/66 and 51/62 call sites `mov eax,corners` before `lea ecx,[esp+x]`).

0x001C6660: totalSize=ECX, nodeCount=EDX, the rest on the stack (ret 0x10). An LTCG-custom function with
nodeCount declared FIRST: every game caller (0x15C85, 0x52849, 0x63062) sets ECX (totalSize) up before EDX
(nodeCount), and call sites set register args up right to left in declaration order; an explicit __fastcall
(totalSize, nodeCount) sets EDX first (esc268/esc293). Never pin it.

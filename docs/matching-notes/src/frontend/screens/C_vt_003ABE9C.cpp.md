# Matching notes: src/frontend/screens/C_vt_003ABE9C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000813B0 ExtrasListOpen

FUNCTION: 0x000813b0 ?ExtrasListOpen@@YG_NPAUCExtrasList@@@Z
(formerly not matching:  same instructions; the list/items Setup LEAs: game list=ECX early and items=EAX late, ours both early with EAX/ECX swapped, and the last item's two flag stores land after the pushes; tried: list/items locals at the top or mid-way, list stores moved late, forceinline Setup wrapper, help store order, no cursor cast; suspect: scheduling/regalloc tie also seen in look-alike 0x85170; best score 28 with the driver's own SetHelp stand-in this=EAX help=EBX; the help block matches since esc142's help-text local)
Opens the extras list screen with the cursor on its current entry: five text rows, the title, the fader and the help line.

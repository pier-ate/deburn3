# Matching notes: src/frontend/screens/C_vt_003ABE24.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0007B7C0 C_vt_003ABE24::Slot0

FUNCTION: 0x0007b7c0 ?Slot0@C_vt_003ABE24@@
esc375: matches with the back-out tail written twice (default arm and case 5) through the BackOut inline:
constant registers are counted before identical tails merge, so the two copies give the game's EBX=0 / EDI=4
(three copies, one per arm, don't merge: 87). Earlier notes: (constant registers only; the game holds 0 in EBX and 4 in EDI across the whole body (cmp byte [m_started],bl; push ebx; sub eax,edi; mov [phase],edi), ours uses immediates and test al,al; branch layout and call set-ups match once the answer switch has case 4 / default / case 5 in that order; tried: if-chain with ||, switch with fall-through default, header inline helpers PlayFeStartSound/PlayFeBackSound; Poll stand-in may differ in its clobber set from the real 0xCD2A0 (real callee not linked))
The per-frame poll: while the prompt is up (phase 5), prompt answer 4 (accept) leaves the screen
with the start jingle, 5 or the back button leaves it with the back cue.

## 0x0007B8D0 ShowPromptBar

(q38x) As in C_vt_003AC0E8.cpp: nothing reads them.

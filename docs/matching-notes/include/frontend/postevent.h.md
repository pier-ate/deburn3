# Matching notes: include/frontend/postevent.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`void __stdcall Func_E5570(int row, int slot, int racer);`
0xE5570 (four stack args, ret 0x10; aligned frame; l3x)

spr third (esc195, R9): every game call site sets EBX (spr) after the two stack pushes and before ECX/EDX.

`void FeRowSetNames(CB3PostEventComponent *w, int a, int index);`
0xE79A0 (a=EAX, w=ECX, index=EBX; caller-pop; esc202: w first = the game's set-up order, R9)

w before index (esc196, R9): the game's callers set ECX (index) before EBX (w).

# Matching notes: include/frontend/widgetmgr.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`void SetArrow(int dir, int value);`
0xC8BF0 (this=EBX, ret 8; p125_fe: placeholder name; value int: the caller 0x87F13 pushes the full dword, esc387)

0xC8F10 (heading.cpp; widget and style on the stack, ret 8, returns true): sets the title
widget's style up and activates it. One declaration for every caller (esc41: C_vt_003ABE6C and
screens/posteventpage had it as `void Func_C8F10`).

0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18) (p10_fe: added, placeholder name)
c = position, b = size (ECX), a = arrows wanted (EAX), d = pivot. The order is the callers' evaluation order
(right to left): a before b before c (esc561: 0x8AB50, 0x8B180; h1l / h2l: 0x89330, 0x8BD20 MATCH).

p235_fe (added): 0xC3370 (this=ECX, flag=AL) resets and registers the widget's root node;
0xC3E90 (this=EBX, style=EAX, id on the stack, ret 4) lays out the next cached sprite; `style` is the
table's unsigned short word (0xC3D00 passes it unwidened: `xor esi,esi; mov si,[..]; mov eax,esi`; esc244).

0xE9DA0 (this and six arguments on the stack, ret 0x1C): (re)builds the widget. w52g: returns true
(`mov al,1` before the epilogue, 0xEA1FB; no caller reads AL).

p6_fe (added; MERGE ITEM). 0xD0890 (this=EBX, flag=CL, four on the stack, ret 0x10): lays
out a text message box.
esc588: c is a byte test (`mov al,[ebp+0x14]; test al,al`); returns true (`mov al,1` before the
epilogue; no caller reads it).

`void Func_D0860(int textId, int a, int b, bool flag, bool c);`
esc588: c bool as in Func_D0890

0xD19F0 (this on the stack, sel=EAX, ret 4): fills the item table for the box mode; returns the item count.
esc588: int, not unsigned short: the game's only caller 0xD0890 pushes EAX with no movzx.

0xEDAF0 (this on the stack, mode=AL, text=ECX, a8=XMM6, five more on the stack, ret 0x18).
a8 is passed through untouched to 0x1C2790 (which reads XMM6); it must be declared before
a9/a10: a float preceded by 8+ stack dwords stays on the stack (esc3, R8). text is declared
after textPos/textPivot: of the three pointers live across the Alloc call, the last-declared
one gets the register (esc25).

W4C (added): 0xF0EA0 really takes nine arguments: eight on the stack, with a bool at +0x1C
(read at the end) before the width, and a bool in CL (stored at +0xD1). MERGE ITEM: this
replaces the declaration above. esc616: returns true (`mov al,1` at the end; no caller reads it).

0xE2D80 (this ESI, list ECX, items EDX): a list of menu entries (W4C: added). w52g: returns true
(`mov al,1` at 0xE312A; no caller reads AL).

0xCBE40: this=ECX, flag=AL, the rest on the stack (ret 0x14). Ends `mov al,1` (esc618: bool, returns true).

0xCCFF0 (this ECX, index EAX, x on the stack, ret 4): places the icon of row `index`. h15w: `held` is not read
(an icon has no larger style); its call in 0xCC440 leaves the game's result-less `cmp esi,eax` at 0xCC85F.

esc67: the 64-bit prompt-flag mask of CB3PromptsComponent::Func_D4700/Func_D5DA0 built from its two dword
halves, for call sites that still compute the halves apart (a natural u64 form is the follow-up).

0xD4700 (this and the 64-bit prompt-flag mask on the stack, c in EDX, ret 0xC; returns true).
esc67: the mask is one unsigned __int64 (the game tests it straight from [esp+8]/[esp+0xC]).

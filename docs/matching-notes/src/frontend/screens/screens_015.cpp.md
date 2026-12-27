# Matching notes: src/frontend/screens/screens_015.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0007B970 OpenClassMenu7B970

FUNCTION: 0x0007b970 ?OpenClassMenu7B970@@YA_NPAUSClassMenu@@@Z (f6c 16 -> MATCH: the first three items are
written through their own CMenuItem pointers (`items` = the array, also Setup's argument, then `second`, `third`),
items 3-7 through screen->items[k], in plain source order (highlight before enabled in items 0/1). The `items`
local gives the game's registers (pos copy AX, list ECX, items EAX); each pointer local moves the two Setup
leas one step later (no pointer: both before item 2's text store; `third`: list in place, items 5 instructions
early; `second` too: both in place). Every item through its own pointer matches as well; `items[1]` / `items + 1`
instead of `&screen->items[1]` does not (8). History: esc616 32 -> 16 with `bool *` highlight slots; esc505 101 -> 33 from the driver's stand-ins only: Refresh 0xD3AF0 with a second value live across its clobber call (this then lands in EDI, the game's register; the screen copy from EAX into ESI and the EDI constant 3 came back with it) and SetText 0xC9240 storing style before this (style EAX, this ECX); esc515 33 -> 32: the driver now includes the real AnyComboHeld/GetPads bodies (game_002.cpp), AnyComboHeld conv SAME (this=EDX); left: the item flag store order (the game keeps source order: items 0/1 highlight first, 2-7 enabled first, as if the flag slots were aliased; ours always stores enabled first; flags written through a forceinline `bool *` helper, a `bool en[8]` array (45) and last as if/else (159) did not move it), the list.pos copy register (game AX, ours CX) and the Setup list/items lea registers (source order of highlight/enabled does not move it) and the Setup list/items push order; old note: the first ~90 lines (entry, the category scans, flag stores) are identical; differences: the game copies the screen from EAX into ESI after the pushes (ours has it in ESI directly plus an extra push ebp) and keeps the constant 3 in EDI (category-3 compare and Func_D4700's third argument) where ours uses immediates; tried: 1 build, untried: shared `3` variable, item store order)
M32: the cached `strings` local (took EBP) is gone and the driver escapes &g_textBank, so the item stores reload
g_textBank->strings like the game; open: screen arrives in ESI (game EAX, copied), constant 3 not in EDI.
Opens the car-class menu: makes the screen current, builds the eight menu items (a class is
enabled when it has an unlocked vehicle), lists them in the menu widget and shows the title.

esc366: the nine-argument Setup (the game pushes b1C=false before the width and passes flag=false in CL)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

---- C_vt_003ABEC4.cpp until q2x (tools/filemerge.py) ----

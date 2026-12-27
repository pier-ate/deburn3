# Matching notes: include/frontend/textpanel.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc153: the box height a8 (ShowTextPanel's `unused`) is a const reference: the game reads a global height
(g_fe_56F024 in 0xAA2F0, 0x98E80, 0x9C360) after the text sprite's Alloc, right at the SetupTextBox call
(`movss xmm6,[..]` after `call 0x1C6850`); a by-value float loaded it before the Alloc. Computed heights
(`size.x - 16`, 0x98BC0 MATCH kept) are temporaries and still load early. 0xAA2F0 72 -> 64, 0x98E80 64,
0x9C360 181 -> 173, 0xA9590 201 -> 193; no MATCH lost in frontend/online.

esc151: through the member, not a `spr` local: the sprite then takes ESI for the whole range and the
text/texture EDI/EBX, as in every online caller (0xA5EE0, 0x98BC0, 0x962C0, 0xB3840 MATCH); with the
local the text took ESI and a spare EBX cached 0 (the cluster `push edi` vs `push esi` at 0x1C2790).

i9s / i9o: the sprite is stored first and re-read from its member for the inline SetupStyledTextB. The game
then keeps a second copy of the pointer (`mov edi,esi`); a local pointer loses it (0xB4770, 0x9CB60).

# Matching notes: include/frontend/feicons.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x1C7710 Draw2DTexturedStrip (pos=EAX, colour=ECX, the rest on the stack): queue a textured polygon of
`count` corners offset by *origin; declared in cg1/twod.h in the game's order (colour, origin, corners,
count, uvs) (esc99/esc100; was Draw2DPoly here and HudDrawPoly in hud/hudwidget.h).

0xF9320 (render/iconsprite): this=ESI, size=EDI, id=EBX, the rest on the stack (ret 0x14). size stands before id: arguments are set up from
right to left, and the caller 0xBCBA0 ends id's register before it sets EDI (m42x).

0x1C32C0 (render2d/sprites; p16_fe, placeholder name): a rectangle that also keeps anchor and
pivot at +0x20/+0x28 and `data` at +0x30; draw callback 0x1C35B0. this on the stack,
size=EAX, pivot=ECX, then data, anchor and colour on the stack (ret 0x10).
Declared (pivot, size) (esc139): register arguments are set up in reverse declaration order
(R9) and the game's callers load EAX (size) before ECX (pivot) (0xA83A3, 0xBADCA, 0xA822F).
esc224: the register params go after the stack ones (esc210/esc219 rule): declared
(pivot, size, data, anchor, colour) LTCG gave size=EDX; (data, anchor, colour, pivot, size)
gives the game's size=EAX, pivot=ECX, anchor in EDX (0x1C32C0 24 -> 2, callers unchanged).

0x1C1C50 / 0x1C4F40: SetupFontText with the draw callback 0x1C23E0 / 0x1C5500, then
textScale = 1 / size and m_2C = extra. text=EAX, colour=ECX, the rest on the stack (ret 0x14).
esc561: colour (ECX) is declared after anchor/pivot, as in SetupStyledText: the callers evaluate it
before the pivot/anchor addresses, which then reuse EAX (0x1C4750, 0x1C4850 MATCH).

`struct CFeUvRect { float u0, v0, u1, v1; CFeUvRect() {} };`
(q33x) the constructor puts the two tables below into LTCG's block of start-up objects

0xCF640 (text=EAX, scale=ECX, pos and style on the stack, caller-pop; `and esp,-16` frame): lays
the text out with SetupText at pos + scale * pivot, then draws it through the sprite's callback
with offset/scale/colour applied (colour clamped to 1).
0xCF640: text=EAX, scale=ECX, pos/style on the stack (caller-pop). esc224: the register params are
declared after the stack ones, the last-declared taking EAX: (text, scale, pos, style) gave text=EDX,
scale=ECX; (pos, style, text, scale) text=ECX, scale=EAX; (pos, style, scale, text) the game's
(0xCF640 121 -> 78, callers 0xCF510 110 -> 106, 0xCF820 196 -> 186).

# Matching notes: include/render/texrect.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CTexRect: a rectangle of a texture in texture coordinates, made from pixels (q8x, 2026-12-26). The names are ours.
The start-up code that fills one (0x2B4EA0 for 0x5723F8) builds both corners on the stack and copies them, so the type has a
constructor with two named corners: a plain CVec2[2] is filled in place.

(q16x) Two corners in texture coordinates (0x2B4910 for 0x572748, 0x2B4B70 for 0x572848).

(q16x) Two corners in pixels of a texture of `texture` pixels (the three of the framed panel, 0x5727F8, 0x5727E0, 0x572838).

A picture of `size` pixels at `pos` of a texture of `texture` pixels (0x2647B0 for 0x54F358). The sums are written per component:
CVec2's operator+ loads the operands of the second one in the other order (q22x).
__forceinline: in the whole-program link the start-up code called it, and this copy, which the game does not have, stood behind the
game's last function and moved every library in .text by 0xC0 to 0xD0 (q24x).

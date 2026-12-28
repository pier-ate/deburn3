# Matching notes: src/world/markerboard.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0019AAC0 CModelLight::SetColour

FUNCTION: 0x0019aac0
g10 80 -> MATCH: the centre and the lift are `__m128` locals read once before the corners (the game holds
them in XMM2 / XMM4 across the `-up` asm blocks; a CVec4 copy or a by-value helper parameter is loaded at
its use instead), each corner is `(up +- side) + pos + lift` with the offset as the add's destination, and
the centre is read again through `this` once, between corners 2 and 3 (`mov ecx,[ecx]; movaps xmm2,[ecx]`).
this=ECX is the body's own choice (the harness needs no pin).
Earlier: f10c centre-first corners 99 -> 80; esc387 / esc506 cross and pose re-read forms.
Draws the light's glow: a camera-facing-ish quad of 10 x 5 units around the light (centre lifted
by 11 on Y), textured with `material` and tinted with `colour`, as a four-vertex triangle strip
through the debug-draw state. `this` is a slot whose first field points to the light's pose.

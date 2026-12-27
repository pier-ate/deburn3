# Matching notes: src/render/render_024.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00048090 __declspec

FUNCTION: 0x00048090
The compiler unrolls the loop by four. Each CVec2 product is a named local copied out through an
integer register (core/vec2.h); the sum is accumulated into a copy of the translation by hand.
Matching notes: the first add must read `r.x + a.x`, the second `b.x + r.x`; with m first in
the parameter list the two reloads after the unrolled loop come out swapped.
esc545: `extern inline` (a COMDAT, clobber-all for callers, esc514): the game's callers 0xC7CF0 and 0xF9410 keep
their 0.0 constant in XMM0 and re-xor it after this call (0xC7ED7, 0xF9612), ours had kept it in XMM4 across the
call: FeArrowDraw 0xC7CF0 151 -> 114, DrawFeIconSprite 0xF9410 161 -> 119, this function still MATCHes.

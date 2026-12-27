# Matching notes: src/frontend/render/render_003.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000F29B0 DrawFeMenuText

h13b 198 -> MATCH: the shadow's offset is bound to a const reference and the ring offset `o` built before the draw binds
its texture (-64); the two black colours go through one inlined by-value setter (the game's register copy of w at 0xF2A03,
-28); the pulse's vertical offset is `-1.0f * 0.0f` in the source (a plain -0.0f folds into the 0.0f register, -30); a
separate colour local per branch instead of the shared `dc`; the products as CVec2 operators.
FUNCTION: 0x000f29b0 DrawFeMenuText
ctx = the text fields at +0x20 (font, text, 1/width, m_2C, textScale). Draws a drop shadow (3x the
text scale), a four-way black outline and the text; then, with m_2C (+0x2C) >= 0, the selection
effect: below 2 a horizontal smear fading with m_2C, from 2 on four vertical rings growing with m_2C.

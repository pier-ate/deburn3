# Matching notes: src/assets/assets_003.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

A row scaled by a factor, returned by value (n1x). Not CVec4 operator*(float): that returns a named vector, a value the register allocator colours,
and then the splats behind the bone loop come after the blend rows in its order.

## 0x00156AB0 CSkinData::Skin

FUNCTION: 0x00156ab0  (MATCH n1x 45 -> 0, plain C++: the products as by-value temporaries, all eight of them, and the old row first in every sum. One half alone: 109 / 167.
About 5,000 forms before that kept operator* and never left 45: i1c 45, h5p 61, f21a / f27a 109, w33c 285 -> 109 (TransformPoint is the header's inline assembler),
esc520 326 -> 285 (the bone loop's index is an unsigned char), esc439 353 -> 326 (out is the first stack parameter). Read off the register allocator's keys, ltcg-matching.md "n1x".)
Each point is moved by the weighted sum of two bone matrices; whatever weight is left over
goes to the identity (the point stays in model space).

`m.row[0].v = _mm_add_ps(m.row[0].v, ScaleRow(b.row[0].v, w));`
n1x

`m.row[0].v = _mm_add_ps(m.row[0].v, ScaleRow(base.row[0].v, rest));`
n1x

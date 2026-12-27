# Matching notes: src/cg1/render2d/movieplayer.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001C8870 TexProjection

FUNCTION: 0x001c8870  (MATCH, m10v 93 -> 0, 194 forms. In the order they were found: the two uses of -0.5f through two symbols (93 -> 85); the
distance read first and `t = tx * one` behind it, in both columns (`addss tx,[slot]`, the instruction count is then right); offset copied
into a CVec2 of its own in front of the scales, ty computed only for the second column (-> 27); each column's two scalars in named
locals whose address _mm_load1_ps takes, the scale first (-> 19); kx set before tx and `(sx * one)` in tx (-> 2, only the constant's
address left); one product read through volatile, with a plain read the constant goes into a register (15). Older notes: 93; m5c unchanged, ~55 forms: only both -0.5f factors read from the pool through volatile give 90;
the offsets read early 101-116 (the game loads offset.x and offset.y one after the other, and the first product goes into
sx's register, ours into offset.x's), 0.5f from the pool 103-109, the sums in helpers or equal arms 103-151. i2p 116 -> 93: all four scale / offset factors first, then one vector `c` for both columns
with the look axis' product moved out of it, as in the matched twin 0x40310: row 2 is loaded again for the second column, as in
the game. ~20,000 climbed forms (micro.py) end at 93. Left: the game reads offset.y right after offset.x (one more live register, so
-0.5 stays a memory operand twice) and adds the Dot result's slot into tx / ty. History: h14d (116 unchanged): 1,676 more forms, 115 at best. h10d 121 -> 116: tx before sy. h6d (121 unchanged): a climb over 2,700 forms of the texture-projection block, 123 at best. f43a (121 unchanged, 14 forms): the game also loads offset.y early (XMM5, right after offset.x) and adds the Dot slot into tx / ty (`addss xmm1,[esp+0xc]`), ours loads the slot; same code (121): `/ -2.0f` for both scales, `tx += Dot; 0.5f - tx`, Dot first in the sum, offset.x / offset.y or the y product read into locals early; worse: sy computed in the second block 138, `-0.5f / (1.0f / x)` 146, ty computed early 140, a CVec2 copy of offset 174, `invWindow * -0.5f` as a CVec2 186; w21c 121 (twin 0x40310 BuildTexProjMatrix uses CVec4 * float, this one the load1 form, so no shape to port): the game reads -0.5f from 0x3B16A4 as a memory operand twice (`mulss xmm0,[k]` for sx, later for sy) and 0.5f from 0x3B1684 once into XMM2; ours loads -0.5 once into a register. Tried: `g_k3B16A4` (extern const, defined in movieplayer.consts.nogl.cpp) and an incomplete-array read `g_k3B16A4a[0]`: same code (LTCG still loads once); also the game loads row2 ([ecx+0x20]) twice (xmm3, then xmm4 for c1 and the final Dot) where ours keeps it in XMM6; convention matches; SSE scheduling differs: the game keeps -0.5f as a memory operand and 0.5f in XMM2)

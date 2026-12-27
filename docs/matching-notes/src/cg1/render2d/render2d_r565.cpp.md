# Matching notes: src/cg1/render2d/render2d_r565.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render2d_r565: the game's source file of row 565 of config/xcu/header_profiles.csv. Part of render2d_006.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x001C57C0 FeCameraSetup

FUNCTION: 0x001c57c0
esc205/esc209: the divide is two CVec2 temporaries `CVec2(w,h) / CVec2(w,h)` (the second cvtsi2ss pair is
CSE'd into the divisor copy, `movaps xmm2,xmm0; divss xmm0,xmm2`); the declaration (out, anchor, colour,
pivot, size) gives the pos multiply's load order (commutative mulss operands follow declaration order, as at
0x1C7710).
Sets up the camera's backdrop sprite: pos = anchor - pivot * size, white-balanced inverse size from
the active viewport, draw callback 0x1C59A0.
esc263: a free function with the camera last, not CFeCamera::Setup: the game's callers set ESI (camera) up
before ECX/EDI (R9); CFeCamera::Setup is an inline forwarder in fecommon.h.

## 0x001C58A0 FeCameraSetupScaled

FUNCTION: 0x001c58a0
esc237: `out` is pinned to the stack with CONV_STACK_ASM, not CONV_STACK: CONV_STACK takes &out, so the
pointer-typed owner store `*(CFeCamera **)&out->m_30 = this` may alias `out` itself and the scheduler kept it
after the invSize.y copy (16); the dead-asm pin leaves `out` unaliased and the stores interleave as in the game.
Camera text backdrop: like Setup, but the sprite also keeps scale / size at +0x28 and a flag byte 1.
camera=ESI, size=ECX, scale=EDI, pivot=EBX, out/anchor/colour on the stack (ret 0xC); `and esp,-16` frame.
esc263: camera last (the callers set ESI first), as FeCameraSetup.

`D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);`
(b4x) d3d8ltcg's body expands here: shadow copy, then 0x34F9A0

A vector limited to (hx, hy). i5p: the assembler reads the two limits from their own parameter slots, so the same
1.0f is stored twice as in the game (MinF copies the limit to one more slot).
m5c: it also forms prod.y = a.y * b.y first: the game computes that product between the two limits (hx is set first,
so it is the last parameter) and the copy of src.

## 0x001C59A0 DrawFeCameraSprite

FUNCTION: 0x001c59a0 (m5c 119 -> MATCH: the product ratio * uvs[0] is a vector of its own, copied to a temporary in a block
before the sum (25; its y formed before the minimum), `corners` not aligned, col after the origin (18), the product's y
formed inside the minimum (4), hx last (2), equal arms on the pivot (0). History: l2s 122 -> 119: vsize.y stored after uvs[0]. The game's `corners` is not
16-aligned: it lies at 0x38 and shares its slot with the minimum's copy of invSize, and the product ratio * uvs[0] has
a slot of its own (0x50) because its y is alive across the minimum; 24 forms (product or its y before the minimum, also
through volatile reads, corners as a struct or in other scopes): 133-254. k3c 126 -> 122: the second origin first and `corners` 16-aligned give the game's frame 0x74 (either alone: 133 / 126). Left: ratio.y times uvs[0].y is computed before the minimum in the game. i5p 147 -> 126 (stack offsets masked 45 -> 17), ~3,000 climbed forms: MinXY, products by value, vsize member by member. Left:
the frame is 0x10 smaller, and the game sets the second origin before the minimum. i2d 147 unchanged, 45 forms of the minimum + a climb (152): no gain; the game stores 1.0f to two slots from one register. h15d 147, whole-program link 261 -> 149: the backdrop's corners in a struct and the minimum
through MinOne. Left: frame 0x64, the game 0x74 (its 16 bytes lie below the lowest temporary), so most rows are stack
slots; no gain from 40 more forms of the minimum (limits as floats, exposed, by reference, swapped). h13d 157 -> 142: the vector of ones is copied to a local in the minimum too, the origin and colour
pointer before ratio (~400 forms climbed). h6d 193 -> 157, a climb over 1,200 forms: the minimum against a CVec2 of ones with both
results in floats before the stores (the game has 1.0f in two slots), ratio and mn declared then assigned, `corners[0] + ratio *
mn`. Left: the frame and the slots of the minimum's temporaries. History: esc555 253 -> 193: a named `col` (&spr->colour) declared after the second origin
gives the game's EBX = &spr->colour, ctx=EDI, spr=ESI and vp spilled (register homes now agree; declared at the top
286, after mn/corners 193 too); left: frame 0x64 vs 0x74 and the ratio/mn interleave (mn after corners[0] 248,
uvs[1] before corners 243). esc451: 525 -> 253 by writing it in CVec2-operator form like the game (every
operator result goes through a named temp and an int-register copy: off = pivot * size, rect[0] = pos - off,
rect[1] = size + pos + off, ratio = size / invSize), `if (vp) {..} else g_2dBoundTexture = 0;` (the game puts
the null path last), uvs[0] as two scalar stores, no explicit Flush2D after Draw2DRects (SetTexelBias's own
check is the game's only one), the second origin declared before mn, and Vec2MinS (an assigned
`a = CVec2(v.x, v.y)` copy, which is the game's movss/int round trip into [esp+0x38]); instruction count now
272 vs 273. Left: frame 0x64 vs 0x74 (the game has 16 more bytes BELOW its lowest temp, so every slot is
+0x10, vp +8) and the register homes (game ctx=EDI, spr=ESI, &spr->colour=EBX, vp spilled to [esp+0x34];
ours ctx=ESI, spr=EBX, vp=EDI). Tried esc451: CONV_ALIGN16_OBJ at the top / in Vec2MinS /
`__declspec(align(16)) uvs` (all 253, none adds the 16 bytes); a by-value CVec2 param is C2719. Older: CVec4
rect (and esp, 525), CVec2[2] scalar rect, named locals)
Draws the front-end camera's viewport as a textured rectangle over the sprite's area (optionally on a flat
backdrop first), then restores the 2D library's texel bias and render state 0x8F.

`vsize.y = (float)vp->height;`
stored behind the first uv, as in the game (l2s)

`const CVec2 *uvsP = uvs;`
i5p: 132 -> 126

# Matching notes: src/frontend/widgets/widgets_001.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000B52A0 CFeBarSprite::Setup

0x1C7C90: four corners (EAX), one colour (ECX), an origin and the count.
m33x: declared under its real name (cg1/render2d/render2d_006.cpp); as `DrawFeSolidQuad` it was unresolved in the harness and in
the whole-program link alike (three pushes instead of ECX and two).

`void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);`
the game's order (esc100)

## 0x000B53F0 DrawFeBar

FUNCTION: 0x000b53f0 (matched m35x 11 -> 0, 6 builds: the dead read of side.y below. Older: m33x 127 -> 11, 30 builds + 32 pads: Draw2DStrip under its real name, ci before co. Left: the third quad's bottom y, game
`movaps xmm2,xmm0; addss xmm2,[side.y]`, ours loads side.y first (the last operand order of m16w / l2x). Same 11: `side + q[0]`, the end by
component or through a helper adding in order, q declared first, every number of symbols. Worse: plain sums for the x 20, no CONV_EXPOSE 51, side / mid built by a
constructor 261+. The notes below were made against wrong callees. m21w 33 unchanged, 35 builds on `ci` first (56): what puts the products right is the value SolidQuad gets: with co there 23, with cols[2] 34 (neither is the game's), so the vector
passed by address always ranks second; ci / cols / co in one struct 67, a copy for the call, both exposed, fill orders 56-68. m17w 33 unchanged, 12 builds on `ci` first (56): co exposed or its second copy taken from the first 56, ci / co in one struct or array 64-76; co takes XMM0 in every order.
m16w 33 unchanged, 39 builds on `ci` first (56): intrinsics or helpers for the two products 56-128, products in equal arms 87-239, the cols fill in equal arms 67-203. m14w 33 unchanged, 34 forms on `ci` before `co` (the game's order: its first product goes to cols[2..3]; 56 = the colour in XMM0, game
XMM1, plus the third quad): equal arms on colour, scale, inner or a stored colour 67-72, named products / `*=` / a Tint helper 56, a colour copy 224-294. m12w 33 unchanged, 10 forms: outer / q declared first, const references 33, equal arms on inner / outer 44, inner exposed 91. m10w 33 unchanged, 13 forms: ci before co (slots right, products turned) 56, with the factors turned round
77-104; the third quad's bottom right corner per component, `* one` on either term 87. l2x 37 -> 33: `mid` exposed too, and the third quad's x through SumInOrder (the game's order; alone 70). Left: that quad's bottom y (game `movaps xmm2,xmm0; addss xmm2,[side.y]`, ours loads side.y first); i4x 70 -> 37: `side` exposed. Left then: the game computes ci (inner, frame's first slot) before co; with that order in the source the slots are right but the products take other registers (60, about 600 forms: declaration order, helpers, fill order, pins), and the third quad's bottom y loads side.y first; h14w 81 -> 70: data->fadeFrac (or bar->size.x) read into a local before the product; either operand order with the local gives 70, without it 81; side written member by member 264; older: h11w 341 -> 81: two size vectors (`side`, `mid`), each quad is its top left corner, the bottom right one = corner + size, and the other two copied component by component from those; left: the game computes ci before co (inner in the frame's first slot; that order costs the product registers here: 107), `side.y + pos.y` in the first quad, and the third quad's sum loads mid.x, side.x, then adds pos.x; tried ~3000 combinations of statement order, helpers, sums; older: w50b 368 -> 341:each quad call's origin is a fresh by-reference CVec2(0, 0) temporary (ColouredQuad / SolidQuad: the game zeroes and stores one per call); now our frame is 0xAC vs 0xBC and the game computes fadeW / margin / h after both colour products and builds each quad as tl, tl + (margin, h) through CVec2 temporaries ([0x50] = (margin, h), copied to [0x28]; (fadeW, h) at [0x50] for quad 2; q[1] = (q0.x, br.y), q[2] = (br.x, q0.y)); tried w50b: `RectCorners(q, tl, size)` with `br = tl + size` (388, worse than the per-corner CVec2 stores), two named colour-product temporaries (362 before the origin fix, worse than the nested form); older: the game builds each corner pair through CVec2 temporaries in different order (about 130 lines differ); tried: one natural form)
Draws the bar as three quads: the outer colour fades into the centre colour over the outer
quarters, with a solid middle.

m33x: the centre colour first, as in the game (33 -> 11 with the real Draw2DStrip)

`float fadeFrac = data->fadeFrac;`
h14w: read into a local (81 -> 70)

m35x, needed for the match: a dead read, no code. side.y gets its symbol number here, below q[0].y's, so the third quad's bottom edge
`q[0].y + side.y` takes q[0].y first, as in the game (11 -> 0)

`CONV_EXPOSE(side);`
matching: its address escapes in the game (70 -> 37)

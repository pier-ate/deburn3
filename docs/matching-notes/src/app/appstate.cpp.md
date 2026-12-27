# Matching notes: src/app/appstate.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`SDebugVertex() {}`
dp1: puts the buffer into LTCG's block of start-up objects

## 0x00014170 DrawDebugString

FUNCTION: 0x00014170
Debug text: converts a UTF-8 string and draws it in g_graphicsManager.m_font (the arguments after the string are
forwarded: the caller at 0x14550 passes two pointers, a size of 20.0 and a position).
Whole-program link: 0 since m1l (AppCallback14470 calls it through DbgBar, so this function has no aligned entry; before, ours
padded the frame by 4 for DrawFontString).

(q27x) The texts of the debug menu. Its code is not in the retail game, so nothing reads them.

q30x: not const: the game has the three tables in .data.

esc667: the X product is stored into the endpoint first, then the endpoint is replaced by the nested
by-value sum that reads it (game: `movaps xmm5,xmm1; movaps xmm1,xmm7; addps xmm1,xmm5; addps xmm1,xmm0`).

## 0x000141D0 CText3D::Draw

FUNCTION: 0x000141d0 ?Draw@CText3D@@QAEXPAUCFont@@PBDPBUCMatrix@@MPBUCColourF@@@Z (esc667 MATCH 12 -> 0: DrawGlyphSegment's endpoint a is `line.a = X; line.a = Vec4Sum(Vec4Sum(cursor, line.a), ya)`: the destination holds the X product and is overwritten by ONE nested by-value sum that reads it; the same in two statements (`line.a = Vec4Sum(cursor, line.a); line.a = Vec4Sum(line.a, ya)`), with _mm_add_ps, through a local a, or esc666's `xa.v = a.v; a = cursor` move-out all stay 12; history: esc292: endpoint a with an X local (18), `line.a += xa; line.a += ya` (18), the sum written into the X local `xa = cursor + xa + ya` (18): the register choice for a's result stays xmm5; esc257: ddc's forms, *text re-read in every range test (no char copy) and endpoint b as one by-value sum cursor + x + y (Vec4Sum), 31 -> 18; left only endpoint a (game copies the cursor into xmm1 then adds x, y; ours adds into a copy in xmm5); a by-value sum for a too 40. Before: convention, prologue, glyph selection and segment loop match through the Y/X products; left: the game builds each endpoint as a copy of the cursor in a fresh register (movaps xmm1,xmm7; addps xmm1,X; addps xmm1,Y) and keeps xmm7, ours adds in place into the cursor register / xmm5 and the block is 6 bytes shorter; tried: nested _mm_add_ps, operand swap, Vec4Add, stepwise adds; CONV_STACK(font,text,view,colour) needed to keep the stack params)
Draws `text` as 3D line segments starting at `pos`, along the view matrix's right and up rows
(identity when view is null); the cursor advances along the right row by 1.3 * scale per
character. `font` is the debug font object and goes unused.

`CONV_STACK(font);`
unused; pins on the others made the callers' locals escape (h3s: 0x156D50, 0x156F20)

m1l: the call goes through a helper so that DrawDebugString does not get an aligned entry from 0x14470 (its link score 6 -> 0).

esc593: the game's `and esp,-16` frame of 0x14470 from a call-free forceinline helper, not a dead CVec4 in
the body (an __m128 holder in the whole program, esc591's 0x828F0 rule).

## 0x00014470 inline_depth

FUNCTION: 0x00014470 ?AppCallback14470@@YAXPBDMMM_N@Z (esc566 MATCH 7 -> 0 with a MATCH_VOLATILE self-store of X,
the only exact form; history: only the epilogue differed: the game reloads X at g_app+0x2600 and stores it back before `Y += 16`, and ours drops that self-store; tried: X*=1, X=X, X-=0, a copy local, (float)(double)X, member-wise CVec2 ref, a 2-float struct copy (score 28), a CVec2 ctor or operator+ assign (52-92, bigger frame); esc274: X += 0.0f / -0.0f, 0+X, X/=1, a 0 dx local, reference locals (all folded, 8), x/y locals read at the top (69: spilled), _mm_store_ss(&X, _mm_load_ss(&X)) (14: keeps the store but via a register address); suspect: a cursor struct/helper whose X write the optimiser can't see as a no-op, e.g. a clamp or a write through another type; best score 8; esc325: `_mm_store_ss(&X, _mm_set_ss(X))` keeps the self-store (7: the intrinsic store always takes its address in a register, `mov eax,&X; movss [eax]`, also through a view struct or g_app.pad2600), `X = _mm_set_ss(X).m128_f32[0]` keeps it via a stack round trip (8), _mm_load_ss + m128_f32 (15), a float* cursor with nx/ny locals (8, folded), int-pun copy (8); best score 7)
Debug text readout at (g_app+0x2600, +0x2604): the label, three numbers in a row and a bar
of up to ten '*' for the ratio of the last two. The cursor moves down 16 per call.

`#pragma inline_depth(1)`
esc593: only this statement, so AppDebugAlign16 expands (esc575)

The game's self-store of X: MATCH_VOLATILE is the only form found that keeps it with a direct address
(esc566; 25+ non-volatile forms in esc274/esc325 fold it or take the address in a register).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
(q33x: `= false` puts them into the block of the zeros written out, 0x4A1C70)

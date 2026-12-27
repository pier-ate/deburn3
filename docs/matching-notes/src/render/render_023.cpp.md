# Matching notes: src/render/render_023.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00045EE0 SetScreenBlurStates

One tap of the first pass: each corner of the safe rectangle r (left, top, right, bottom) is pulled
towards the centre c by s, then clamped back inside r (MaxF/MinF, the game's inline-asm helpers).
a, b, d, e are the caller's four corner locals, one set shared by all taps (f28a: a set per tap, as
locals here, costs four sets of stack homes and the game's frame layout).

## 0x000461C0 DrawScreenBlur

FUNCTION: 0x000461c0 (m13r: matches in the whole-program link too with inline_depth(0) on the last call; m12r 59 -> 0: `left` read right after `right`, and a block border between the safe area and the alpha conversion; the border elsewhere in the head 16-280; before that: m9r, 13 forms:`left` read right after `right` is the likelier source although it scores 128: all 893 instructions, registers and slots are then the game's, only stores and loads of the taps stand 1-6 rows off, first `mov [esp+0x88],eax` (b.x) at 0x4640B; read back through volatile behind it 42-44 (one instruction too many); m4b unchanged, 34 forms: `left` read right after `right` gives the game's registers and slots but another schedule, 128;m1b unchanged: the volatile read-back in the call of one tap or of all four 151-966, before c 44. l1b:59 holds; `left` read early and read back through a volatile read 42 (one instruction too many: no match, not kept), the edges as CVec2 pairs, a struct or an array 161-196. h9b 128 -> 59: `left` read after the screen size (the clamps written one per line change nothing), which gives the game's schedule in all four taps. Left: the game reads it right after `right` and stores it, then reloads it into XMM6 (that place scores 128), and with it XMM5 / XMM6 and the spill slots 0xa0..0xb4. ~1,300 climber builds: a rectangle struct, CVec2 pairs or an array for the four edges 105, products through helpers, other pow forms, no better. f29a 128 holds (docs/research/batches/f29a.md; specs build/agent_f29a/bl1.py, bl2.py): the rows are the same in the w41 whole-program link, so the order is not a harness artifact (the link scores 233 because it expands D3DResource_Release inline at the end, 23 instructions, where the game and the harness call it). Reading of the rows: in tap 1 the copy-out store of the SECOND corner (`mov [esp+0x88],eax` = b.x) sits after the third corner's first product in the game, as a.x does after the second corner's, ours emits it right after the block of home spills at +0x202..+0x220; in taps 2-4 the s.x load (XMM5) and the corner copy-out stores trade places with the next corner's first temporary by 1-3 rows, in both directions. Same code (128): the two pows through float locals in a block, a `BlurScaleStep(CVec2 &s)` helper, a..e declared before `v`, in reverse or one per line with s before c, the safe rectangle passed as `const float &`, `s * (c - corner)`. Worse: the clamp stores as four x then four y (321), `c - BlurSub(c, corner) * s` (1243), a constructor-return product helper (1270). f28a 737 -> 128, the frame is the game's: (1) ONE set of corner locals `CVec2 a, b, d, e` for all four taps, declared in this function and handed to the tap helper by reference (737/720 -> 128): with a set per tap (the helper's own locals, four inlined copies) VC keeps four sets of homes, and the stack packer then has no room to put the fourth tap's temporaries into the dead c / s slots as the game does ([esp+0x40/0x44/0x38] from +0x653 on); s and c then sort with the CVec2 temporaries below the constant arrays. The form of c / s never mattered (same code: inlined-helper locals, per-tap copies, `CVec2 &s` with the pow inside a helper, CVec2(sx, sy) temporaries, block scopes, a..e in blocks or named per tap). (2) the screen size as a CVec2 (`CVec2 size((float)w, (float)h); c.x *= size.x;`): the game converts both first and multiplies p[4] / p[5] in place (737 -> 720; float locals, ints, `c.x = c.x * w`, the product in c's constructor: no change or worse). Left 128: scheduling only (893 instructions, every slot equal): the integer home stores of a / b (`mov [esp+0x88],eax` 6 rows later in the game), the s.x reload after the pow calls (the game loads it after the first temporary copy starts) and the same two shifts in taps 2-4. Same code (128): `a = c - (c - CVec2(l, t)) * s` through CVec2::operator-, corner CVec2 locals, a..e declared in reverse, the tap written out four times; worse: a `CVec2 q[4]` array (471), two shared locals reused for d / e (1217), each corner clamped before the next is built (1417). f25a 751 -> 737: `powf(s.x, -1.25f)`, math.h's inline powf called directly as in 0x474D0 (f24a 889 -> 751 with the float `pow` overload: the s.y `fstp` after the reloads); left: stack slots only, same 893 instructions. Slot tables (tools/slotrefs.py, build/agent_f25a/g461.slots / o461.slots): the game packs s ([esp+0x38/0x3C]) and c (0x40/0x44) among the CVec2 temporaries BELOW the three 16-aligned shader-constant arrays, sorted by reference count per CVec2 pair (181, 130, 52, 58, s 44, c 44, 38); ours sorts s (0x78/0x7C) and c (0xB0/0xB4) with the float scalars above the arrays and has five temporary pairs where the game has four plus one single. Tried, all 737: constant arrays assigned element by element, s declared before c, the four vertices written field by field; CVec2 cannot be passed by value (C2719, aligned type). w32a 1329 -> 889, insn count = the game's 893:the four corner CVec2 results are declared first and ASSIGNED (`CVec2 a, b, d, e; a = BlurSub(...)`), not initialised: the game copies each result through integer registers (the same rule as CMatrix products assigned to declared locals, 0x303D0); left: 532 stack-slot rows only (the game's CVec2 temporaries sit at [esp+0x30/0x34/0x48/0x4C], ours [esp+0x20/0x24/0x30/0x34]; s/left/top copies at 0x38..0x44 vs ours 0x78..0xB4), 84 moved; 0x474D0's SetBlurTap with the same assignment form: unchanged 398; w5b 1556 -> 1329: the clamped corner values are stored one by one straight into the vertex (`v[k].t[i][0] = MaxF(a.x, l)`), not written back into the CVec2 temporaries and copied through integer registers; the game still has ~96 more copies in the early taps (left/s kept in xmm6/xmm7/xmm4 there); esc495 1702 -> 1556: behaviour fix, the source surface is the back buffer (D3DDevice_GetBackBuffer2(0): device +0x1A14 with no null test, 0x47459), not GetRenderTarget2 (+0x1A04, null-tested); its AddRef keeps the count in EDI (`mov edi,[esi]; inc edi; mov [esi],edi`), so EDI is written and p now arrives in EAX copied to EDI (conv SAME, frame 0x184 = the game's); hw/hh computed first (the game's prologue order up to +0x53); c built as `c(p[4], p[5]); c.x *= w; c.y *= h` (1559 -> 1556); left: the first tap's operator scheduling (the game computes both components of `c - (l,t)` before `* s`, ours interleaves x/y) and the clamp/store order (621 moved); tried: `*(CVec2 *)&p[4] * CVec2(w, h)` and s as a CVec2 copy (1691); esc475 3015 -> ~1700: rewritten as 0x474D0's form (four unrolled CVec2 taps, BlurSub outer subtraction, 16-aligned stack constant arrays, safe rect as scalars in the game's order, hw/hh ints computed up front, c from re-read widths); left: p arrives in EDI directly here (game EAX copied to EDI, push esi/edi at entry), frame 0x178 vs 0x184, clamp/store scheduling (592 moved); tried: Mvp_BlurSafeRect array (1697, same))
First speed-blur pass (EntityMgr_Prepare 0x1AE68E, params = the view's blur block in EAX): the
current render target (the back buffer after the view composite) -> the half-size target
gm+0x8A8 (no depth), SetScreenBlurStates, PS gm+0x474 (average of the four taps; lerps by
c0.a/c1.a/c2.a = 1/2, 0.66, 3/4). Taps: the scale, then pow(s, -1.25) three times; each zoomed
rectangle is clamped to the safe area (MaxF/MinF, the game's inline-asm helpers).
The game builds every tap through CVec2 temporaries copied via integer registers.

`BLOCK_BORDER(safeArea);`
only form found that keeps the tap arithmetic from moving up (m12r)

`CVec2 a, b, d, e;`
the four corners, ONE set for all four taps (f28a)

the back buffer (device +0x1A14, no null test: 0x47453), not GetRenderTarget2's +0x1A04 (esc495)

`#pragma inline_depth(0)`
the game calls the library's function here; the whole-program link would expand it (m13r)

`s.x = powf(s.x, k);`
math.h's inline powf (f25a); k stays a double (fld qword)

## 0x000474D0 DrawScreenBlur2

FUNCTION: 0x000474d0
What the match needed (f25a, docs/research/batches/f25a.md): math.h's inline `powf` called directly with a
double k (`double k = powf(-1.1f, 3.0f)`: k's `fstp qword` lands after _ftol2, each tap's s.y `fstp` after
the reloads; the float `pow` overload is one inline level more and differs), the four vertices written
field by field with the y expression in place (x is stored before y's unsigned-conversion branch), and c
declared before s with `c.x *= hw` after both. Corner results are CVec2 locals built by BlurSub (esc475).
Second speed-blur pass (EntityMgr_Prepare 0x1AE693, params = the view's blur block in EDI): the
half-size target gm+0x8A8 -> the back buffer, SRCALPHA / INVSRCALPHA, PS gm+0x478. Taps: pow(s, K)
four times with K = pow(-1.1, 3) = -1.331, unclamped, over the 320x240 texel rectangle.

the safe rectangle, each corner written field by field: x is stored before the y expression's
unsigned conversion branch (0x47E9x, 0x47F17), which named left/top/right/bottom locals sink (f25a)

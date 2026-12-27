# Matching notes: src/hud/letterbox.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000509B0 CLetterboxWidget::Init

matching (esc580, MATCH_VOLATILE exception): the game computes the prompt pool up front and keeps it in
the push-ecx stack slot across the four Allocs; every plain form (local at the top/after m_progress, a
`const int &` helper, short pool, permuter 600 s) re-computes `lea eax,[ebx+2]` at the call instead.

## 0x00050A70 CLetterboxWidget::Rebuild

k3c (6 -> MATCH, 60 forms): the bars' black is one named local of the else arm, filled through a reference (a function-scope one
26, a returned temporary 10), and the top line's centre and the bottom line's outer colour are one variable whose block also holds
the prompt: a variable never shares a slot with one of an enclosing block, so `clear` goes to the other slot.
j1p (23 -> 6, about 450 forms): `clear` read by both arms (its MakeColour copy is gone), one `white` for both mode 3 bars, and the
real SetPromptText in the harness (its stand-in pinned the colour pointer). Every instruction agrees now; left: `clear` in the
bars' slot +0x40, the game's in the other colour slot +0x50 (scopes, names, declaration order, one variable per slot: no change).
FUNCTION: 0x00050a70
History of older drafts (h16d 27 -> 23 with g_graphicsManager.m_font escaping in the harness (the link had 22). The game has two 16-byte
colour slots after the bars: +0x50 = the first line's outer, the second line's centre and the prompt's colour; +0x40 = the bars'
black, the first line's centre and the second line's outer. One function-scope `tint` for the first set gives the game's code and
frame with the two slots exchanged (59); a second one used by the bars too puts every slot right but reorders the bars (103).
h10d 43 -> 27:the edge lines' y adds the size first. h7d 102 -> 43:the bars and the prompt are one inlined setter taking its colour as a
MakeColour(..) temporary; each edge line has its own outer / centre pair. Left: only the clear colour, one variable at +0x50 read by
both arms in the game; reading `clear` in the last arm gives the game's instructions but moves it to +0x40 / +0x60 (~2,500 forms).
w51r 102 unchanged: the bars through a `static __forceinline SetBlackBar(bar, at, size)` helper (colour a local of each expansion) or through a by-value `Rgba(r,g,b,a)` helper both give 278 = 278 insns (the bottom bar's w/x/y/z re-stores appear, the game's 4 missing rows) but score 210: the first bar's pos/size/colour/draw is then emitted as one block in source order (the game's top block interleaves the colour stores after the position stores and loads 1.0 into XMM1 before the first product), 64 stack-slot rows (the colour slots no longer share 0x40/0x50), so the named shared `col` stays; w51m 217 -> 102 (278 insns = 278): (1) the prompt arm is `CVec2 promptSize(1,1); prompt->pos = s_promptPos - promptSize * CVec2(0,0); prompt->size = promptSize;` like the bar arms (1 * 0 folds to the constant but the product's result temp [esp+0x20] stays: the game's `mov [0x38],xmm0 / mov eax,[0x38] / mov [0x20],eax / subss`; w49ab's plain `- CVec2(0,0)` folded the whole subtraction) 217 -> 164; (2) first line block stores black x,y,z,w, then col, and declares `pivot` last (the game's store order) 164 -> 155; (3) the second line block uses the two function-scope colours in swapped roles (`col` = the outer black, `black` = the blue-white centre: the game's slots there are black at 0x40, centre at 0x50, the reverse of block 1; slots follow the variable, not the role) 155 -> 102. Left: the game re-stores the bottom bar's colour (w at +0x1CD, x/y/z after the bottom product: a block-local copy at the same slot; `CVec4 col2` in the arm 198-236, duplicate col stores 114-128, a block per bar 248 are all worse), the 1.0 constant loaded into XMM1 before the first product (ours after), scheduling of the stores. w49ab 217 re-measured (265 insns vs 278): the final `prompt->pos = s_promptPos - CVec2(0, 0)` was folded to a plain copy by ours; the arms before it keep their `size * CVec2(0,0)` mulss (x*0 is not folded). w23d 348 -> 217: (1) harness: CFeBarSprite::Setup conv was DIFF because the harness _ftol2 was a /GL naked stand-in that keeps ECX, so Setup's `this` went to ECX; the game's _ftol2 clobbers it and Setup takes this=ESI, outer=EDI, ret 0x14 (the real body's frac stays on the stack too): letterbox.ftol2.nogl.cpp (the hud/scorelist body) + HUD_OWN_FTOL2 in the standins file -> conv SAME, 348 -> 303; (2) the glow-line anchors are CVec2 temporaries copied out (`anchor = CVec2(s_topPos.x, s_topPos.y + s_topSize.y)`: the game stores x, y into a temp and copies through eax/ecx) 303 -> 252; (3) slot sharing: one `col` CVec4 for the bars' black and the lines' centre colour (game slot 0x40), one `black` CVec4 for the lines' outer colour and the prompt's transparent colour (slot 0x50): frame 0x64 -> 0x54, 252 -> 217. Left: the game keeps zero/1.0 in XMM1/XMM2 from the entry (ours reloads), the store order of the centre/outer/pivot floats before each Setup call, the prompt arm's `s_promptPos - CVec2(0,0)` (ours folds x - 0, the game keeps both subss through a CVec2 temp copy; a named `CVec2 origin` did not stop the fold). Older notes: constants 0.0/1.0 hoisted to the function entry instead of loaded per branch; stack layout of the colour/pivot locals; tried: separate pivot per branch, per-call colour locals, w-first black colour; esc441 422 -> 348: each mode-3 SetImage call in its own block with its own white/pivot (the game re-stores both before the second call), white stored x..w one by one, g_feTexture464658 escaped in the driver (the game re-reads it after the leaf SetImage). Left: the else arm's zero/1.0 loads (ours hoists them to the entry) and the frame (0x64 vs 0x54); CFeBarSprite::Setup is conv DIFF here (frac in XMM0, ret 0x10; game frac on the stack, ret 0x14): a driver site with a variable frac did not move it, CONV_STACK(frac) in gradientbar.cpp is untested)

## 0x00050F60 CLetterboxWidget::UpdateTransition

FUNCTION: 0x00050f60  (m8h 17 -> MATCH: `float k = t * one` (one = a local 1.0f) after the fade, k for t in every use behind it: the value gets a
number of its own, which puts it in XMM3. The history: m3c 17 unchanged, 26 forms (conditions on t in equal arms 17-117, copies of t 17-24). m2c 17 unchanged: `k = fadeIn ? 1.0f - t : t` 12, with a volatile dead store of t 22-30. h15d 55 -> 17: one vector `at` updated in place for both bars, the two line positions through an inlined
LineAt helper (`addss y,[size]`; written out, the operands cross), bottomMove.y loaded before x and then scaled, the prompt read
into a local for the position store. Left: only t in XMM4 and at.x / bottomMove.y in XMM3, the game's the other way round (~2,900
more forms climbed; `float k = fadeIn ? 1.0f - t : t` puts them right (12) but drops the game's store of t at 0x50FE2). h13d 61 -> 55: the shift through an inlined helper, both line positions as named vectors. h10d 79 -> 61: `t * 0.0f` written at each use, the top line's x read before the bar's store,
the prompt's position stored before its alpha. h8d 82 -> 79: the top bar's shift in two floats, colour set one component at a time;
about 570 forms climbed, none lower. h5h 132 -> 82: the prompt's position is one vector updated in place (pos += move; pos -= size) and
bottomMove.y is loaded, then scaled. Left: one shared `at` for the three positions gives every slot of the game
(+0x18 for it, +0x20 for the temporaries) but 90-93; the top bar's two subtractions finish before either store, with the shift in a
copy of slide. No gain (~450 forms): CVec2 * t products (212+), helpers with float parameters, all orders of at / slide / drop.
Older: register allocation; the game keeps fadeIn in EBX and spills the view pointer, here the view takes EBX and fadeIn is reloaded; tried: scalar vs CVec2-temporary maths, local copy of fadeIn, lazy view; esc428 261 -> 251: m_prompt read at every use (the game reloads [edi+0x34] for the colour store), pos stored after the colour is built; pool declared before view: no change; esc441: 231 with g_feTexture464658 escaped in the driver; esc520 231 -> 132: the bar positions as in-place `pos = s_xPos; pos -= / += move` (fadeIn now in EBX, view spilled, as the game); left: the game computes slide before topSize.y*t and finishes both top components before storing (named topAt = top - move: 165; CVec2(0,h)*t: 190))

`float k = t * one;`
matching: a new value for the compiler's register order; no instruction comes out (m8h)

# Matching notes: src/render/eatrax.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

## 0x0002DE40 InitEATraxSprite

matching (i3b): the wrapper's two reference parameters are counted among DrawEATrax's symbols (see its note).

## 0x0002DF00 DrawEATrax

FUNCTION: 0x0002df00  (i3b 13 -> MATCH: every spr->size.x / .y read through the by-value Get() (i2p's find), which gives the operand roles of `end + endWidth` (13 -> 6); then the logo's x product, which loads kLogoSizeX first in the game: only a product through operator*(CVec2, CVec2) can turn round, and which of them does depends on the number of symbols (locals, inline parameters) of the function modulo 8. The logo size as a CVec2 product plus AddVec2 at the two far corners gives the right number; the same product with N dead int locals matches at N = 2, 4 or 3 depending on its form. Older notes: h16b 51 -> 13: one `size` for the logo and the text (they share a slot in the game), the text position in one expression, the SetPalette stand-in opaque. Left: the operand roles of `end + endWidth` (0x2E26D) and kLogoSizeX loaded before size.x (0x2E403); ~45 forms and 285 mutations all 13. h14b 455 -> 51 (~1,200 climber builds): vectors declared, then assigned from CVec2(..), and scaled in place (`r = r * discScale`: the game's stack temporaries); x and the segment width stepped before the vertex that uses them; one scale per text line; the disc's middle y and y radius named right before their vertex, so its two y sums are computed again as in the game (181 -> 51, and the XMM4-XMM7 roles agree); older: w60c 500 unchanged: kTexV0 / kTexV1 copied into locals (`float texV1 = kTexV1;` after centre, `float texV0 = kTexV0;` before the bar test, either or both) 498-500, same XMM numbering (the game loads kTexV1 right after the first centre product and kTexV0 between the barWidth comiss and its jbe; ours loads both before the first compare whatever the declaration point); the game's disc / logo arms use the literals 0.984375 / 0.015625 from the pool ([0x3865F0] / [0x38845C]), as the draft; w53b 609 -> 500 (insns 465 of 487): the game's `mov ecx,esi; movss [ecx],..; movss [ecx+4],..` pointer copy IS reproduced: SetV takes the cursor by reference and writes through a named local, `CVec2 *v = cursor++; v->x = x; v->y = y;` (a by-pointer SetV(corner++, ..) or CVec2::Set stores straight through the cursor register; the named copy keeps its own register, the cursor add sinks past the stores) 609 -> 523; the segment length is a phi of capWidth and barWidth: `float segWidth = capWidth; if (barWidth > capWidth) {cap} else {segWidth = barWidth;}` (the game's cap arm ends with `jmp`, the else arm is `movaps xmm3,xmm0`) 523 -> 500; tried (worse): segWidth = barWidth before the test 512, if/else assigning in both arms 524, placement new in SetV (null tests) 661, an out-of-module SetV body (not expanded, custom convention) 715, `CVec2(kBarLeft, 0.5f) * spr->size` 506; left: xmm numbering (game 0 in xmm7, kTexV1 xmm6, kTexV0 loaded after the first compare into xmm5; ours 0 in xmm5, kTexV0 early in xmm7), the cap arm's store order; older: w49a 683 -> 609 (insns 451 of 487): `if (slide <= 0.0f) return;` (the game's `comiss 0,slide; jae` epilogue jump; the nested `if (slide > 0)` gave `comiss slide,0; jbe`) 683 -> 680; the end-cap arm is four SetV(corner++/uv++) calls like the bar arm (the game adds 8 to the pointer between the two corner stores) 680 -> 648; the disc arm writes `*corner++ = ..` (CVec2 copy through the slot, as the game) with SetV(uv++, ..) for the UVs 648 -> 625; the logo arm `*corner++ = ..` + `uv[i].Set(..)` 625 -> 609 (skeleton diff 257 -> 176). Left: the 36 missing instructions are the game's `mov ecx,esi; movss [ecx],..; movss [ecx+4],..` pointer copy at every SetV (one per call, 12 sites + the uv stores): tried `CVec2::Set` (identical code), a non-inline / __fastcall / `inline __fastcall` SetV (not inlined or no copy), -inlT56 in the driver (no change): the copy is not reproduced by any inline form tried; plus the xmm assignment (the game keeps 0 in xmm7, kTexV1 in xmm6, bar scale xmm5 then kTexV0 loaded after the compare; ours 0 in xmm5, kTexV0 early in xmm7)); rectangle stores go through a copied pointer (`mov ecx,esi`) in the game
The panel's draw callback. `slide` runs from 0 to kSlideMax: first a disc pops out (overshooting),
then the bar grows to the right with an end cap, the logo pops in, and the text fades in last.

(q37x) The game reads the file's eight texture coordinates (0x003865E0-0x00386608) by name. Here every pair of them can be read by name, but no
larger set that was tried (33 of 219; all eight: 103), so they stay numbers for now.

## 0x0002EB50 CB3EATraxDisplay::Render

(esc230) hud/hudwidget.h's CHudView::Render is a __forceinline view of CSpriteView::Render now; the MVP
forwarder that was here is gone.

(q33x: from game/gameobj.cpp.) The display and the memory it is built in.

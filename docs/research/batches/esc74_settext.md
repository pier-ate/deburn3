esc74_settext: CFeSprite::SetText 0xF68E0 parameter reorder -- REVERTED

Decision: the reorder was reverted completely (swapargs --order 2 3 4 5 6 7 8 0 1 from my intermediate
(pivot, text, pos, ...) order; afterwards `git diff --stat -- include src harness` is empty, i.e. every
file the reorder touched is byte-for-byte HEAD again, with the old declaration
(pos, colour, colour2, height, scale, flags, maxWidth, pivot, text)).
Why: the reorder gains nothing. The real 0xF68E0 body (render_004.cpp) gets the same wrong convention
in every declaration order (text on the stack, pos=EAX, pivot=ECX), in the harness AND in the final link,
so its final-link callers keep differing; in the harness the best reorder variant still lost 0x51970.

Table (va | size | result | attempts | note)
0x4F630 | - | MATCH under reorder variant B; MATCH after revert | 5 | see causes
0x51970 | - | NONMATCHING under every reorder variant; MATCH again by revert | 4 | caller arg scheduling
0x520D0 | - | MATCH under variant B; revert keeps MATCH | 1 |
0x59BD0 | - | MATCH under variant B; revert keeps MATCH | 1 |
0xC9370 | - | MATCH under variant B; revert keeps MATCH | 1 |
0xF68E0 | - | NONMATCHING (unchanged) | 12 | text never gets a register in our body

Causes of the 5 losses (the coordinator's (text, pivot, pos, ...) order):
- The HUD harness stand-in (harness/hud/hud_standins.h CHudSprite::SetText, plain body) took pos=EAX,
  pivot=ECX and pushed text: every HUD caller then built its args differently (looked like a frame/slot
  problem, but it was the callee convention). Fix A: `const CVec2 *volatile pos, CVec4 *volatile colour,
  *volatile colour2` in the stand-in (esc52 trick) -> text and pivot are the register params, but
  text=ECX, pivot=EAX (swapped). Fix B: declaration (pivot, text, pos, ...) (R3: the callee-saved homes
  follow reverse declaration order and the incoming scratch register pairs with the home) -> text=EAX,
  pivot=ECX: 0x4F630, 0x520D0, 0x59BD0, 0xC9370 MATCH.
  Tried and failed: pivot as a shift count in the stand-in (`g_x = (int)text << (int)pivot`: frame grows,
  all args move); CONV_STACK(pos) instead of volatile (0x4F630 differs); no volatile (0x4F630/0x59BD0 differ).
- 0x51970 CLapWidget::Refresh: with B its first SetText call schedules the Lerp-result copy and the
  `this` load differently (this in EDX instead of ECX, pos in ECX instead of EDX). The old order (register
  params LAST, so evaluated first by MSVC's right-to-left argument order) matched; variants tried with B:
  sprite pointer in a local first (37 lines), height in a local (18), colour outside the block (29); base 18.

0xF68E0 (real body) convention research (render_004 harness, tools/variants.py; all NONMATCHING):
- every order: `mov esi,eax` holds pos (or pivot), text is a stack param; ret 0x20 or 0x24.
- CONV_STACK(pos): pivot=EAX, text +0xC, pos +0x10, ret 0x24.
- CONV_STACK on pos/colour/colour2/flags: same (ret 0x24). Without t->text store: text still on stack.
- volatile pos/colour/colour2 (diagnostic only), without CONV_STACK_THIS, without any pins: text still on stack.
- the only form that gave text a register: storing `t->text = text` BEFORE MeasureFeText (text=EAX,
  plus ECX/EDX params, ret 0x20) -- not the game's order (the game stores text after the call).
- caller form in the driver (text from a global buffer instead of a HarnessEntry param): no change.
So in our body LTCG treats text as ineligible (R2: its only uses are the argument to MeasureFeText and
one store after the call), while the game's body has text eligible and pos ineligible. Unresolved; the
HUD stand-in with the same shape DOES get text in a register, so the difference is in the body
(MeasureFeText 0xF67B0 is itself NONMATCHING and is the next suspect: its register usage/convention as seen
from SetText).

Final link (build/finallink_esc74, made WITH the (pivot, text, ...) reorder variant B, before the revert):
  identical / masked-equal / differs = 921 / 1385 / 1909; harness-MATCH-differs 308
  (esc73: 921 / 1378 / 1916; 317). The gains are not from SetText: per function (finalclass esc73 vs esc74)
  the 0x6E220/0x6E680/0x6E6D0/0x6EE90/0x6F900/0xB50C0 group came from p590_fe's 0x75DB0, and the 4 HUD
  callers only left the MATCH-differs list because progress.json marked them harness-lost. finaldiff --show:
  0xF68E0 still `mov eax,[ebp+0xc]` (text on the stack), 0x4F630 still differs at the SetText call.
  0x1B2EF0 IntToWStr is a new MATCH-differs entry (other batch).
  No final link was rebuilt after the revert: the tree is HEAD for every SetText file.

Rules (new):
- (esc74) Where register params sit in the declaration changes the CALLERS' code: MSVC evaluates arguments
  right to left, so register params declared last are evaluated first; moving them to the front changed the
  argument scheduling of CLapWidget::Refresh 0x51970 (this/pos registers) while 4 other callers kept matching.
  Before an R9-style reorder, check every harness caller, not only the callee's entry.
- (esc74) A reorder that does not fix the callee's own convention gains nothing in the final link: check the
  callee's entry first (tryfn <callee>), then reorder.

Verification after the revert: full `python tools/progress.py --jobs 4` (2620 matched / 4247 attempted) and
`python build/pfcompare.py build/p593_before.json`: the only status change is 0x1B2EF0 string_001 differs -> MATCH
(other batch). No MATCH lost; the 5 functions are MATCH again. Note: pfcompare.py compares `s == "match"` while
progress.json stores "MATCH", so its matched/LOST/GAINED lines always read 0; the "status" lines are the real compare.

Merge items: build/pfcompare.py: compare statuses case-insensitively (it prints `matched 0 -> 0`).
Symbols: none.

Files changed (final state):
docs/research/final-link.md
docs/RULES.md
(The reorder's 39 files and my harness edits are all reverted: `git diff --stat -- include src harness` is
empty. Scratch: build/agent_esc74/, build/finallink_esc74/.)

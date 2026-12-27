# Matching notes: src/frontend/widgets/vselect.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

## 0x000F1320 CB3VSelectComponent::MoveBar

FUNCTION: 0x000f1320 ?MoveBar@CB3VSelectComponent@@QAEXM@Z
esc373 (84 -> MATCH): the driver now links the real SetupBar 0xFB810 (render/barsprite include, as the AB588/AB4C8
drivers do; the stand-in had anchor/pivot in ECX/EDX, swapped); body: `half = 0` declared after `base` (zero in
XMM5 from the top), `width = diff + 640` named early, `x = diff * -0.5f` before the centred test, `if` (not
ternary) for half, pivot constructed after the test (0.5 loaded late, pivot.x stored last).

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push

## 0x000F1DB0 CB3VSelectComponent::Release

FUNCTION: 0x000f1db0
j1x MATCH (53 -> 0): the loop stops at the first item without a sprite; the game's `je 0xf1e99` leaves the loop, which
the diff hides because it masks branch targets. With two exits the counter counts up in its slot as in the game.
Earlier drafts skipped the item instead (~2,000 loop / free forms). h18w: m_active cleared before the layer sums;
esc539: the bar sprite is freed without a null test (behaviour, 0xF1EE8).
Slot 1: free the item sprites (two rows of nine), the bar sprites and the root node.

`C558Data &d = *(C558Data *)m_data;`
esc618: the through-`this` form of Setup is neutral here (78)

`m_active = false;`
h18w: right after the layer, as in 0xF0910 (78 -> 67)

esc539: no null test here (0xF1EE8 frees d.bar unconditionally).

## 0x000F1FC0 CB3VSelectComponent::SetFlags

The game expands CGt2dFrame::AddChild 0x1C1530 inside Setup 0xF0EA0 (free-list pop at 0xF0F65-0xF0F96, then
the pos/size/colour stores); the out-of-line copy is render2d/sprites's. The harness never inlines the real body
(esc363: real body as a call, 297; -inlT56 changes nothing here), so Setup expands this TU-local copy.

`block++;`
esc613: pos block-relative, then the advance (esc612 form)

## 0x000F0EA0 CB3VSelectComponent::Setup

FUNCTION: 0x000f0ea0 ?Setup@CB3VSelectComponent@@QAE_NMMMMPAUCFeListPos@@PAUCMenuItem@@_NM2@Z (f38s 16 -> MATCH:
`m_active = true; m_0B = false;` are the first two statements, above the layer locals; in the game the two byte
stores precede the l3 / textLayer spills and `xor ebx,ebx` sits before the 0.4f store. History: esc618 50 -> 39: BEHAVIOUR FIX: the game frees a stale title also when the item
is highlighted (`mov eax,[edi]` before the highlight `je`; highlighted + title -> `jne` into the free path), so the
title is read into `old` before the test and the arms are `hl && !old` -> Alloc, else `old` -> free (50 -> 40 for
the early load, -> 39 for the arms; nested if/else with the free in both arms: 102, two inline copies). Left: the
prologue pushes (game push ebx/xor ebx before the width load, push ebp/edi before the l3/textLayer spills).
esc613: 110 -> 101 with FrameAddChild in the esc612 form (block-relative pos,
`block++; n = block`, parent, size/colour through CVec2*/CVec4*), -> 60 with d.list->count in both the d.y sum and
the loop condition (the param form alone in either: 94 / 182). Left: the game returns true (`mov al,1`, the header
declares void: changing it touches ~10 stand-ins), which reorders the tail stores and the prologue pushes;
esc556: 291 -> 110: AddChild expanded (FrameAddChild above: 173; its `&kids`
pointer and `if (!block) block = 0;` 158), the root stores through `r = d.root` read back (the game keeps both the
inline's stores and these: 128), layer locals in the game's order l2, l3, textLayer (110). Left: the game pushes
EBX/EBP/EDI interleaved with the first stores (ours later), stores the inline's pos.x/pos.y off the block
([eax+8] before `add eax,8`) and the parent before size/colour (ours after: block-relative pos stores 134), and
reads d.list back for list->count where ours uses the param (d.list->count: 199). Older: draft from the
disassembly (mvploop10), harness-visible p552)
Lays out the menu: a root node under g_feTextureId, a label sprite per item (layer+2), a title sprite for
highlighted items (layer+3; a stale one is freed), each drawn by RefreshItem, then the bar (layer+1).
this=ESI, flag=CL, eight arguments on the stack (ret 0x20); returns true (AL) in the game.

esc618: the data block is reached through `this` at every use (as members of the component would be), not
through a `C558Data &d` local (that local is a second base pointer to the same object: 39 -> 16).

f38s: the widget is switched on before the layer numbers are read (the game's byte stores come before the
l3 / textLayer spills; after `d.m_C0 = width` the spills came first, 16)

`CFeSpriteDef *old = title;`
esc618: loaded before the highlight test (the game's mov eax,[edi] before je)

m18w: the same value read again behind the calls (volatile, in two equal arms): only this puts the game's
`xorps xmm6,xmm6` in front of the reload of t. Matching form, no other effect.

`if (u < krHalfWay) {`
esc483: the game tests 0.5 > t, this arm first (0xF1554)

## 0x000F1410 CB3VSelectComponent::Slot0

h9w 482 -> 44 (same 622 instructions as the game, 10 of them moved; ~2100 builds over hand-written alternatives):
(1) the `* 320.0f` written in both arms of the left/right test, with `1 - t` named before it: gives the game's in-place
`addss off,[width]` and every XMM home of the slide-out; (2) alpha before flash in BOTH arms; (3) one function-scope
CVec2 for the item writes; (4) the loops over a pointer at sprites[9], set inside an explicit `count > 0` guard (the
game's `lea ecx,[esi+0x38]` comes after the guard's compare); (5) the keep sprite's colour through a pointer, its flash
through the draw data; (6) `m_C8 += dt` and one ternary. What was left then, three reloads and the pointer's lea in the two
slide-in loops: m18w.
FUNCTION: 0x000f1410 ?Slot0@CB3VSelectComponent@@ (m18w 30 -> MATCH, 55 builds: the slide-in loops indexed with the title's address taken first (-12), t and dt read again behind the calls through volatile in equal arms (-18). m9w 30, 10 forms: a BLOCK_BORDER at each pair 30-45, equal arms on the title pointer 42. h14w 44 -> 30, the link's score: the driver gives the menu timing globals storage of their own; left: five scheduling pairs, 201 one-step edits give none; older: w61a 482 kept: tried a named `CVec2 tp` for the title temp in C558PlaceTitle (497: p stays at 0x30 sharing the glow slot, game p 0x28 and title temp sharing glow) and C558PlaceTitle without the `t` local, d.sprites[9 + i] spelled out (535, base stays sprites[0]); w52f 535 -> 482 (insns 618 of 622): (1) no `dur` local: g_feMenuAnimTime is read at each use (head, `(g_feMenuAnimTime - m_C4) / g_feMenuAnimTime`, `m_C4 / g_feMenuAnimTime`): the game's XMM1/XMM0 homes of dur / C4 agree, ~16 register rows gone (535 -> 516; dur in the arms 566, dur declared in the block 516 same); (2) the slide-in loop reads `s` after x (535 -> 532); (3) the flash block is `if (d.m_C8 < 0.0f) return; c = dt + m_C8; ... if (!(0.4f > c)) f = -1` (the game's `comiss xmm6,[m]; ja`: 516 -> 509); (4) C558SlideItems: `float step = 0.9f / n` before the loop (-5) and the x written in each arm of the CVec2 copy: `CVec2 p = s->pos; if (centred) half = ..; if (m_D1) p.x = x + width - half; else p.x = width - x - half;` (504 -> 482). Left (482): the loops' index form (ours `mov ecx,0x2c; [esi+ecx-0x18]` in the slide-in / case-2 loops, pointer at sprites[0] in the others; the game walks a pointer at sprites[9] = esi+0x38 in all of them: splitting sprites[18] into sprites[9] + titles[9], a title-first load, a row pointer, `d.sprites[i]` after the title: no change or worse), CVec2 temporary slots (game p at [esp+0x28], title temp at 0x30; ours reversed), the `sel = pos` store after the RefreshItem pushes, 0.4 / rate constant homes in the flash block (the game uses the rate as a memory operand); earlier: w48k 742 -> 535 (insns 615 of 622): (1) harness: 0x141400 Func_141400 (this=EAX) stand-in in the driver (UNRES-REGS, 742 -> 741); (2) `float step = 0.9f / (float)n` named before the slide-in loop (the game divides before the `jle` guard; inside the loop VC hoists it after the guard); (3) C558PlaceTitle is `__forceinline` (it was a call in the phase-5 sel < 0 loop: `call 0x...; mov ecx,edi; mov edx,ebx`); (4) the x written into a CVec2 copy IN EACH ARM (`CVec2 p = s->pos; if (a) p.x = ..; else p.x = ..; s->pos = p;`) for the slide-in, the phase-5 sel < 0 loop and the slide-out loop: the game copies the pair into the slot first and stores each arm's value there (f33a's lever; SetPosX(s, cond ? a : b) computes x in a register and merges the store): 741 -> 558; (5) the glow arms in the game's order: `if (d.m_D0) { p = m_CC - dt; .. } else { p = m_CC + dt; .. }` (m_D0 arm first, the shared `a = p * rate` tail): 558 -> 535. Left (535): both loop families keep index addressing (`mov ecx, 0x2c; [esi+ecx-0x18]`) where the game walks a pointer based at sprites[9] (see 0xEFF90's base note), the three `d.centred` arms of SlideItems still go through SetPosX (not yet in-arm), register homes (xmm constants), the 0xF1DB0-style loop counter; older: w43a 1133 -> 742 (instructions 521 -> 604 of 622): every sprite x write through a CVec2 temporary (SetPosX: `CVec2 p = s->pos; p.x = x; s->pos = p;`; the title as `t->pos = CVec2(x, t->pos.y)`: 935 -> 742), ClampF for the staggered clamp (maxss/minss), m_D1 / m_D0 / m_CC as named fields read at every use (no cached `flag`), the keep sprite's colour as `CVec4 c = s->colour; c.w = alpha; s->colour = c; t2->colour = c`, the glow colour as a CVec4 local copied from g_feCameraTarget in case 5, g_fe_557A60 read inside each case. Left: the title-place block of the phase-5 `sel < 0` loop (+0x666..+0x6b9), the glow `p = m_CC - dt` arm and a `lea` vs `add eax,0x10` pair on the keep colour; register homes (this in ESI in the game, EDI in ours). esc483 1598 -> 1155: switch arms in jump-table order (2, 5, 3/4 with its own MoveBar), the slide-out (m_D2) arm first, the 0.5 > t arm first in C558SlideOut; left: ours is ~100 instructions shorter (some expanded helper or duplicated loop the game has), 564 moved rows; compare block by block from 0xF169A (slide-in) next)
Slot 0, the per-frame update (this=ECX, dt on the stack): the slide in/out of the items (timer +0xC4, or
the screen transition in phases 2-4), and in phase 5 the root's glow, the selection change (sound, the old
and new items redrawn, the bar moved) and the flash of the selected item (+0xC8).

`#define d (*(C558Data *)m_data)`
esc618: through `this` at every use, as in Setup 0xF0EA0 (1155 -> 1133)

w52f: the global is read at each use (no `dur` local): 535 -> 516 (the game keeps it in XMM1, C4 in XMM0)

esc483: the slide-out (m_D2 set) is the first arm in the game (0xF14A1 `je` to the slide-in).

m18w: indexed, the title's address taken first: VC sets its own pointer (+0x38) up last, as the game

w52f: the x written in each arm of the copy (0xF18E7..0xF1919); h9w: the `* 320` in each arm too.

esc483: arms in jump-table order (0xF1D9C: 2 -> 0xF1812, 5 -> 0xF198C, 3/4 -> 0xF1B99).

m18w: dt read again behind the calls, as t in C558SlideOut (the game clears XMM6 first)

`float flash = d.m_C8;`
p8x: a local (80 without, since the phase and the colours are parts of g_feFade)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

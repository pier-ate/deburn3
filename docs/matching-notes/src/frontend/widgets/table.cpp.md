# Matching notes: src/frontend/widgets/table.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "core/rdataconst.h"`
g_k3A1248 (pi/180: the game reads the .rdata object, esc208)

## 0x000ECA20 CB3TableComponent::Func_ECA20

FUNCTION: 0x000eca20 ?Func_ECA20@CB3TableComponent@@QAE_NPBX000@Z
(dds1: matches with the real-body CFeTexDict::Alloc stand-in in the driver; history: was NONMATCHING scheduling only: push root before its [ebp+8] spill (esc122: the second `back = *size` x/y store order was the FeTextCharSize stand-in not reading memory; it now reads text->+0x10, 8 -> 6); tried esc122: Alloc result local, FeTextCharSize on a sprite local, no `r` local; tried: explicit x/y copy, CVec2 ctor copy, cs/back/head scopes, text local, root load first; suspect: scheduler tie; best score 8)

## 0x000ECB60 CB3TableComponent::Func_ECB60

FUNCTION: 0x000ecb60 ?Func_ECB60@CB3TableComponent@@QAE_NPAX0H0_NPBX2@Z
j1x MATCH (8 -> 0, harness only: the real render2d/sprites / 006, CTexDict::Find and render/hudbar bodies, and the driver no
longer escapes g_feArrowsEnabled; the link matched already). History: (h6w 45 -> 8: ky and the zero pivot are locals of the loop body as in Func_ECE60 (45 -> 20), `first` before `root` (14), one block per arrow position (11), the text sprite read into a local before the second arrow's sums (8). Left: only `push esi`, which the game has before the g_feArrowsEnabled store; tried: the store / local orders, each CONV_STACK dropped, 360 s permuter. Before: w3a 72 -> 45 (permuter 200 s): `int i = first;` before the `m_20 = e` store, `white.w` stored after k, invSize written `(inv * kx) * sz.y` / `(scale.y * inv) * sz.y` with no sx/sy locals; left: 28 stack-slot rows (the game's root is at [esp+0x18] and the scale.y float at [esp+0x1c], ours 0x14 / 0x3c: the whole frame below is 8 lower), `push esi` order; tried w3a: `float ky` instead of CVec2 scale (58), pv before scale (same), count read through e / `((const int *)e)[2]` (same 72 before the rest))
Convention, frame (and esp,-16; 0x54), call sequence, loop body and arrow set-up are in the game's shape;
differs: the game's `push esi` sits right after the 0x4A1D70 store (ours later), the loop-invariant
constants (k*19, k*38, white, zero) are hoisted into XMM4-XMM6/stack differently, and the SetImage
position temporaries use other stack slots. tried: m_20 vs e for the first count test, k/white/pv
hoisted before the loop vs inside, bool return (game: mov al,1). esc536 (80): named `ky = k * 19` /
`kx = k * 38` scalars put root and ky at the game's 0x18/0x1C but cost the push order and loop regalloc (94;
direct invSize expressions 116-124), `for` loops (108-111), the guard reading e (80).
Like Func_ECE60 (a text box over a list: a text sprite and one bar sprite per line, from line 1
when `flag` is clear), plus, when `a` is set, the two CarArrow arrows right of the first bar and
below the text. this on the stack, a=EAX, size=ECX, ret 0x18.

`float ky = k * 19.0f;`
h6w: a scalar in the loop, as in Func_ECE60 (VC hoists it to the game's slot)

`CVec2 *invSize = &s->invSize;`
esc628 (esc610's sub-object pointer): 80 -> 72

`invSize->x = (inv * kx) * sz.y;`
w3a: no sx/sy locals

h6w: one block per arrow (esc667 rule 1): both positions share the game's slot

## 0x000ECE60 CB3TableComponent::Func_ECE60

FUNCTION: 0x000ece60 ?Func_ECE60@CB3TableComponent@@QAE_NPBXPBUCVec2@@11HPAPAUCFeSpriteDef@@@Z
esc668 MATCH: the last two "stack-slot" rows were a BEHAVIOUR BUG, not packing: the i == 0 arm passed
SetupPanelEx(&sz, &zero, &head) where the game passes (&head, &zero, &sz) (anchor = ESI = head's slot).
History: esc610: 19 -> 2 with invSize through a named `CVec2 *invSize` (SetRowType 0xE3F20's MATCH form); left
only the &head/&sz slots of the i == 0 arm (game sz [esp+0x1C], head [esp+0x2C]); declaration orders, ctor forms
of head/sz (40-124), a 360 s permuter run: 2 or worse. Best score 2.
esc582: 19; fieldcheck's FLOAT rows (38 vs 19) are which constant VC hoists into XMM6, not a wrong
literal; all orders of k/ky/kx/inv and of the two stores 19, one of ky/kx unnamed 35-45, 38 read through
g_k399654 59, permuter 600 s. esc534: 77 -> 19: `k * 19` and `k * 38` as named locals (one statement each) stop VC from
CSE-ing k*inv*sz.y and reassociating both products (the game multiplies each constant first), and the
zero pivot is built after the Alloc/Raw store (the game stores it right before the SetupPanelEx call). Left:
the two invSize chains swap roles (the game keeps y in k's own XMM0 and stores it at once, 38.0 hoisted
in XMM6; ours hoists 19.0 and does x in place) and the &head/&sz slots of the i == 0 arm swap. Tried, no
change: kx before ky, x statement first, `19.0f * k`, `k *= 38`, pos declared before head; worse: CVec2
scale(k*38, k*19) like 0xECB60 above (38 diff lines), ky/kx including inv (39), divisions `/ sz.x` (23).
Older: convention, frame, call args and stores agree; the game hoists 0.0/1.0/38.0 into
xmm3/xmm2/xmm6 before the loop (zero kept in a register, stored from it in the i==0 arm) and ours
loads them in the else arm, so the XMM numbers and temp-slot order differ. Tried: list reaches EAX
only with size->x read once (sz.x); pivot zero hoisted before the loop with the white colour (worse).
Builds a text box over a string list: a text sprite plus one bar sprite per extra line (a
panel for the first), each line sized from the laid-out text. this on the stack, list=EAX.

`panel->SetupPanelEx(&head, &zero, &sz, 0x1B, 0);`
esc668: (anchor, pivot, size); the draft had head and sz swapped

`CVec2 *invSize = &s->invSize;`
esc610: the slot form of SetRowType 0xE3F20 (19 -> 2)

## 0x000ED140 CB3TableComponent::Func_ED140

FUNCTION: 0x000ed140 ?Func_ED140@CB3TableComponent@@ (i4x 25 -> MATCH: the second loop's start set by an if / else. History: only the second loop's start index differs: the game does not cl; movzx edi,cl; shr edi,4; and edi,1 with the row count already loaded in ECX, ours folds to shr ecx,4; and ecx,1 and compares against memory; tried: unsigned char flags, byte inv local, (flags&0x10)==0, ?: form, bool start local, int-from-byte local, while loop, guarded do-while with a count local, if-assigned start, unsigned start local: all the same score, m_flags re-read is worse; suspect: the start value's register web: the game builds it straight in EDI and keeps the count in ECX; best score 25; esc662: the count as esc660's 4-byte aggregate does not give the game's `mov ecx,[eax+8]` + `cmp edi,ecx` here: forceinline / plain inline by-value getters in the loop condition, a memcpy getter, a guarded do-while with an aggregate / memcpy / plain count local (declared before or after the start index), comma form: all 25 (9 forms))
Frees the box's sprites (this is also the widget's Release, vtable slot 1): the text sprite and
the panel, then the optional extra sprites picked by the m_flags bits (4: one more, 8: a row
of sprites), then the two arrow sprites while the arrows are enabled.

i4x: written as an if / else, which VC turns into `not cl; movzx edi,cl; shr edi,4; and edi,1`

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
The inline icon box of the text layout (see fedraw.h CFeIconBox): a vehicle-image name, the
frame index inside it and the placement.

## 0x000ED280 DrawFeIconBox

FUNCTION: 0x000ed280 ?DrawFeIconBox@@YAXPBUCVec2@@0HHPAUCFeIconBox@@@Z (h15w MATCH 28 -> 0: the placement and the transform as two forced-inline helpers, each product in a named local of the helper (22, 6), the size product written scale first (0); h6w 48 -> 28: separate `white`, a 13-byte name at function scope, and the position in a block closed after SetImage: frame and every stack slot are the game's. Left: only the operand order of the two x products of the transform; an extra product `off = box->pivot * *size;` that nothing reads gives 6 (the matched twin 0x1C4320 has such a line), and a permuter run 0 with `at` assigned three times, neither kept: dead code. Tried: 75 forms (block nesting, name sizes 12-16, forms of the sums, uv order). Before: 48; h1j: a 540 s permuter run reaches 26 only through empty `if (name) {}` nests, i.e. more references to `name` move its slot to the game's: not kept; tried: name sizes 13 / 14 (same) and 32 (89), trim loop as for / break / index / helper (48-138), the look-up in a helper 68, xf operand orders (same), a clamp-to-white helper 139-160; w3a permuter form 39, NOT kept (implausible source: a second pointer copy `boxView_0 = boxView`, a dead `SFeIconRect tmp2 = place` between the colour.y and colour.z stores, nested blocks with tmp0/tmp1/tmp3 copies; each alone is worse); the lead is the dead copy of `place` there, i.e. a second rect local; esc668 96 -> 53: uv1/uv0 in a block closed after SetImage (esc667 rule 1; the game builds the tint product over their slots at 0x20). Left: the frame is still 0x10 bigger: the game puts the Vec4Min result in the placed position's dead 16 bytes (0x70) while white (0x80) stays live, ours keeps `place` whole and takes a new slot (0x90 for the product, the result at 0x20); name is 4 lower in the game (0x60); the x half of `out.pos * scale + offset` loads the product first. Tried esc668 (specs build/agent_esc668/sed280_*.py), all with the uv block: a separate white + `CVec2 at` in the outer block 131 (aligned at: same), white + a {pos, size} struct in the outer block 88, that struct declared before white 116, at before white 171, without the nested uv block: white + at block 131, at block then white 173, at outside 106, place itself in the block 125. Before: instruction sequence, calls and frame size (0xc4, and esp,-16) match; stack slots differ (game: white vec at +0x80, name at +0x60, at at +0x70, uv at +0x18/+0x20; ours white +0x60, name +0x54), the white stores come after the box/size loads in the game, and the game computes box->pivot * size with the pivot loaded first; tried: size*pivot vs pivot*size (no change), local declaration order as DrawFeIcon; esc397 130 -> 96: `at` assigned apart from its declaration gives the pivot-first product (121), and at + white as the pos/colour of one SFeIconRect local puts them at the game's +0x70/+0x80 (96); left: the frame is 16 bigger (0xd4) because the tint product sits at +0x90 (game: +0x20, over the dead product temps) and the Vec4Min result at +0x60 (game: at's dead +0x70 slot, so the game's `at` is a plain CVec2 alone in a 16-byte slot, not a struct member); tried esc397: at/name/uv/SetImage in a block (120), spr/white/at/name declared in frame order (121), tint as an unnamed temporary (96, kept); esc404: separate `CVec4 white` + `CVec2 at` (assigned apart) with `out.pos = out.pos * xf->scale + xf->offset` as one expression gives the game's frame size 0xc4 but 121 (white at +0x60, temps at +0x10 not +0x18); `xf->offset + ...` and `xf->scale * out.size` change nothing (the add and the size product keep loading the xf operand first, the game loads the temp / out.size first); the struct form with the one-expression out.pos is 96 (kept))
Draws one inline icon box (a draw callback; same five stack arguments as DrawFeIcon 0x1C4320):
looks the image up by name (falling back to COMPCAR1), places the sprite at pos + size * pivot and
draws it transformed by `b` like DrawFeIcon.

h6w: the placed position and the uv corners live in blocks closed after SetImage (esc667 rule 1): the game
builds the clamped colour over the position's slot and the tint product over the uvs'.

---- widgets_008.cpp until q2x (tools/filemerge.py) ----
m25w: a 16-aligned size / position pair, as two of them lie in the game's frame.

## 0x000ED530 DrawFeIconRow

FUNCTION: 0x000ed530  (m25w MATCH 4 -> 0, plain C++: the frame holds TWO 16-aligned {size, pos} pairs, the first with
the anchor offset and the draw position, the second with only pos used (the game's 8-byte hole at [esp+0x20]); fields
written one by one, no reference to `cur.pos`; `* one` keeps the scale the first factor. One pair alone: 21.)

## 0x000ED6C0 CB3TableComponent::Func_ED6C0

FUNCTION: 0x000ed6c0 ?Func_ED6C0@CB3TableComponent@@QAEXXZ (i7x 20 -> MATCH: the row index set by an if / else. Older: h13w 56 -> 20: k after white, kx named in front of
the loop, k * 19 written in the loop, inv named, x stored first (climber, about 1,800 variants; the notes below say these
forms were worse one at a time). Left: the game's `movzx edi,al` for i with the bound loaded before the shift: 72 forms of
the index and bound, none gives it. Older: esc627 57 -> 56: invSize->y written
before ->x (h4l 56 unchanged: invSize through an inlined setter or a (w, h, k) helper, y first 56, x first 57; the row
index through an inlined helper with its argument read first, a uchar or unsigned local 56) (the game stores +0x20 first; both orders keep k*38/k*19 in the wrong homes: the game XMM6 = k*38 and
[esp+0xc] = k*19, ours the reverse); `(flags & 0x10) == 0` for i 59, the bound read first 56; esc610 73 -> 58: invSize through a named
`CVec2 *invSize` (SetRowType 0xE3F20's slot form; with ky/kx/inv locals 77-85); esc400 140 -> 96 -> 73: the CharPos/CharSize
stand-ins store through an unknown pointer (`*g_wild9 = 0`), so the caller reloads m_18 and m_18[i] after each call as
the game does (with the real-body leaves LTCG kept &m_18[i] in ESI); k*38 / k*19 written inline in the two products
(no k19/k38 locals: the game's k19 lands in [esp+0xc] after the white stores, k38 in XMM6). Left: the two invSize
stores sink below Place's stores in ours (game: right after the products, 1/sz.x in XMM1), and `i` misses the game's
`movzx edi,al` (ours computes in EAX then copies). Variants esc400: k38 declared first, white before k, `inv` local:
all worse than the inline products.)
Before esc400: conventions, frame size (0x44, via CFeSprite::Place with named locals), this=EBX, i=EDI agreed.
Tried then: real CharPos/CharSize bodies as stand-ins (leaves; clobbering stand-ins spill x/y), ESI-param 1C4A60 stand-in
via two opaque calls, Place helper, k19/k38 locals, escaping the widget.
f9d: the game's pre-header computes k*19 first (in k's own register, then spilled to [esp+0xc]) and k*38 in the
copy (XMM6), while its loop stores +0x20 (the k*38 product) first; ours computes k*38 first. k19/k38 locals before
or after `white` with either store order 83-87, an `inv` local 77, spr->invSize.x/.y direct 73, a CVec2
constructor 98, x before y 57. Index forms for the missing `movzx edi,al`: uchar local, bitfield view, forceinline
helper taking uchar, bound local (all 56: VC narrows them the same), bool `!` 59, unsigned i 60.
Re-lays out the box's sprites after the text changed: the panel takes the text sprite's rect
(m_flags 2), or the row sprites (m_flags 8) are placed one per text line under it with their
text scale refreshed.

`int i;`
i7x: an if / else, as in Func_ED140 (20 -> 0)

`CVec2 *invSize = &spr->invSize;`
esc610 slot form (0xE3F20): 73 -> 58

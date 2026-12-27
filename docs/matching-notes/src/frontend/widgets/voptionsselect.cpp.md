# Matching notes: src/frontend/widgets/voptionsselect.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 326 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
n6x: the labels' column. One named constant for the whole file: the game reads every loaded 68.0 of this file from 0x398DE0, outside the
literal pool, because C2 makes the first NAMED constant whose load it folds the home of that value.

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push

## 0x000EF170 CB3VOptionsSelectComponent::Func_EF170

FUNCTION: 0x000ef170 ?Func_EF170@CB3VOptionsSelectComponent@@QAE_NPBUSMenuHeader@@MPBUSMenuBody@@@Z
(f6b 12 -> MATCH: the flag stores first, then root, then layer: root's load then precedes layer's spill, so the two
overlap and layer takes EDX with root in ECX (layer first: no overlap, both ECX); with that order m_10 is a plain
member store again (the `int *` slot put the +0xE0 store before the spill: 7). Formerly not matching, esc612 30 -> 12:
the AddChild's size pair through a CVec2 pointer and `block++; n = block` before the colour (the game's `add eax,8`
after the size stores; 21), FeResetRect's size pair through a CVec2 pointer (the `h + 64` add after it: 13), m_10
through an `int *` slot (12); a slot parent in the AddChild went one row too early (27); left: the prologue loads
body ([ebp+8]) before the m_active/m_0B stores and homes layer in ECX (game EDX, body after the root load);
layer after the flags 13, root first 19, header slot too 12. esc392 121 -> 89: FePopBlock returns an explicit 0 for an empty free list (the game's `jne pop; xor eax,eax; jmp stores`); esc395 89 -> 30: returns bool (`mov al,1`; header + 10 stand-ins changed together: 85), `g_feFade.m_strings.m_next += 6` (the game adds to the loaded copy: 45), `i++` before `item++` (30); left: the body param loaded at entry (game: after the m_0A/m_0B stores and the root load; an `item` local copied at the top: no change), the first AddChild's `add eax,8` (n) computed before the colour stores in the game, the h+64 addss placement; older notes: the body param loaded at entry (game: after the m_0A/m_0B stores), the first rect's `add eax,8` placed two stores later in ours, the text-heap bump `mov eax,ecx; add ecx,0xc` (ours lea) and the loop's column-count reload order; earlier tried: layer read at the top, layer read late; AddChild copied from 0x1C1530 as in heading.cpp)
Opens the menu (this=ESI, header=EAX, centreX=XMM1, body on the stack): two root nodes under
the front end's root (the item column frame at m_D4, the item parent at m_D8), a label sprite
per column entry (SetItem / Func_EF450), the highlight bar (m_D0) and the bar's position.

## 0x000EF450 CB3VOptionsSelectComponent::Func_EF450

A sprite's colour: the disabled shade, or `colour` (written as the default and then overridden, as the game loads both). n6x: the colours as
their own objects; indexed from g_feFade each entry is a symbol of its own to C2, and the constants of 0xEFF90 are then reloaded in another order.

esc494: built everywhere. The last XMM5/XMM6 difference came from the harness's naked _stricmp (inside the real
CTexDict::Find): it wrote no XMM register, so Find looked XMM-preserving and LTCG gave x another register; the
game's Find calls the non-LTCG CRT _stricmp and clobbers all XMMs. With the stand-in clobbering XMM0-7: conv
SAME (x XMM5), SetItemOn/SetSeparatorOn MATCH, 552 -> 455.
esc600: IntToWStr written in an inline candidate. SetItem's direct call took IntToWStr's dst out of EAX for the
whole program (sublink string/wstring + this TU; the game keeps EAX), although SetItem has no `and esp`; through the
helper the harness score went 450 -> 427 as well. Same rule as worldtime's RaceMsgDigits (esc598).

esc487 (drafts build): the real SetupText/WStrCopy/IntToWStr/CTexDict::Find bodies in the harness
(voptionsselect.callees.cpp; they were opaque cdecl calls that clobber every XMM, so x went to the stack) plus
CONV_STACK_THIS/CONV_STACK_ASM(item/value): conv now this/item/value on the stack, ret 0xC as the game, x in
XMM6 (game XMM5); 767 -> 552, SetItemOn 0xF0CB0 30 -> 1, SetSeparatorOn 0xF0CF0 38 -> 1 (only movss xmm5/xmm6).
Left: ours cross-jumps the two SetupText calls into one (the game keeps both: arm 6 `call; jmp`, the else arm
`call; movss xmm4, 0.5`), and hoists the 0.5 into XMM5 before the branch, so x takes XMM6. Tried: arm-6
declaration order (no change; the slots already swap per arm as in the game), xr computed after the arms
(x back on the stack, 579).
i2w 333 -> 44: each SetImage call has a block of its own that writes its pairs in reverse parameter order (uv1, uv0,
size, pivot, pos), with pos / pivot / uv1 shared by the function; the style test indexes Items() itself and `it`
comes after it; the three layers are sums of the member; `text` is re-read from the item's buffer (it lives in ESI).
Left: frame 0x48 (game 0x40: one pair too many), the XMM reload order after the type 5 call, and the shortening
loop's `ell + w`, which the game adds in a copy of ell.

m28w (rule 200): named constants, not literals: each name moves the pool constants' symbols and with them the order of
the reloads behind IntToWStr (0.5, xr, y). 6 to 12 names give 0, 5 or fewer 7 to 11.
(q37x) They are names of the function: the game's file has none of them among its constants, and a function's name leaves none.

## 0x000EF600 CB3VOptionsSelectComponent::SetItem

FUNCTION: 0x000ef600 (MATCH m28w 11 -> 0: the named constants above, and in the harness storage for three undefined names. Older: m18w 11 unchanged, 22 builds: a BLOCK_BORDER after the text load 10 (not applied); equal arms on that load on `(int)this > item` put 0.5 first, but y before xr and their slots exchanged 21; equal-arm re-reads of a float 56-108. m15w 11 unchanged, 27 builds: dead 0.5 assignments, half locals, pool-object literals 11 or worse. m13w 11 unchanged, 22 builds: after IntToWStr the game reloads 0.5, xr, y, ours xr, y, 0.5; xr later
191, equal arms on each of the three 11-226, 0.5 from the pool object 80. i3w 44 -> 14, frame 0x40 = game: uv0 is shared by the function and by the two value-box
arms, one width local for the test and the shortening loop. Left: the text pivot's slot ([ebp-0x2c], game -0x3c) and the
XMM4 / XMM6 / XMM3 reload order after the type 5 call. i2w 333 -> 44; older: h14w 341 -> 333:driver globals with storage of their own; older: h12w 412 -> 341: Find("volumebar") inside each SetImage argument list (412 -> 345),
text = 0 at its declaration, w + ell, y before the layers; the four CVec2 groups stay named locals (w51d). Left: frame
0x50 vs 0x40 (the game shares slots between the arms), text in ESI in the game. Older: 412; w50i took it to 371 by passing the four volume-bar SetImage calls of cases 7/8 through a `static __forceinline SetImageRef(const CVec2 &..)` wrapper with expression temporaries, but that form costs DrawSplitBar 0x48430 its MATCH in the whole-program link (w51d bisect by relink.py: only this file restores it; both cases must be in the named-local form; a noinline wrapper loses too; mechanism not identified, DrawSplitBar has no direct callers): reverted to the named locals; docs/research/batches/w51d.md; older: MVP draft, mvploop11; p564: harness-visible with CONV_STACK_THIS + CONV_STACK_ASM(item/value), a forceinline bool overload and real callee stand-ins (string/wstring, render/boxsprite, track/texdict) it is only XMM5->XMM6 for x, but then 0xF0CB0 and 0xF0CF0 lose their match on the same movss xmm5/xmm6 at the call; esc69: two SetupText arms give x XMM5 (finallink_esc69: all 13 callers masked-equal); the body still differs: frame 0x50 vs 0x40 (the game shares slots: pivX with uv1.y, the layer+4 temp with size.y; case 7/8 look like one inline helper expanded twice, with Find("volumebar") evaluated inside the SetImage argument list), `text` lives in ESI in the game and in the value slot here, IntToWStr is called with 3 pushes (game: buf in EAX, 2 pushes))
The value column of item `item` (x = its column, krItemTextCentreX[type]; game: this on the stack, x in XMM5,
ret 0xC): the value box (m_lists[1]), then by type the value text (1/2 fixed string, 3 string table,
4 text-bank id table, 5 a number, 6 Off/On), or for 7/8 the volume bar frame + level (m_lists[2]/[3]).
Long text is cut with an ellipsis into the item's buffer at +4.

`int layerLevel = m_layer + 4;`
esc69: the game computes all three layers up front (+4, +3, +2)

`CVec2 pos;`
i2w: the position, pivot and lower-right uv pairs the sprite calls share

`CVec2 uv0;`
i3w: shared too; the two value-box arms use pos and uv0 as their pivot / anchor pairs

esc69: two arms, each with its own pivot/anchor and SetupText call (the game has two call sites). One
shared call made x the second XMM value after xr (XMM6, game XMM5), which the callers see.

`float w;`
i3w: one width for the test and the loop (28 -> 14)

## 0x000EFC60 CB3VOptionsSelectComponent::Func_EFC60

FUNCTION: 0x000efc60
esc335: MATCH (78 -> 15 -> 0). The game re-stores size (12, 21) before the second SetImage and shares the
pivot/pos slots between the two calls (frame 0x20): each call has its own block with its own size/pivot/pos;
y is computed before layer.
Selector arrows of an item (this=ESI, item on the stack, x=XMM5): a selectable, enabled item
gets a left arrow at x - 5 and a right arrow behind its first label (right of the label's
width); anything else frees both. The 0xD80 widget is re-opened with the 0x100 flag.

## 0x000EFED0 CB3VOptionsSelectComponent::MoveBar

A sprite's x position, written back as a whole CVec2 (the game reads the pair into a temporary, sets x and
copies it back). n6x: the sprite by reference, and the list read again for size.x / pos.y in the two helpers below: together they number
the item pointer so that the 3/4 loop adds up `offset + items + 0xD` in the game's order (0xF072E, 0xF07A7).

Slides the value column of item i (value box, value text, volume level) at its column x plus the offset x0, for the
phases 3 / 4. The selected item's arrows follow. i7w: the caller passes the box it tested, so m_lists[1][i] is named
once and VC bases the loop's pointer on m_lists[2] as in the game.

`const float &col = krItemTextCentreX[w->Items()[i].type];`
i8w: by reference (10 -> 5)

`float x = col + x0;`
h13w: the column before the pair copy (108 -> 88)

n13x: a nested `if`, not an early return (0xEFF90's `cmp [i],keep`, 1 -> 0)

The same placement for the slide-in (phase 2), working on the pair's x directly (h9w: the game's case 2 copy
adds the slide offset in place, 0xF0109).

`((CFeSpriteDef *)w->m_lists[1][i])->pos = bp;`
i6w: written back through the list again, not `box` (58 -> 24)

esc683: the move cue through an inline candidate. Slot0 is an aligned frame; its direct call took FindSound
0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.

## 0x000EFF90 CB3VOptionsSelectComponent::Slot0

FUNCTION: 0x000eff90 ?Slot0@CB3VOptionsSelectComponent@@ (MATCH; n13x 1 -> 0, plain C++: `i != keep`, and a nested `if` for the volume level in C4C8SlideValue; with an early `return` there VC reloads i in front of the compare and gives `mov edx,[i]; cmp edx,[keep]`.
What else the form rests on: ONE function-scope `CVec2 tmp` for the position writes, 68.0 from one named object, `(1.0f - t) * 320.0f` written out for the bar and in the 3/4 loop, the column through a reference,
C4C8SlideValue taking the box already tested (VC then walks the lists from m_lists[2]), ListOf(this) and Items()[sel] read again at every use, x0 inside case 2's loop, the arms in the order 2, 5, 3/4)
Slot 0, the per-frame update (this=ECX, dt on the stack): phase 2 slides the labels in (staggered) and the
value column from the right; phases 3/4 slide out (3 keeps the selected label and fades it); phase 5
redraws the old and new selection when it changes, then runs the label flash (+0xE0) and the arrow bob
(+0xE8/+0xEC).

`CVec2 tmp;`
the one position temporary the label and value-box writes share (w60b)

i8w: the offset is written out here and in the loop; only labelX uses x0 (16 -> 10)

## 0x000F0910 CB3VOptionsSelectComponent::Release

FUNCTION: 0x000f0910 (i4w 4 -> MATCH: the null test in FeFreeNodeInline's unlink. Older: esc409 164 -> 4: one local per layer offset (layer1..layer4; the allocator
rematerialises the unspilled ones as `lea ecx,[ebp+k]` before the shl instead of folding +k into the displacement),
m_active stored right after reading m_layer, and g_feFade.m_phase address-escaped in the driver (the game loads it
after the store). Left: the last FeFreeNodeInline (m_D8) takes EDX/ECX where the game takes ECX/EDX; permuter.
Earlier: plain layer locals, named layer2 = layer + 2 alone. esc563: still 4, the free-list tie class shared with
0xC3620/0xEA640 (see 0xC3620's note: the game takes the heap in the else arm's next register; ours EDX whenever
the list is in a callee-saved register); no source form tried there moves it; f2d: 15 more forms of the helper,
all 4 unless noted (build/agent_f2d/gen_f0910*.py): heap local re-read, one variable for heap and head, a
`CFeHeap *&` / `CFeHeap **` to list->heap, `&list->heap->freeList` pointer (33; re-taken before the store 4),
the first or the second heap read through its own `*(CFeHeap **)list` cast, `void **` views of the list or of the
block, a `prev` local, a `next` local reused for the head, `heap->freeList` re-read for the test (29).
Only the m_D8 site differs (list = ESI, the dead node register); the m_D4 site (list = ECX) matches)
f38n: not part of the 0xCD560 hoist family: every free of the loop is conditional, the game hoists nothing here
and ours agrees; the 4 is only the tie above.
Virtual slot 1: frees every sprite the menu owns (the four item columns on layers +1..+4, the arrow
sprites, the two label nodes and the bar), unregisters the widget and clears its layer.

## 0x000F0D30 CB3VOptionsSelectComponent::SetItemEnabled

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

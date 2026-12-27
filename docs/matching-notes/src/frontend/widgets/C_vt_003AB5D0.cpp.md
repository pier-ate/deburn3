# Matching notes: src/frontend/widgets/C_vt_003AB5D0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`const CVec2 kSlideAnchor(280.5f, krHiddenRowInsetY + krHelpShift);`
0x00407ED8 442.5 (q28x: the second term is loaded first, 0x2AD860)

## 0x000D3F30 CB3PromptsComponent::AddHint

w49ai: the free with the layer given as a byte offset into the layer table. Release computes the offset
(layer * 16) once per iteration and hands it to both frees: VC then shares the shift as the game does and folds
the +4 into each free's lea (a layer index here made it share layer*16+4 instead: 179 -> 123).

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push

## 0x000D4080 BuildPromptLabelAlt

FUNCTION: 0x000d4080 BuildPromptLabelAlt (m2x 9 -> 0, MATCH: an equal-arm ternary on the load of `half`; before that, xmm register assignment only: the game keeps the anchor x in xmm1 with a copy in xmm6 for the button anchor, we get xmm6=x and the copy in xmm0, and builds the button anchor from xmm6/xmm5 into [ebp-0x10]; tried: CVec2 anchor copy, float locals ax/ay, ay-first, x in place, -half+ax; esc11: also tried ax loaded first, x = ax; x -= half, textPos(ax - half), CVec2 anchor copy of kAltAnchor, re-reading the global for the anchor, x declared at its use; sv53: x loaded then copied to bx before x -= half gives 9 (x now in xmm1 like the game, remaining: half/0.5 in xmm1/xmm4 vs game xmm0, 1.0f in xmm1 vs xmm0); textPos copy of anchor CVec2 (73), anchor at top (21), half after loads, pointer to kAltAnchor, scoped text block, reuse pivot/textPos for button: all worse or same; suspect: half's first-use order vs x; best score 9; esc325: class register tie: 8 orders of the x/y/bx/half statements all 9, one-expression text x (15), and the widget_standins FE_FONTTEXT_GAMEBODY SetupFontText in place of the driver's own stand-in (9))
w20c (still 9): the twins 0xD43D0/0xD42E0 pass g_feLayoutPos[n] straight to SetupButton; Alt's copy ({bx, y}) is
the one difference. Their shape (`labelX = pos.x - (size*0.5+5)`, anchor re-read or copied) gives 15 / 45, in-place
textPos.x -= half 57, y-first / half-first / size-first orders 9 (the identical rows: game x=xmm1 half=xmm0, ours swapped).
f38k (still 9, 91 forms, build/agent_f38k/d4080_a.py .. d4080_d.py): the statement order of x / y / bx / half
never changes the code (the locals are forwarded: 3 half spellings x 2 orders x 5 x forms x 2 y forms, the kept
form is the only 9); half through a forceinline helper taking the size by value / index / reference / pointer,
called at the use, into a local or first: 9; bx read from the global apart from x: 9 when it is declared before
the subtraction, 16 after; the pivot / textPos declarations moved up (23-58); CVec2 operator forms 99-110. The
matched twin BuildPromptLabelRight has the same expression with x = XMM0, half = XMM1 (half loaded first); here
the game loads x first and gives it XMM1: in both the first of the two loads emitted takes XMM1.

m2x: both arms are the same load, and no test is left in the code: it only gives `half` XMM0 and x XMM1, as in the game.

## 0x000D4180 CB3PromptsComponent::Func_D4180

FUNCTION: 0x000d4180 ?Func_D4180@CB3PromptsComponent@@QAEX_N@Z
Sets up a prompt's label text and button icon sprites; the alternate layout (slot 5) or the default one (slot 1).
(esc81: the pivots are declared in each arm; one pivot in a block before the `if` got a slot of its own.)

## 0x000D45E0 CB3PromptsComponent::Func_D45E0

esc692: Func_D4700's AddHint / Func_D45E0 calls go through inline candidates. Func_D4700 is a plain frame with
~190 callers, 14 of whose objects hold aligned functions; each took `this` out of EBX for AddHint 0xD3F30 and
Func_D45E0 0xD45E0 in the whole-program link (hubscan depth 2). One esc568 cut here, below every caller,
instead of one wrapper per aligned caller (esc602).

## 0x000D4700 CB3PromptsComponent::Func_D4700

FUNCTION: 0x000d4700 ?Func_D4700@CB3PromptsComponent@@QAE_N_KH@Z
(ddc: matches with D4C80 pinned as a plain thiscall in the driver (this=ECX at both game sites). History: sv62_04 best score 10, only the Func_D4C80 call differed. sv62_04 fixed: `Has*() ? true : false` gives the game's test/setne; Has* stand-ins shaped like the real bodies give this=EDI. Older note: the game calls the three CBuddyClient::Has* queries with this=EDI (0x57C1CC, loaded once) and normalises each result (`test al,al / setne`) before the +0xB0..+0xB2 stores; the harness stand-ins take this on the stack and store al directly; everything before (entry, the 64-bit flag tests, xmm7 = -1.0f, the fade switch, all hint chains) matches since esc67's (unsigned __int64 flags, int c) signature. Earlier tries: {a,b} combined by shifts vs a 64-bit view of &a, fade if-chain forms)
Opens the button-prompt overlay for the 64-bit prompt-flag mask (extra is stored with it): adds a
hint for each flag that is set. (this and flags on the stack, extra in EDX, ret 0xC)

esc683: the invite/message cue through an inline candidate. Slot0 0xD5180 is an aligned frame; its direct
Play calls took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2). esc568's rule.

n3x: the two edges are values of their own here, the other sprite's first. As `RightEdge(other) < RightEdge(text)` the text's sum comes first.

## 0x000D4C80 CB3PromptsComponent::Func_D4C80

FUNCTION: 0x000d4c80 (MATCH n3x 12 -> 0, 11 builds, plain C++: the text sprite is the local `hint` in both arms (12 -> 6). The compiler splits that local
and reads each piece again from the slot, which gives the game's registers at the 0xA0 test, +0x9C before the text pointer at +1C8 and the button's x
before the text pointer at 0xD50A5 (m59x's helper with a null test after the read is gone). EndsBeyond builds each edge up in a local (6 -> 0): the
test and the limit must not be one expression, or the text's sum comes first (24). `hint` in the anchor lines or in the last block: 141-275.
m59x 19 -> 12, 56 builds. Tried: the limit once behind the choice of the sprite (120), the 0x9C / 0xA0
sprites in variables (25-141: 0x9C in a variable gives the game's order there, but the two sums change places), edges behind a test of j (12-296).
m55x 85 -> 19, 63 builds: a plain loop over kHintOrder[i]. The game's three loop values (i - 1, 10 - i,
&kHintOrder[i]) are made by the compiler's strength reducer, and that skips a loop of more than 100 basic blocks (C2.Dll 0x1079A52A, limit
0x108A91C4): 111 with the searches in helpers (each `return 0;` is a block of its own in all 12 unrolled steps), 99 written out with
`continue`. j, e and limit, unset, read the slot that holds 10, as in the game. Left are 11 rows, registers and load order only: the text sprite is in
ESI and the other one in EDI at the 0xA0 test (ours the other way round: register keys 40 and 46), +0x9C is loaded before the text at its
test, and the last button's x is read before the text pointer (0xD50A9, the only place in the game with that order). Tried for them: operand
order, helpers, `text` / `edge` / `limit` variables (19-91), getters by value (263-334), a struct view with arrays (32: +0x9C first, but in ESI),
kHintOrder[i] in place of `slot` (255). l3x: the right-edge test and the limits in small helpers that take both
sprites (EndsBeyond, RightEdgeGap: the sprite of the test stays in ESI for the limit), j / e unset as in the game
(older compilers only; the #else keeps 10). Older: i8w 243 -> 157: a `hint` local again for the first test and both anchors, read through
kHintOrder[i] while `slot` comes from `ord` (two values, so the pointer dies early and EBX = slot as in the game), the
slot's text through SlotText, the first forward search in NextHint, one local for the scaled sprite; ~380 forms. The
loop counted from -1 (`prev`) 155, j/e unset 146. Left: the game's three loop values (i-1, 10-i, &kHintOrder[i]; ours
i and ord), the sum order of the 0xA0 test, EDI/ESI in the limit arms. h16w 292 -> 243: the limit worked out in each arm of the right-aligned half (the
game's merged copies), the first test in an inline helper and no hint local, so EBX holds the slot as in the game; 1150
builds. `int e, j;` without a value gives 232 but j would be read unset (esc632). h12w 496 -> 292: VisibleHintButton reads the button slot again for its result (the
game's `test edi,edi; jne` after the height test in every search), the slot's text sprite is re-read instead of kept
in `mine` / `t`. Left: the loop variable (the game counts i-1 from -1 beside a 10-i trip count and &kHintOrder[i]:
ours i, i+1, 11-j), the hint pointer (ours stays in EBX and in a stack slot, the game's dies early and EBX = slot).
Plain kHintOrder[i] gives the game's three loop values but scores 328+; HintText(slot) inline or no `hint` local: no
change. Older: w61a 496 kept: the game's e/j/limit are READ-BEFORE-WRITE locals taking the first IV slot's value (prologue mov [ebp-0x10],0xa; eax/edx/xmm0 loaded from it): `int e, j;` uninitialised gives that shape (488) but our slot holds `ord`, so the explicit `= 10` stays for behaviour; the loop var as k = i - 1 (k < 10, i = k + 1) 477 (contrived, not kept), index form 507, `?:` / early-return-with-reload VisibleHintButton 496 unchanged; w52j 513 -> 496 (insns 343 ours / 372 game): the outer loop walks `const int *ord = kHintOrder` (`i++, ord++`, slot = *ord), the game's [ebp-0xc] = &kHintOrder[i] induction variable (the game's unrolled backward search starts from it: `mov esi,[ebp-0xc]; add esi,-0xc`; ours still derives it from j); tried w52j, no change or worse: the button pointer re-read through `(&Raw(0x48))[slot]` / a btn[] base / `?:` returns / a bool `has` / separate sprite locals in VisibleHintButton (VC folds the second test in every spelling: 340-343 insns), `ord[j - i]` or a q-- pointer in the backward searches (359-363 insns, 515-561), i counted from -1 (`k`, 487 but contrived, not kept), a `10 - i` local (no change); w48j 966 -> 513 (insns 340 ours / 372 game, skeleton diff 118): (1) HARNESS: the driver pinned Func_D4C80 (PIN_METHOD) although the game never takes its address; a pinned function counts as externally callable, so LTCG did not treat its entry as aligned and gave it an ESP frame; unpinned it gets the game's `push ebp; mov ebp,esp; sub esp,0x58` (alignscan: `EBP frame without and esp`, entry-aligned, both callers aligned): 966 -> 865; (2) both SECOND neighbour searches (the ones after the first, x4-unrolled, search) are plain loops that work out the result AT the match and break: the left arm `limit = p48[e]->pos.x - mine->pos.x - 5` inside the loop with `if (j == 11) limit = g_fe_57132c` after it, the right arm `ref = 0.5f < scale[e] ? p48 : p1c` inside the loop (ref starts 0) then `j < 0 ? const : calc`: 855 -> 522 (the loops stop being unrolled, as the game's); (3) `pivot = CVec2(g_k3B168C[0], 0.5f)` (harness consts.nogl.cpp, 865 -> 855) and `0.5f >= g_hintScale[e]` instead of `!(0.5f < ..)` (the game compares `comiss 0.5, [scale]`): 522 -> 513. Left: the game's redundant second pointer test in every search step (`test edi,edi; je; ..; ja next; test edi,edi; jne found`: ours emits `jbe found`; VisibleHintButton as pointer, bool + ternary, `inline` instead of __forceinline, `&& Raw()` all measured: no change or worse (439 insns)), the loop's three stack induction variables ([ebp-0xc] = &kHintOrder[i], [ebp-8] = i-1, [ebp-0x10] = 10-i; ours keeps i, slot and the hint pointer in slots) and the hoisted constants (game xmm3..xmm6 = 416, 0.5, 5.0, limit const; ours hoists one more). Older: decompiled from the asm, never compared line for line: the game unrolls the neighbour searches x4 and keeps xmm3/xmm4/xmm5/xmm6 as hoisted constants; the slot-0 special case leaves the search index stale in the game; tried: first compile only; w43c, 966 unchanged, insns 372 game / 415 ours: (1) the game's neighbour searches test the button pointer TWICE (`test edi,edi; je next; comiss y; ja next; test edi,edi; jne found`, five sites, all four unrolled steps and the remainder loops): VisibleHintButton (tests the pointer again after the height check) compiles to the SAME code as HintVisible here (VC folds the second test: the loops use it now, 966, 415 insns either way), and `HintVisible(..) && Raw(0x48 + e*4)` folds too; the redundant test is what makes the game's loop bodies 9 instead of 6 instructions and is the main part of the 43-instruction gap; (2) the game has an EBP frame (`push ebp; mov ebp,esp; sub esp,0x58`, no `and`), ours is ESP-based; CONV_ALIGN_OBJ() did not give it (968); the game's CVec2 anchor/pivot are written through a stack bounce (`movss [ebp-0x28],xmm0; mov edx,[ebp-0x28]; mov [ebp-0x18],edx`) and the loop keeps three induction variables in stack slots ([ebp-0xc] = &kHintOrder[i], [ebp-8] = i-1, [ebp-0x10] = 10-i; `mov [ebp-0x10],10` is loaded into EAX, EDX and XMM0: e, j and limit start from one slot); (3) the game lays the right-aligned (size + pos) arm FIRST (`comiss 0.5,[scale]; jae left`), written `if (0.5f < scale && !(slot == 2 && flag)) {right} else {left}`: worse (991, skeleton 233 -> 285), reverted; (4) the right arm's second search computes `ref` and the limit inside the loop at the match (`goto` the limit expression), the left arm's second search computes the limit at the match too (`if (iVar4 == 0xb) limit = fVar2` after the loop): not tried)
Squeezes each visible hint's text sprite so it doesn't run into its neighbour: for every slot in
kHintOrder it finds the nearest visible neighbour (before it for right-aligned hints, after it for
left-aligned ones) and, when the text is wider than the room, scales it down about its anchor.
this=ECX (kept).

esc632 behaviour fix: e and j start at 10 (game `mov [ebp-0x10],0xa` at 0xD4CA7, then loaded into EAX/EDX
(and XMM0 for limit) before the loop). j is read by `j < 11` below on a slot-0 pass that skipped the
search loop, so leaving it uninitialised was undefined; 10 makes that test true, as in the game.

`int j, e;`
l3x: unset, as in the game: VC loads both from the stack slot that holds 10

m55x: the game's three loop values (i - 1, 10 - i, &kHintOrder[i]) are the compiler's own; it makes them only for a loop of
at most 100 basic blocks. The searches are therefore written out: `continue` past a hidden hint costs no block of its own.

`CFeSpriteDef *hint = Raw<CFeSpritePtr>(0x1C + kHintOrder[i] * 4);`
i8w: read again, not `slot`

n3x: the slot's text is `hint` in the whole left arm; the compiler reads it again from the slot at each site

`if (0.5f >= krHintScales[e])`
n3x: `hint`, as in the left arm

## 0x000D5180 CB3PromptsComponent::Slot0

FUNCTION: 0x000d5180 ?Slot0@CB3PromptsComponent@@UAEXH@Z (h3s MATCH 42 -> 0: SetImage's harness body no longer pins colour (33), the SetImage locals in the order colour, size, pivot, pos (2), g_fe_571364 / g_feUnitUV5576B0 defined in the harness (0). History: p567 harness build (was an MVP draft from the disassembly, mvploop8); esc476 1090 -> 67: both slide loops count with an unsigned __int64 (the game's add/adc + unsigned hi/lo compares; VC then unrolls the 11-loop x8 with a remainder loop and the 5-loop fully, 0x934 bytes both), SlideHint through a CVec2 copy, `lit == true` (cmp bl,1), t = 1.0 before the timer store; esc623 67 -> 42: the switch only sets a slideOut flag (AC for 2/5, true for 3/4) and the slide arms follow it as if/else (VC jump-threads case 3/4 straight into the then-arm, laid right after the AC test as in the game; the goto, case-in-if, label-after-default and duplicated-arm forms all kept the slide-in arm first); left: the SetImage locals: the game loads colour's 1.0 into xmm0 first and stores colour after the &colour push (tried: colour declared first 71, pivot split around colour 70, chained colour assignment 42; w30b: pivot, size, colour, pos 43, colour, pivot, size, pos 44; the game's load order is 0.0 (pivot.x), 1.0 (colour), 0.5 (pivot.y), 24.0 and the colour stores sink below the argument pushes))
Per frame (dt on the stack): when the bar shows the online hints (bit 6 / bit 36), a buddy message,
invite or game invite lights the notification icon (+0xA4) and plays the alert once per kind
(+0xB0..+0xB2). Then, in screen phases 2-5, the bar slides in (2, 5) or out (3, 4, or +0xAC set) over
0.4 s: every hint sprite on the bottom row (y >= 416) and its label follow.

`&g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);`
q3x: 0x5576B0 had a second name here, defined nowhere

## 0x000D5AD0 CB3PromptsComponent::Release

FUNCTION: 0x000d5ad0 ?Release@CB3PromptsComponent@@UAEXXZ (m2x 2 -> 0, MATCH: the second free's offset is written out too, behind an
equal-arm ternary, which VC folds after it has numbered the products: that gives the lea the game's base / index order. i4w 121 -> 2: the null test in FreeSpriteAtOffset's unlink, `layer * sizeof` at the first free of each loop; left: base / index order of the second free's lea, 150 forms. i1w 123 -> 121: no offset local for the first pair
(420 forms of the two loops and the free: none better); w49ai 179 -> 123: the layer is turned into a byte offset (`off = layer * sizeof(CFeHeapLayer)`, once per iteration inside the `if (a[i])`) and handed to FreeSpriteAtOffset, which adds it to g_feFade.m_texDict.m_layers + offsetof(blocks): the shift is shared by both frees and the +4 folds into each lea, size 0x2C2 = the game's, 249 insns both; left: a pure EBP/EDI swap (game layer=EDI, i=EBP; ours layer=EBP, i=EDI), the lea operand order ([off+base+4] vs [base+off+4]) and the entry pushes (all four at once in the game); tried w49ai: for-loop form (179), declaration order of i/layer (same), `unsigned __int64 i = 0` (132), `off + (char *)m_layers` operand order (same); older: the game keeps the layer in EDI with one shared layer<<4 temp (EDX) for both frees of an iteration and the 64-bit counter high half at [esp+0x18]; ours keeps the layer in ESI, shifts it in place and saves this at [esp+0x14]. p591: in the game `this` stays in ECX all along (never spilled) and the layer is homed at [esp+0x10] (copied `mov edx,edi; shl edx,4` per free, EDI then reused as the node temp and reloaded from the stack); 467 diff lines; tried: one natural form, m_active store before the layer load; esc413 (all 179 or worse): list as
&m_layers[layer].blocks or &((CFeHeapLayer *)(base + layer*16))->blocks in FreeSpriteLayer (179: ours still CSEs
layer*16+4 where the game CSEs layer<<4 in EDX and folds +4 per free with `lea esi,[edx+esi+4]`), FreeSpriteInLayer
(list before block) 215, m_layer read at each call 305; also left: the game pushes all four callee-saved regs at
entry, ours pushes ESI/EDI after the movsx)
// Frees every sprite block the widget holds: two arrays of 11, two of 5 and three singles, all in
the widget's own layer (the loop counters are 64-bit in the game).

m2x: both arms are the same product (no test is left): it only sets base and index of the free's lea, as in the game.

`FreeSpriteAtOffset(b[i + 5], a ? layer * sizeof(CFeHeapLayer) : layer * sizeof(CFeHeapLayer));`
m2x: as above

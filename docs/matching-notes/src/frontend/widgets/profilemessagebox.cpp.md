# Matching notes: src/frontend/widgets/profilemessagebox.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000D0860 CB3MessageBoxComponent::Func_D0860

FUNCTION: 0x000d0860 ?Func_D0860@CB3MessageBoxComponent@@ (i4x 27 -> MATCH: `text` read into a local that CONV_STACK pins; no parameter pinned. History: w3 coordinator: `__fastcall` on the header declaration, this definition and the saveprofile.kb.cpp stand-in (w2b's merge item) stays 27, with textId read from the stack and ECX pushed: reverted; esc590 30 -> 27: CONV_STACK(c) + the driver's call from an aligned NEED helper under a provider (the game's caller 0x7F1E0 is aligned; D0860 pads with push ecx) give the game's shape: one register param, four on the stack, ret 0x10, push ecx/pop ecx; but LTCG picks b (ECX) for the register, never textId (EDX in the game). Tried in esc590 (D0890 convention SAME): orders (a,b,textId,..) and (textId,a,b,..), CONV_STACK on b+c / a+c / b+c with a text local first (b+c: all five on the stack, ret 0x14), all-constant driver args like the game (0x8BD,1,1,0,0: still b=ECX, c=AL without CONV_STACK(c)); a register param seems to be chosen among b/c only; esc588: with Func_D0890's convention now the game's (this=EBX), 30: ours takes textId=ECX and c=EAX with three on the stack (the game textId=EDX, four on the stack, dead push ecx/pop ecx); CONV_STACK on a/b/flag/c (35) puts textId on the stack too; c is bool now; earlier notes: the game takes only the text id in EDX with all four other arguments on the stack (and a dead push ecx); we put two of them in EAX/ECX; tried: text id first/second/third/fourth/last, CONV_STACK on a/b/c, two leading dummy params, aligned frame in the driver; sv6_04: CallD0860 helper with ALIGN_PROVIDER (no change), dropping Func_D0890's CONV_STACKs (27), D0860 called from a plain noinline helper off HarnessEntry with no CVec2 (30, but then Func_D0890 takes this=EBX direct as in the game; the constant args 1,1 folded); suspect: our Func_D0890 takes this on the stack because of the CVec2 driver frame above it (R7d), fix D0890's entry first, then call D0860 from an unaligned helper with varied args; esc228: not a declaration order case: ours pushes `this` for Func_D0890 (which takes it on the stack, no `and esp,-16`, 925), the game's this=EBX/textId=EDX entry is D0890's EBX this passed through; fix D0890's frame first; best score 24)

i4x: the string is a local whose address escapes (the game's dead `push ecx` is its home), so VC reads it before
the other arguments; that alone gives textId = EDX and the other four on the stack.

esc44 wrapper (esc73): Func_D0890 realigns (CVec2 locals in its own body); its direct call of Func_D19F0 ->
FormatInt 0x589E0 -> WStrFormat 0x1B2FF0 took WStrFormat's EBX param (arg4) away in the whole program.

esc588: the game expands CFeTexDict::Alloc 0x1C6850 in Func_D0890's item loop and selection-bar block
(the first two Allocs stay calls) and CFeSpriteDef::SetupFontText 0x1C1B20 in the item labels (only
HudFontTextWidth 0x1C0F50 is called). TU-local copies of those bodies (render2d/batch2d FeMoveBlock / Alloc,
render2d/sprites SetupFontText).

f2d: the font and the text go through ONE pointer to the invSize pair (two named slot pointers stored the
font first; the game's inlined copy stores the text, then the font: 7 -> MATCH)

`PFN_FeSpriteDraw *drawSlot = &spr->draw;`
esc590: a named slot keeps the store before the 1/size divides

esc447: the bodies of Func_D1830 / Func_D1930 as __forceinline helpers: the game expands both in Func_D0890
(no call there) and calls them out of line from 0xD0D80 and the others.

## 0x000D0890 CB3MessageBoxComponent::Func_D0890

FUNCTION: 0x000d0890 ?Func_D0890@CB3MessageBoxComponent@@
f2d 7 -> MATCH: MsgBoxFontText stores the font and the text through one `void **slots` pointer to invSize.
(formerly NONMATCHING w3d 10 -> 7 (permuter 540 s): the text-box block nested as `if (mode != 5) { if (mode != 6) {..} }` and tpos.y assigned after tpos.x (stores x, x, y as the game); left: the label's text store before the font store (a swap in MsgBoxFontText: 185 again); esc590 29 -> 10: the draw store through a named pointer local in MsgBoxFontText (`*drawSlot = draw`, like the font/text/1-over-w slots; the plain member store was sunk below the 1/size divides, and that also swapped XMM4/XMM5 for 30.0/320.0 in the loop: 29 -> 15), the text-box pivot/pos written member by member (pivot.y first, pos.y, pivot.x, pos.x: 23 -> 18, with the draw slot 10). Left: the game stores the label's text before the font (every text-first form: 185, the font gets spilled across HudFontTextWidth and the store sinks; tried direct casts, declaration orders, a text copy local), and pivot.x/pos.x/pos.y store order after the pushes (game x, x, y; ours y, x, x; `float ty` first 13, x-x-y 23, x-y-x 16). Permuter 900 s at 29 found nothing. esc588 731 -> 29, conv SAME (this=EBX, flag=CL, four on the stack, ret 0x10). Fixed: the game expands CFeTexDict::Alloc in the item loop and the bar block (TU-local MsgBoxAlloc; the first two Allocs stay calls) and SetupFontText in the labels (MsgBoxFontText, only HudFontTextWidth called): that was the missing 0x135 bytes; wide is a bool (byte test), panelFlags = 0x1B set at the top, `size` assigned (copied out of the return slot), Func_D19F0 returns int (no movzx), +0x70 is a CVec2 store, the text-heap bump `t = g; g += n`, returns true (`mov al,1`); in the driver: unaligned direct callers (this=EBX), g_graphicsManager.m_font escaped, SetupTextBox stand-in with the game's write set. Left: XMM4/XMM5 swapped for 320.0/30.0 in the loop, the label's font store after the text store and the draw store scheduled earlier in the game, the text-box pivot.x stored after the pushes; tried: text-before-font with direct casts or named slots (frame +0x10), direct casts (39), tpos before tpivot (53). Before: p590 frame/this-on-stack notes; mvploop8 draft)
Lays out the message box: mode (+0x90) 0 = text only, 1-4 = text and choices, 5 = choices only, 6 = save
slots. The panel goes to +0x88, the text sprite to +0x8C, one label per item to +0x38.., the bar to +0x4C.

`CVec2 tpivot;`
esc590: member by member (the game stores pivot.y before the pushes)

`tpos.y = Raw<CFeSpriteDef *>(0x88)->pos.y + krBoxStatGap;`
w3d (permuter): x, x, y store order

## 0x000D0D80 CB3MessageBoxComponent::Slot0

h9w 346 -> MATCH (~410 builds over hand-written alternatives; older history in docs/research/batches/w32f.md and
w51c.md): signed ints for the cursor compares and loops (`Raw(0x50) >= 0`), the pulse through MsgBoxPulse and, in the
3/4 loop, through the sprite's draw data; `t` declared per case; one function-scope `i` for the loops of cases 5 and
3/4 (it puts the unrolled loop's counter in the slot case 2's clamp uses).
FUNCTION: 0x000d0d80 ?Slot0@CB3MessageBoxComponent@@UAEXH@Z
Per frame (dt on the stack). Phase 2: the items slide in from the left one after another, the bar
follows. Phases 3/4: (once) every label is laid out again with the selected one highlighted; the
items fade with the transition and the selected one pulses. Phase 5: a cursor move re-lays the old and
new labels (and plays the move sound), and the selected label pulses for 0.4 s.

## 0x000D1440 CB3MessageBoxComponent::Release

FUNCTION: 0x000d1440 ?Release@CB3MessageBoxComponent@@UAEXXZ
esc160 / f41e: the entry `push edi` is the pad of an aligned-entry NEED function (it keeps the three Free calls
8-aligned). Release itself held a deleted 8-aligned object: all 29 game callers call it aligned and 8 pad for
it, while CFeTexDict::Free 0x1C68C0 is not W (a dead double there costs 14 link MATCHes, relink f41e_r1).
CONV_ALIGN_NEED here: whole-program link 19 -> MATCH, 0 lost (relink f41e_r2).
Slot 1: gives the box's sprites back to the layer heaps. The three pointer fields at +0x88/+0x8C/+0x4C
go through the out-of-line FeFree; the item sprites (+0x38..+0x48) are freed by its inlined copy.

## 0x000D1830 CB3MessageBoxComponent::Func_D1830

FUNCTION: 0x000d1830
(the same body as MsgBoxItemLabel above: written out, as calling the helper cost the match, 0 -> 18)

## 0x000D1930 CB3MessageBoxComponent::Func_D1930

FUNCTION: 0x000d1930
(the same body as MsgBoxSelBar above, written out for the same reason: 0 -> 27 through the helper)

## 0x000D19F0 CB3MessageBoxComponent::Func_D19F0

FUNCTION: 0x000d19f0 ?Func_D19F0@CB3MessageBoxComponent@@QAEHI@Z (MATCH i8x 30 -> 0: the driver escapes g_saveSpaceNeeded as the link does (the second loop's ESI / EDI: 30 -> 10), then the empty arm's plain `ok = true`; before: i7x 30 unchanged: the second slot loop storing through items[i] gives 24 here but 10 -> 26 in the whole-program link, not kept; i5x 223 -> 30, ~2,600 builds: `return mode ?
count : 0` for the masked count; the {cursor, count} pair stored through a helper; mode 5's third text stored in each arm;
the first slot loop as if / else-if / else with the label formatted in both arms through one function-level `n` and
`ok = slot.profile.empty` in the empty arm (the game stores the constant 1 there: written as `true` VC takes the zero
register away, 239); `for (i = 0;` in both loops on one `i` initialised at the top (`for (; ..)` in the first: 239).
Left: that `ok` store, and label / item in ESI / EDI in the second loop (game EDI / ESI; 250 declaration and helper forms).
Older: h18w 292 -> 223: the second slot loop's empty arm first; h11w 329 -> 292: the second slot loop formats the label in both arms instead of a goto, and stores profiles[i] first; other goto-free forms of the first loop were no better; older: w60b 374 -> 360: the function-scope `int i = 0;` is initialised at the top and the first slot loop continues from it (`for (; i < kNumSaveSlots; i++)`, the second keeps `i = 0`): VC then forms the zero register at entry (`xor edi,edi`: cur = 0 is `mov [esp+0xc],edi`, as the game's `mov [esp+0x10],ebx`), which the old `int i;` form never did; left: the register choice (zero in EDI, this in EBX, 1 in ESI where the game has zero EBX, this ESI, 1 EDI), `saves == 0` is still `test eax,eax` (the game `cmp eax,ebx`), loop 1's `i` is a stack slot [esp+0x14] shared with `count` (VC folds i == count == 3 after the loop; the game keeps both), and both loops keep `ok` in a stack byte (the game: BL in loop 2); tried: `for (; i ..)` in BOTH loops 355 but 257 insns vs 264 (the game re-zeroes loop 2), declaring i before count/cur (360, same); w51c 375 -> 374 (one function-scope `int i` for both slot loops, f35a): the cause is the web order, not statements: in the game EBX holds the constant 0 from the prologue (`xor ebx,ebx`; cur = 0 is `mov [esp+0x10],ebx`, `saves == 0` is `cmp eax,ebx`) and that register IS the first slot loop's `i` (`mov eax,ebx` = Validate(i), `lea ecx,[ebx+1]`, `inc ebx`), EDI holds the constant 1, ESI = this is the walked item pointer in both loops and `this` is reloaded from [esp+0x34] after them; ours keeps this in EBX through the loops, has no zero register and spills i to [esp+0x18]; the second loop's `ok` is BL in the game (i in [esp+0x1c]) and a stack byte in the first loop (ours: [esp+0x30] in both); esc588: returns int (the game's caller pushes EAX with no movzx); esc567 382 -> 380: the driver no longer escapes &g_saveJob.m_clustersNeeded (tools/escprune.py);structure and per-case stores match the game but register homes differ: the game keeps constants 0/1 in EBX/EDI and `this` in ESI (clobbered as the item pointer in the slot loops, reloaded from the stack slot after), ours keeps this in EBP, 1 in ESI, no zero register and spills the slot index; tried: int vs ushort count/cur, sel<=1 compare, CONV_STACK_THIS, goto-shared FormatInt tails)
h9w 360 -> 329 (~580 builds): declarations cur, i, count; the menu item through a reference in both slot loops; mode
5's third text through MsgBoxPickText. The zero is now in EBX as in the game; left: `this` / the constant 1 in ESI / EDI (ours EDI / ESI), and `ok` in the dead
parameter slot of `sel` where the game gives it a frame byte. No gain: CONV_STACK(sel), a counter per loop, the loops
as inlined members, the item set-up through a helper.
Fills the item table (+0x10, 8 bytes per item) for the box's mode (+0x90): the button labels,
or, for the save-slot lists (mode 6), one entry per slot. Returns the item count (0 when the
widget has no mode); the initial selection `sel` is clamped to the item count and stored at +0x0C.

`if (((const char *)&g_options)[0x3F])`
i5x: a store per arm

`if (slot.profile.empty) {`
h18w: the empty arm first (292 -> 223)

## 0x000D1E10 CB3MessageBoxComponent::Func_D1E10

FUNCTION: 0x000d1e10 ?Func_D1E10@CB3MessageBoxComponent@@QAE?AUCVec2@@PBGH@Z
MATCH w2b (permuter 13 -> 0): explicit parentheses `(g_fe_5710B8 * 2.0f) + x` (VC keeps an explicit grouping: without them 13), the case-0 box through the raw member with a function-scope `unsigned long` offset variable for the size.y re-read, case 5 as the chained store `Raw<float>(0xF4) = y = g_fe_5710B8`, case 6 `f = a*2; f += 5 * g_fe_5710B0`, default `(n - 1) * k` int-first. Was NONMATCHING esc296: game layout = default case computes f then falls into the rows tail at 0xD1ED4, case 6 computes f and jumps back into it (xmm0 = B8, xmm3 = 2.0 shared); a goto into the default's rows block (88) and a re-read sprite pointer / B8 local (19) don't help; convention, frame and every call match; only instruction order differs in the float tails: game loads 2.0 before the sprite pointer and keeps f in XMM1 across the shared rows tail of cases 6/default (cvtsi2ss after the mulss in case 6), ours loads ecx first and orders cvtsi2ss first; tried: operand swap in case 6 and case 0, f split into two statements either order (all score-neutral), goto-shared tail (worse), sprite-first locals; suspect: the original shares the 6/default tail through a phi the duplicated tails lose, or an inline helper; best score 19)

`unsigned long boxOff;`
w2b: function scope (a block-local copy scores 13 against this form's MATCH)

w2b (permuter 13 -> 0): the box through the raw member, its size.y re-read through an offset variable

`y = (krBoxStatGap * 2.0f) + Raw<CFeSpriteDef *>(boxOff)->size.y;`
w2b: the parentheses matter (explicit grouping kept)

`Raw<float>(0xF4) = y = krBoxStatGap;`
w2b: chained assignment (the separate `y = ..; store y` is 13)

esc489: Func_D2020 is compiled everywhere now (was B3_MVP || B3_FINAL_DRAFTS: its harness build gave
this=EDI/pos on the stack, ret 4, which cost Func_D1660 0xD1660's MATCH). Its convention (this=ECX copied to
EDI, pos=EAX copied to ESI, caller-pop) needed (1) the record pointer and box centre computed after the
ED140 call, the params pointer `&Raw(0x70)` re-taken at each use, rolled do-while line loops (the unrolled
`for` kept a zero byte in EBX and spilled rec: no register left for pos), and (2) the harness callees with
the game's conventions (harness/frontend/widgets/profilemessagebox.callees.cpp: the real Func_ED090 body,
FromSeconds/ToLocalTime, ApplyProfile/ED6C0/SetupAnchoredRect stand-ins). Earlier (mvploop94, p568) tried:
plain 4-float/8-byte locals, early `this` uses, no 16-class locals, ALIGN_NEED stand-ins for ED090/ED6C0.
A styled table cell as the stat rows build it (CFeStyledCell of sprites.cpp: colour +0x20,
pivot +0x30, height +0x40, font +0x44, text +0x48, style +0x4C; 0x50 bytes).

m23w: the statistics table inside CB3MessageBoxComponent (+0xF8..+0x5E0), as Func_D2020 fills it.

esc44 wrappers (esc72): Func_D2020 realigns (the CVec4 colour copy); its direct calls into FormatThreeNumbers /
FormatTwoNumbers -> WStrFormat took EBX (WStrFormat's arg4) away in the whole program.

esc600: IntToWStr written in an inline candidate. The aligned Func_D2020's two direct calls took IntToWStr's dst
out of EAX for the whole program (sublink string/wstring + this TU; the game keeps EAX). Same rule as worldtime's
RaceMsgDigits (esc598); 0xD2020's harness score 1323 -> 1316.

w32f: the game expands CB3TableComponent::Func_ED090 (flags 2) inside Func_D2020 (0xD274C..0xD29AC) and keeps the
out-of-line 0xED090 for its other callers: a TU-local forceinline copy of the body (the w32c rule).

0x1C6850 CFeTexDict::Alloc and 0xFAD30 CFeSpriteSetup::SetupPanelEx are expanded inside Func_D2020 too (the
other callers keep the calls): TU-local copies of the bodies.
h7w: the layer comes in as a pointer (`m_layers + layer + 1` folds into the game's `lea edx,[edx+eax+0x14]`).

`CVec2 *inv = &p->invSize;`
h7w: the sprite's data slots (+0x20..+0x2C) through one pointer

## 0x000D2020 CB3MessageBoxComponent::Func_D2020

h7w 403 -> 40 (template climbs, ~1000 builds): one FormatTwoNumbersW call per plural form (VC merges the tails), the
line loops walked from the extent, the digits cursor taken straight from the member buffer (no eventsText local) with
the sign after the negation, the panel block's Alloc taking the layer by pointer and its data slots through one
pointer, pivot before anchor. Left: the table descriptor stores (+0x108..+0x114, +0xF8: the game spills the +0xF8
pointer before storing through it) and the cell record pointer's base (+0x170 in the game, +0x16C in ours).
FUNCTION: 0x000d2020
m23w 30 -> MATCH: the table and its records as typed members, cells[row][column] and text[column][row] (header and loop
exact, 83: only the registers of the text loads left), and the equal choice on the timestamp for those registers.
Older notes: (m22w 30 unchanged, 47 builds; not applied, 6: the header is right with the cells store in equal arms on `(int)cols > 0 && (int)cols > count` (build/agent_m22w/s/n2.py "d"); left: the value cell's lea and `style = 0` against the first draw store. m20w 30 unchanged, 27 builds: header addresses and registers right with the origin copied in equal arms, its spill store then 2 rows late (14). m15w 30 unchanged, 47 builds on m10w's 8 form: the two column / cell addresses change places (10) or
registers (8), never both; the row's constant goes to EBX with the pointers named (34-36). m10w 30 unchanged, not applied 8 (24 builds): m9w's form with the cells' address taken before the columns' and
`value->style = 0` after label.data; left: those two leas swapped (game columns EAX first, then cells ECX, count EDX), the style store one row off. m9w, not applied, 10 (75 builds): -1.0f read from g_k3B16C0 into `m`; lines in a local, the +0x108 store, count in a local; the cells' then the columns' address in equal arms on `rec`; a BLOCK_BORDER; the stores +0x10C, +0x110, +0x114; CVec2(m, m) at +0xF8; 5 and 2; and `stamp ? stamp : stamp` as FromSeconds' argument (101 -> 18: turns the scratch registers of everything after it). Left: the two leas in swapped order, `value->style = 0` two rows early. m2x 32 -> 30: the row's record through one named pointer; the header's stores: 60 forms, 37-163; i7x 38 -> 32, ~900 forms: the cells' draw records as an indexed array of label / value pairs; left: the table header's four stores; h14w 40 -> 38, the link's score: g_feFade.m_white defined in the driver; older: w53d 497 -> 493: the two minus-sign writes go through MsgBoxPutMinus, `UTF16 *e = cursor++; *e = g_minusSign;` (the w53b SetV form; `e = cursor; *e = ..; cursor = e + 1` is 497, the plain `*out++ =` 497); left: the game stores through the copied cursor and bumps it in place (`mov eax,esi; neg ecx; mov [eax],bx; add eax,2`), ours stores through the base and writes `lea eax,[ebx+2]` (the base copy-propagates into the arm); w52f 541 -> 497: (1) the (-1, -1) descriptor pair is `Raw<CVec2>(0xF8) = CVec2(-1.0f, -1.0f)` (the game builds it in a stack temporary and copies the dword pair; two float stores were 541 -> 511); (2) in the two rolled line loops the `extent` store is written first (511 -> 497; the game's walked pointer is based at +4 = extent, `[eax-4]`/`[eax]`/`[eax+4]`, ours still at +0: no ordering of the three stores moved the base: flag-first 513, rev 508, off/flag/ext 515); w49w re-measured 541 under the faithful stand-ins (w49t SetupAnchoredRect real body), no change kept: re-tested the five
block-scope pivot/at message locals as two function-scope locals (541, same code), panel size/anchor/pivot declared pivot-first (559), the time-format
ternary as an if/else local (541, same code), rec6[2] = label stored first (544; the game anchors the record pointer on rec6[1]) -- the layout left is
frame slots (game hidden/date 0x20, message at 0x30, selected 0x40; ours message 0x18) and register homes (the game frees EDI/ESI after the last `this` use and
uses ESI as the zero register in the panel block). Older: w32f 1305 -> 550: TU-local __forceinline copies of Func_ED090, CFeTexDict::Alloc and SetupPanelEx (all three, or 0xD0890 loses its MATCH), the message line expanded at its five sites, the time-format text id as a nested ternary argument, medal count with separator 0 (behaviour fix, docs/research/batches/w32f.md); left: register homes, slots, moved rows. Earlier: esc489 2350 -> 1321, un-guarded, conv SAME (this=ECX, pos=EAX, caller-pop), 0xD1660 stays MATCH. Left: the game expands Func_ED090 here with CFeTexDict::Alloc and SetupPanelEx inside it (0xD274C..0xD29AC), ours calls ED090; the five cell records are a rolled pointer loop in the game (`dec esi; jne 0xD2630`), ours unrolls them; frame 0x44 vs ours 0x68. MVP draft from the disassembly (mvploop94): the panel behind the rows is the inline body of CB3TableComponent::Func_ED090 (flags 2) in the game, called out of line here; structure, callee set and stores follow the game, order and registers untuned)
The message / statistics box of the profile screens (this=ECX, pos=EAX; slot `pos`): for an empty,
unreadable or no-space slot just the message line (text ids 0x22C4, 0x220, 0x22C8); otherwise the
slot's profile statistics: name, date of save, playing time, events unlocked, gold medals, as
five label/value cells in a two-column table (descriptor at +0xF8, lines at +0x118 / +0x154, cell
records at +0x16C) with a panel behind them.

esc489: the record pointer and the box centre after the ED140 call (the game computes them there,
0xD206A; computed above it, pos was read once and went to the stack: this=EDI, pos [ebp+8], ret 4).

Plain (unaligned) pairs: the game's function holds no 8-aligned object (only the 16-byte colour
copy), and an aligned CVec2 here would put FormatThreeNumbers/FormatTwoNumbers into alignment
mode and re-home WStrFormat's EBX argument (R7a).
w32f: the game expands the message line at each of its five uses (own pushes per arm, the tails shared
by cross-jumping).

`SStatView *v = (SStatView *)this;`
m23w: the table through its real members

`v->table.maxSize = CVec2(-1.0f, -1.0f);`
w52f: a pair copied from a temporary (541 -> 511)

m23w: ONLY FOR THE MATCH: two equal choices. They are folded away, but move EAX/ECX/EDX on by one for the table
text loads below (83 without).

Rolled loops over the {offset, extent, flag} lines, walked from the extent (the game's pointer is based there,
0xD23E0 / 0xD2400; h7w).

`int events = g_calculatedData.NumAllEventsUnlocked();`
q36x: 0xD25A2 loads 0x44D15C, 0xD25A7 0x44D160, in every link

Five label/value cell pairs and their draw records (label at +0x1F0, value at +0x380).
esc489: the game keeps this loop rolled (`dec esi; jne 0xD2630`); a do-while with walking pointers
scored 1437 against the unrolled for's 1321 while ED090 is still called out of line (re-try after that).
m23w: the records as two-dimensional arrays (cells[row][column], text[column][row]): the loop is then exact.

## 0x000D29C0 NewestSaveSlot

FUNCTION: 0x000d29c0 ?NewestSaveSlot@@
h7w 104 -> MATCH: every arm returns its own result (VC merges the two slot-0-vs-2 tails into the middle one, as
the game), `empty` before `stamp` in the fill loop, and slot 0 vs 1 through NewerSlot. History: esc412 170 -> 104: the `if (empty[0])` arm first (the game's fall-through after `test dl,dl; je` is the slot-0-empty case; ours had `if (!empty[0])` first: 110), stamp stored before empty in the fill loop (104; two loops 108); left: the game places the shared `stamp[0] < stamp[2] ? 2 : 0` tail in the middle (after the empty[1] arm) and the !empty[1] arm's `ja` jumps back into it (esc33 late cross-jump): writing that arm as `if (!empty[2] && stamp[2] > stamp[1]) return <same>; return stamp[0] < stamp[1];` gives the game's block order but the two copies differ by register (ours `cmp esi,[esp+0x14]` vs `cmp esi,eax`), so they do not merge (112); and register homes of the unrolled fill loop (game: empty[0] DL, stamp[0] EAX, stamp[1] ECX, empty[2] BL (EBX pushed), empty[1]/empty[2]/stamp[2] at [esp+1]/[esp+2]/[esp+0xc]; ours pushes EDI instead of EBX and keeps empty[1] in CL); earlier: the game spills the slot 1/2 empty flags and slot 2 timestamp to the stack and tests slot 0 first; ours reads all three first and orders blocks differently; tried: bool locals, arrays, struct array, Ghidra shape, three find-newest loops)
Which of the three save slots holds the newest profile (0 when none is in use): flags are
"slot empty", the timestamps break ties towards the lower slot.
f42i (104, no change; 26 variants): the game's fill loads ascend (empty0, empty1, stamp0, stamp1, empty2, stamp2)
and keep stamp0 / stamp1 / empty0 in EAX / ECX / DL, the rest in memory; ours loads stamp2 first. The loop is
needed (six explicit statements, any order: 134-141); counted down 126-131, do/while 164, unsigned index, a slot
walker, a slot pointer in the body, char flags, output pointers 104, empty stored first 110, two loops 108.

## 0x000D2B90 FormatTwoNumbers

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

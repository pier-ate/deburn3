# Matching notes: src/frontend/widgets/widgets_007.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "core/rdataconst.h"`
g_k3A1248 (pi/180: the game reads the .rdata object, esc208)

`static const UTF16 kEllipsisText[] = { 0x2026, 0 };`
at 0x00398608 (C_vt_003ABF04.cpp has its own copy; static since q24x: two extern ones were one in the link. "at": tools/datadefs.py takes `// 0x..` for the address of the name, which is the other one's)

(q28x) The sums below stand in this order because the compiler loads the second term of `a + b` first in a start-up function.

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

## 0x000E9DA0 C_vt_003AB520::Setup

FUNCTION: 0x000e9da0 ?Setup@C_vt_003AB520@@QAE_NHHHHHH@Z (h13w 6 -> 0: the driver escapes g_textBank, as in the whole program; older: h11w 205 -> 6: the root through FeAddRootInline, `second` and the case-4 child read back from the widget, labels[6], the row's y and colour named before the anchor, stores in the order a, mode, b, f, mode; left: in the mode 3/4 loop the game stores the label sprite before it loads g_textBank (about 25 forms of the two statements, AssignRef included: no change); older: f43i 217 -> 205 (CONV_EXPOSE(useHeap): the parameter is read from its slot as the game; f43i exposure sweep); w52g 302 -> 263: returns bool true as the game (`mov al,1` at 0xEA1FB; the `Setup` decorated name carries the return type, `_N`); w52b 516 -> 302 (insns 287 vs 300): the switch cases in the game's layout order `case 4 (falls into) case 3, case 0, case 1, case 2` with modes 1 and 2 as TWO copies (the game has separate row loops, label tail cross-jumped): 516 -> 261; harness: g_2dTextDraw moved to widgets_007.rdata.nogl.cpp with stub entries (the game reads [0x3A7AE0] per label; a /GL zero table folded to `push 0`): 261 -> 302 (truer, more rows to align). Left: the game returns true (`mov al,1` before the epilogue: the declaration in the shared header is void; the callers ignore it: merge item), mode in EDI + constant 4 in ESI (`cmp edi,esi`, `mov [ebx+0x60],esi`) where ours homes mode in ESI and 1 in ECX (`mov ecx,1; mov [ebx+0xa],cl`, shared with the 0x10C store: a char-typed 0x10C store did not change it), frame 0x64 vs 0x54, the root's `list = &parent->kids` in EDX with pos stores first (ours: heap in EDI, [eax+0x44]); tried: label polarity `i == sel ? selected : unselected` (302 -> 300 with the table, but the colour loads reorder), `spr` declared next to the call (same). w50i tried: the label loop's SetupFontText anchor / pivot as expression temporaries (const CVec2 & wrapper): 516 -> 527, reverted; t7 547 -> 516: the root's pos/size written as four scalar floats (CVec2 assignments bounced them through the stack: -28) and `colour.w = 0.0f` before the copy into the root (the game stores xmm1 over the copy's w at 0xE9E69; behaviour fix: the root's alpha starts at 0); the FeAddChildInline helper (moved above Setup) gives the same code as the open-coded pop (516 both). NOT the w38 double-store pattern: the game has ONE 8-float group here. Left: the game keeps `list = &parent->kids` in EDX (`lea edx,[eax+0x40]`, then [edx+4] for list->used) and parent in ESI, ours folds [eax+0x44] and keeps this in EDI/frame 0x64 vs 0x54; earlier text: first compile only: frame 0x64 vs 0x54, this in EDI/constant 1 in EBX where the game has this in EBX and loads the four camera-target dwords after the two byte stores; tried: nothing beyond the Ghidra-shaped first draft; return value not verified (game may return 1 in AL))
Builds the selectable list for `mode`: the root node, the bar and label sprites per row (0 and 3/4:
four rows, 1/2: one row; mode 4 also a second root with the goal slot) and the row labels.

`CONV_STACK_ASM(mode);`
esc693: the game reads mode from [ebp+0xc] (all seven on the stack, ret 0x1C); the whole-program link took it in EAX (0x70B40, 0x80730, 0x809D0)

`CONV_EXPOSE(useHeap);`
f43i 217 -> 205: read from its slot [ebp+0x1c] at 0xE9E78

`return true;`
w52g: `mov al, 1` at 0xEA1FB

esc683: the goal-pick cue through an inline candidate. Slot0 is an aligned frame; its direct call took FindSound
0x1C9E50's id out of EBX for the whole program (hubscan depth 2, with audio_012). esc568's rule.

## 0x000EA220 C_vt_003AB520::Slot0

FUNCTION: 0x000ea220 ?Slot0@C_vt_003AB520@@UAEXH@Z (h15w MATCH 23 -> 0)
h15w: no local for the stepped time, the member at every use: the outro's product is then formed in place (6).
AL / EDI in front of FindGoalSlot = that function's parameter order, (req, cur, key, plain) (0).
f5d (32 -> 23): (a) the three angles multiply by pi/180 in a statement of their own (`angle *= g_k3A1248`): in one
expression VC moves the const object in front of the other factors (ours x*k*g*720, the game x*g*720*k; the
address mask hid it, the score did not change for the two in-place chains: 32 -> 28 from the outro's);
(b) `old` holds the time before the step and `t = Raw(0x100) + dt` re-reads the member: old then has two
references and takes XMM4 after hi (XMM3) (28 -> 23; `t = old + dt` 28, `t = Raw; old = t; t += dt` 25 with the
load in XMM0, store-then-re-read 31). Left: the outro's `t * g` (game multiplies XMM0 in place, ours loads g into
XMM1 and multiplies by XMM0; same with `g * t`, `t *= g`, a re-read of +0x100, a DegToRad/CosWave forceinline
helper, one `angle` for both arms (35)) and the al/edi load order before FindGoalSlot (a `plain` local: same).
esc528 (52 -> 32): the frame time read into a `dt` local before t (the game adds [ebp+8] as a memory operand to a
copy of t: 52 -> 35); the two limits in `lo`/`hi` locals loaded where the game loads them (35 -> 32). Left: t in
XMM4 / hi in XMM3 (ours swapped), the al/edi load order before FindGoalSlot, the outro angle (the game multiplies
nt in place by g, 180, k; ours copies g into XMM1 first). Tried esc528: hi declared before the test, no lo local,
`nt < g_fe_571ADC`, outro angle as g*nt / split / re-read of +0x100, t declared after sel (all same or worse).
esc410 (145 -> 52): the bar colour stores index the sprite pointers from `this` (`lea edx,[ebx+ebx*2+0x21];
mov eax,[esi+edx*4]`: the 0x84 displacement folded into the index, which a struct/array access off a
this+0x80 base never produces) 145 -> 110; `char cur` (the game tests `cl` and compares `movsx edi,cl`)
110 -> 107; the goal-met scan in index form (the game's two induction variables come from
g_calculatedData.m_targetMet[n * 5 + i], not a pointer walk) 107 -> 100; the outro's size CVec2 built before the pos
store 100 -> 52. Left: t in XMM4 vs ours XMM2 (limits XMM2/3 vs XMM3/4), the al/edi load order before
FindGoalSlot, and the intro angle copies g into XMM1 (`nt * g * 180` gets nt*g first only as
`angle = nt; angle *= g;`, still a copy). Tried here: flat bands[band*3+1] off a this+0x80 pointer (folds,
145), `nt = t + dt` (same), `g * nt * 180` (same).
Structure, calls, jump table, frame class and the band/sprite loads agree; differs in XMM homes (the game
keeps the old time in XMM4, the two limits in XMM2/XMM3 and loads the frame time as a memory operand;
ours XMM2/XMM3/XMM4 and loads it first), the frame is 0x28 vs 0x24 (f lives at [esp+0xc] in the game),
the bar pointer is loaded after f's store in the game, and the goal-met scan keeps two induction
variables (ecx, eax) where ours indexes [eax+ecx]. Tried: .v colour copies (fixed the out-of-line
operator= calls), real FindGoalSlot leaf stand-in (fixed XMM5 zero and EBX band), layer/char locals,
nt = t; nt += dt, pointer-walk scan.
f18a (23, nothing moved; 15 forms, every one 23): outro angle as `angle = t; angle *= g; ..`, `t * g` then two `*=`,
`t * (g * 180)`, a by-value OutroAngle(float) helper (expression and in-place forms), v reused as the angle, a `d`
copy of t shared by both arms, g_fe_571B20 declared block-scope after t (symbol order is not it); FindGoalSlot's
arguments through key / from / plain locals in every combination, `sel` reused, a `next` result local. The game's
four FindGoalSlot sites load AL and EDI in different orders (0xE9F2F, 0xEBF1C: EDI first), so that row is scheduling.
Per-frame update (slot 0; `arg` is really the frame time, a float on the stack). Phases 0-4 only set
the backdrop alpha; phase 5 animates the goal list: the intro tween of the selected band, the
cue and goal-slot pick when it ends, and the outro pulse when no band is selected.

`CVec2 size(w + 1.0f, w + 1.0f);`
matching: built before the pos store (esc410)

Frees a node's children, then the node itself from its parent's list (FeFreeRootSprite's body).
FreeChildren's own body is written out, as in the game (i5x: the whole-program link calls the real one
out of line; the same helper as in C_vt_003AB4D0.cpp and C_vt_003AB578.cpp).

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push

vtable 0x3AB4A8: slot 0 is the shared nop (CB3GameMode::NopArg 0x249B0; frontend/widgetmgr.cpp since p5x), slot 1 is Func_ED140 itself.

b4x: vtable 0x3AB4A8 slot 1 is 0xED140 itself: one function under two names (the port defines a forwarder, port/gamegaps).

## 0x000EA640 C_vt_003AB520::Release

FUNCTION: 0x000ea640
MATCH i5x: i4w's null test in the root node's unlink. Older note (4 regalloc in the root node's unlink: game loads list->heap into ECX then EDX, ours EDX then ECX; the trailing zero stores as a k<5 loop fixed pop edi placement; tried: count local vs reload, nested row loops, node->parent direct vs list local, freeList local, forceinline FreeRootNodeInline helper, plain inline helper, head local for list->heap->freeList (all 4), list declared before block (24); suspect: tie between ECX/EDX for the two heap loads (esc149: the same tie in 0xC3620, 0xB5AE0, 0x1C9DE0; a real FreeChildren body did not move 0xC3620); esc156: a second driver site (the game's four all pass this = 0x555A88): unchanged; esc318 class: scratch-register tie only (4 regalloc rows, the free-list push shared with 0xC3620/0xB5AE0/0x1C9DE0); esc563: still 4, the class is documented at 0xC3620 (game heap register = the else arm's next temp, ours EDX when the list is callee-saved; 10 game sites, none matched); f2d: 15 more helper forms tried on the twin 0xF0910 (its note), none moves the tie; best score 4)
Slot 1: frees the list's sprites (two with the out-of-line FeFree, the rest inlined), the row
pointers and the root node's block, then clears the node pointers.

## 0x000EA9B0 C_vt_003AB520::SelectNext

esc44: FeListScroll (0xEAC60, this=ESI) is called through a wrapper that holds no aligned object, so
the realigning Select does not push its `this` onto the stack.

h1j: one bar sprite of the list: its selection flag (kept in invSize.x), box, colour and draw callback.

## 0x000EAA10 C_vt_003AB520::Select

FUNCTION: 0x000eaa10 (h1j 55 -> MATCH: SetListBar called in both arms with every argument, the sprite and the row's y included, written out in each; VC hoists the common parts, and the doubled uses give the pitch, 120.0 and FeDrawListBar the game's registers. One arm's expression in a local: 44-64. History: f39d 123 -> 109: the unselected bar width is the .data float 0x4084B0 (g_fe_4084B0, 256.0), loaded at 0xEAB06, not a literal; esc571 136 -> 123:both invSize flag stores through a named `int *` local (esc569's punned-store form; the first alone: 131). Before: structure, frame (and esp,-16; 0x48), clamp, loop and tail calls right; the game hoists 571B44/571AEC/120.0/571AD4/32.0 into xmm3-7 and keeps 0xF9850 in ESI with `index` written back to [ebp+8] and ebx as scratch, ours reloads the constants per iteration and keeps index in EBX; esc399: the harness convention verdict says FeListScroll 0xEAC60 (this TU) comes out this+cur on the stack (ret 8) where the game has this=ESI, cur on the stack (ret 4; the game's only caller does `mov esi,edi; call`): fix 0xEAC60's convention first, it changes this function's tail and register pressure; tried: CONV_STACK(index), zero pivot as loop-local CVec2 vs shared, `anchor - zero * size` temporaries vs named off, draw callback in a local, un-escaped constant globals in the driver; esc541: left/pitch/120/32 as locals before the loop 150 (hoisted, but before the count guard: the game's are loop-invariant hoists after it, and ours does not hoist even the 120.0 literal), the three globals file-static 137)
Clamps `index`, un-highlights the old row, re-lays every bar sprite (the selected one at its own width,
the rest 256 wide), repositions the scroll panel and highlights the new row.
f42i 103 -> 55: (1) the panel size's else arm is ONE CVec2 copy of the pair at 0x571BD0 (the game's `mov eax,[g];
mov ecx,[g+4]` + two stores), the if arm reads its .x: g_fe_571BD0 is a CVec2 now, not two floats (103 -> 60);
(2) the 256.0 at 0x4084B0 is the .x of a .data CVec2 {256, 40}: read as a struct member it stays a load inside
the loop as in the game (a plain float was hoisted and took the register of the 120.0 literal): 60 -> 55.
Left at f42i (closed by h1j's SetListBar): the game keeps FeDrawListBar's address in ESI (ours stores the immediate), so `index` is spilled to [ebp+8]
around the body's dword copies (EBX scratch, ours ESI), and x / 32.0 sit in XMM7 / XMM6 with the pitch / 120.0 in
XMM4 / XMM5 (ours 5 / 4 and 6 / 7). No change: `s->draw = FeDrawListBar` without the local, draw declared before
x or assigned separately, no CONV_STACK, a `sel` copy of index (55); the draw store in each arm or before the
colour 58.

`size = kLapFrameDimensionsPixels;`
f42i: one CVec2 copy (the game's two dword moves), not two float members

The lists' texts for an empty record, and the ellipsis (p5x: constant arrays in the game, in this order).

A signed record score as text (minus sign, then the digits with thousands separators). esc402: a function,
not a macro: its arguments are evaluated right to left, so the score is read before the cell address
(mode 1: `mov ecx,[rec+0x18]` before `mov eax,[esi+0xcc]`).

`v = -v;`
i6x: before the sign is stored (the game's `neg` sits between load and store)

Inlined twin of WStrCmp 0x1B3150 (string_001.cpp, same body): FeListScroll 0xEAC60 inlines it twice
(esc166: the do-while keeps the loop unrotated, esc164's rule).

WStrCpy with the source read through a reference. FeListScroll uses it once: it turns the base / index order of the
copy loop behind it to the game's (m4v 1 -> 0).

`CVec2 anchor;`
i6x: x and y set around the sprite store give the game's three slots

## 0x000EAC60 C_vt_003AB520::FeListScroll

FUNCTION: 0x000eac60 ?FeListScroll@C_vt_003AB520@@QAEXH@Z (MATCH m4v 1 -> 0: WStrCpyRef in mode 1. History: i7x 4 -> 1: mode 0's records typed and indexed by k; left: base / index of mode 1's second copy loop; i6x 291 -> 4: anchor.y stored after the sprite,
array declaration order cellA, cellB, carIdx, titles, frames, texts, mode 1's name read back from cellA[k], mode 0's loop
as do / while with k++ in front of the record step, `first = cur * 5` for modes 3 / 4. Left: the base / index order of two
[r+r] accesses in mode 1's inlined string loops and the place of mode 0's `add ebx,0x20`. Older: f43i 435 -> 396 (CONV_EXPOSE(cur): the game parks spills in cur's slot [ebp+8]); f42h 435 unchanged: tools/diffiv.py rates it SAME 2/2, both inlined WStrCmp loops already hang g_defaultRecordName off the row walker (`mov r,0x3C83D4; sub r,row`), nothing to share. The `cur` EBX homing comes from mode 0's `default: rec = (char *)cur`: with the arm deleted (rec unset) cur stays on the stack, k sits in [ebp+8] as in the game and the score is 394, but the game's `mov edi,[ebp+8]` at 0xEB30F (the default arm's load of cur into rec) is then missing, so the arm stays; `rec = *(char **)&cur` 435 (same code), the loop counter written as `cur` itself 450 (394 with rec unset); the game reads cur from memory at the `cmp eax,3` and again at the default arm, i.e. never enregisters it. w49w 437 -> 435: the mode 3/4 text ids through one `const int *ids = &g_modeTextIds3[cur * 5]` (cur read once); cur is still homed in EBX from entry (`mov ebx,[ebp+8]` at +0x11 and a reload after the free loop; the game keeps it on the stack: it reads [ebp+8] only at the mode 0 switch and the mode 3/4 tail and reuses the slot as a spill in modes 1/2) so the frame stays 0x94 vs 0xa4; FindTrackIndex / FindVehicleIndex conventions are SAME now and moved nothing. esc404: 417 -> 437 when Func_EBE20 got the game's convention (page=ECX, w on the stack): ours now homes `cur` in EBX from entry (frame 0x94 vs the game's 0xa4), the game reads it from [ebp+8] into EDX only in the mode 3/4 tail and reuses [ebp+8] as a spill slot in mode 0; the tail's text ids are indexed [cur*5*4 + table] in ours vs the game's lea eax,[cur+cur*4] + [eax*4+table] (a 2D g_modeTextIds3[4][5] was neutral); esc402 1190 -> 417, convention now the
game's (this=ESI, ret 4): the stack `this` came from a hoisted `char *buf = m_cc` local (the game re-reads
[esi+0xcc] at every cell use: ListCell), which took a callee-saved register; plus `case 3: case 4:` (jump
table), ListSigned as a function (value read before the cell address), SRecords struct indexing in modes
1/2 (the game's loop pointer sits at row+0x13) and mode 1's title load order. Left: stack slots (frame 0x9c
vs 0xa4; arrays: game texts -0xa0, carIdx -0x88, frames -0x74, cellA -0x60, cellB -0x48, titles -0x30 =
declaration order ascending, ours texts, cellB, frames, carIdx, cellA, titles; ListPanel's size/anchor
swapped), mode 1's loop pointer (game: row+0x13 in the [ebp+8] slot, name in EDI; ours row in EDI), the
Func_EBE20 tail (its own convention: game page=ECX, w on the stack). Tried esc402: arrays declared at the
top (neutral), reverse declaration order (neutral), m_5c store before `anchor` in ListPanel (462), the
full g_progress expression per access instead of a `rows` pointer (506). Older: esc401: the stack `this` is a
BODY effect, not Select's alignment context: a probe call from a plain noinline driver helper also gave
ret 8. First draft, 2 compiles: logic follows the disassembly (free the 18 row sprites and the strip, then by page mode 1/2: the two progress record tables, 0: the per-track tables by `cur`, 3/4: the text list of Func_EBE20); the build keeps `this` and `cur` on the stack (ret 8, frame 0x9c vs the game's this=ESI, ret 4, frame 0xa4) so every later line is shifted; the game also inlines the default-name test as a WStrCmp loop in modes 1 and 2 and calls 0x1B3150 in mode 0; tried: Select calls it through a static __forceinline wrapper (esc44), no change; not tried: register homes, array order, ListPanel inline vs open-coded; esc166: the two inlined copies are the mode 1/2 tests (they precede the L"$ " copy), written WStrCmpInline(g_defaultRecordName, name): loops unrotated like the game's, 1237 -> 1190; the same twin in mode 3/4 instead was 1350)
i3x 390 -> 291 (supersedes the array layout, the `cur` exposure and the `default: rec = (char *)cur` arm above):
texts / cellA / cellB / list have six entries, carIdx / frames five; mode 0 has no default arm: `rec` is a second
pointer set per arm, and the `mov edi,[ebp+8]` at 0xEB30F is the reload of its unset spill slot (guarded, UNSAFE
FORM); modes 0 and 2 store cellA, carIdx, frames in that order. Left: the small slots (owner -8 in the game, -0x10
here; panel size -0x14, anchor -0x24), frame 0xA4 vs 0xAC, mode 1's loop pointer and title order.
Rebuilds the sprites of the list page after the selection moved to row `cur` (this=ESI, ret 4).

i3x: the pointer arrays have six entries (the game's slots -0xA0, -0x60, -0x48), the two int ones five

`cellB[k] = cellA[k];`
esc402 BEHAVIOUR FIX: no `frames[k] = -999` here (0xEB133-0xEB13E)

`const SRecordRow *rec;`
i3x: the game sets it in the four arms only (0xEB30F reloads its unset slot)

`for (int k = 0; k < 5; k++) {`
i7x: the record indexed by k, not a walking pointer (4 -> 1)

`WStrCpy(ListCell(this, k), kNoTimeText);`
esc391 BEHAVIOUR FIX: 0x3985E8 (0xEB431), was L"--"; the score cells above are L"$ -" (0x3985FC), were L"$ "

`case 4: {`
esc402 BEHAVIOUR FIX: was `default:`; the game's table (0xEB5B0) has cases 0-4 and `ja` skips modes > 4

`const UTF16 *list[6];`
i3x: cellB's slot -0x48 (six entries, 390 -> 324 alone)

`int *slot = (int *)&spr->invSize;`
m1x: font, text and 1 / width all through one pointer (one each: 34, this: 18)

FeListText with the anchor's x read from the layout global X (a column) at its use; y from the row's point.
m13w: X is a template argument, not a `const float &` parameter: the compiler then knows that the sprite stores can't
change it and loads it in front of the 1 / width store, as the game does.

`CVec2 *pos = &spr->pos;`
m1x: also puts the two texture searches' [base+index] in the game's order

`CVec2 *uv = (CVec2 *)&spr->invSize;`
h10w: both corners through one pointer (0xEB5E0 70 -> 61); m1x: the texture and

## 0x000EB5E0 Func_EB5E0

h7w (72, no change kept): a template climb over the text / image helpers, the sums and the pitch read found 70 at best.
FUNCTION: 0x000eb5e0 (m13w 43 -> MATCH, 43 forms: the column's x read straight from the global (a template argument of FeListTextAt),
font / text / 1/w through one pointer there too, a volatile read of the pitch in loop 4; m1x 61 -> 43: FeListText and FeListImage store their run of fields through one pointer, FeListTextAt places through `CVec2 *pos`; h10w 70 -> 61: FeListImage's UV pair through one CVec2 pointer; h8w 72 -> 70: 0x4084C0 / 0x4084C8 declared as the CVec2s they are; esc592 98 -> 72: y0 written `k + g` (VC loads a sum's operands in reverse, esc578: the game
loads g_fe_571B2C into XMM0 and adds the hoisted k in XMM6; 91 -> 72), FeListText's font/text/1-over-w stores
through named slot locals as the matched SetupFontText 0x1C1B20 (98 -> 91). Tried: the slots in FeListTextAt too (121), only
the 1/w slot (95), off before the slot stores (98), `float ax = x` or `CVec2 anc(x, row->y)` before the 1/w store for (a)
(180-188: the x load then CSEs with colX[0] at the top), y0 after colX[0] (94). ddc port notes:
scheduling/allocation rows only. The text-cell loops
read the column x through a reference to the layout global at its use; (a) the game loads x before the 1/w store, ours
after; (b) loop 4 keeps pitch in memory ([esp+0x64]) with 1/w in XMM6; (c) the COMPCAR1 search's [eax+esi+8] base/index order)
Builds the rows of the 3-column list page `w` (the caller is FeListScroll 0xEAC60): `count` header
texts, then `rows` rows of two text cells and a third cell that is either a text (texts != 0) or a
car icon (car ids in carIdx, frame numbers in frames, -999 = the plain icon).

matching (m13w): the pitch is read from its stack slot here (0xEBABB)

h1j: CFeSprite::SetImage (0x1C19A0) with frame 0, expanded in place.

## 0x000EBE20 Func_EBE20

h7w 121 -> 109 (template climb, 252 builds): the slot search's result in a signed char local (the game reloads goal
and sign-extends AL before the compare). Left: the frame slot order (i, goal, goal - 1) and owner's register.
FUNCTION: 0x000ebe20 ?Func_EBE20@@YGXHPAVC_vt_003AB520@@HPBQBG@Z (MATCH m20w 31 -> 0, 37 builds: the label sprite kept in use past its call. Older: m15w 31 unchanged, 32 builds: on the 22 form, equal arms on the slot store no effect, on the anchor's y store 88-117. m13w 31 unchanged, 36 builds: one sprite variable for both, a label helper, y or the slot first, equal arms on b after the call: 22 at best. m9w: 46 forms on top of m6x's, none below 22. m6x, not applied, 22: `t = texts[i]` right
before the label's SetupFontText and `t ? t : t` as its argument (one register out of the rotation); left then: the label
sprite in ECX, game ESI. i7x 45 -> 31 with FeListScroll's typed records, body unchanged; h1j 135 -> 121: the arrow sprite through the inlined SetGoalImage with by-reference vectors; tried on top: goal written out as page * 5 + i at each use 296, y written out for both anchors 180, y after the image 171, uv corners as argument temporaries 140, owner through an if 157, sprite stored without the local, texts[i] in a local, x0 + i * pitch: no change. w49ad 224 -> 135: the loop-invariant CVec2 locals (uv0, uv1, pivot, anchor.x) and `left` (g_fe_571B24) are declared INSIDE the loop body, so VC hoists them out of the loop AFTER the count guard (the game's xorps / constant loads and the six constant stores follow `jle`, `left` in XMM7), declared before the loop they were emitted above the guard (224 -> 169 -> 146; x0 stays before the loop: the game computes it before the guard and spills it to [esp+0x54]); the driver now escapes &g_fe_571BA4 (the pitch, the game reads it from memory in the loop: `mulss xmm0,[0x571ba4]`) INSTEAD of &g_fe_571B24 (escaped, `left` was re-read in the loop and the pitch hoisted into XMM7, the reverse of the game): 146 -> 141; `float y = i * pitch + x0` right after the `w+0x80+i*12 = a` store (the game's cvtsi2ss / mulss sit before the sprite field stores): 141 -> 135; left: frame slot ORDER (the game ranks i lowest [esp+0xc], owner highest [esp+0x28], page*5 [esp+0x14], page*5-1 [esp+0x24]; ours i [esp+0x28], owner [esp+0x14], page*5-1 [esp+0x10]), the game reloads i for the cvtsi2ss / texts[i] (ours holds it in EDI across the Alloc call) and keeps owner in EDI, so the slot / EDI / ECX swaps follow; tried: x0 declared after left (no change); esc404 762 -> 224,convention now the game's (page=ECX, w/count/texts on the stack, ret 0xC; was page=EAX, w=EBX, ret 8): uv0/uv1/pivot/anchor.x as CVec2 locals set before the loop (the game copies them memberwise from stack slots), the positions as by-value CVec2 operator expressions (`CVec2(left, y + 3) - size * CVec2(0, 0)`, `size * CVec2(0.5, 0.5)` copied into one `off` reused for both sprites), the re-parenting written through the widget members (the game re-reads w+0x80/0xd8 rows after every store), AddChild expanded in place (FeAddChildInline, parent stored first), `left` = 0x571B24 copied before the loop with the global escaped in the driver (the game keeps it in XMM7), owner as a ternary (one store after the join: that put page in ECX); BEHAVIOUR FIX: the label draw is Draw2DTextB 0x1C51A0 (game pushes the immediate), not g_2dTextDraw[1]. Left: register/slot choice only: the game spills x0 to [esp+0x54] and keeps 0x571B24 in XMM7 and owner in EDI with `i` in memory; ours keeps x0 in XMM7, spills `left`, keeps i in EDI and owner in memory; tried: `left` declared first (245), uv1 before uv0 (neutral, kept: the game's store order))
Builds the goal-selector rows of the list widget `w` for `page` (five goals per page): per row an
arrow image sprite (green when the goal is met) and a label sprite; when the widget has a second
root node, each sprite is re-parented to its own child node placed at the sprite's pivot.

`CONV_EXPOSE(owner);`
i3x: owner stays in its slot, `parent` takes EDI for a row (104 -> 45)

m20w: `b` has to be in use past the call to take ESI there (the game's `mov esi,eax`): the second root is read in
two equal arms on a compare with it, `w` through a volatile read so that the compare folds to nothing.

## 0x000EC2E0 FeListUpdate

FUNCTION: 0x000ec2e0 ?FeListUpdate@@YGXPAVC_vt_003AB520@@H@Z (MATCH, i1x 234 -> 0: each bar's anchor, pivot and size
as temporaries of its own block (194), the row bottom added up in two steps so that it is not reused (0). History, 2026-11-25 222 -> 234: the bars' anchor and
size were crossed (CFeBarSprite::Setup(anchor, pivot, size): the game passes the position [ebp-8] last at 0xEC411,
0xEC5AF, 0xEC6B7, 0xEC733, 0xEC888 ..), which drew the Trophies page's connector line as a 68x111 box (found by the
PC port); re-tune with the right roles)
w61b 400 -> 222 (insns 422 vs 431): (1) `int root2 = [0xD4]; int root = root2 ? root2 : [0xD0];` (the game stores root
to [ebp+8] at the join, ours spilled the first load before the compare): 400 -> 392; (2) mode 1/2 without the alloc
loop (`m_58 = 1; m_4c = Alloc(..)`, the game's straight form; the earlier 567 was with the `side` local): 392 -> 358;
(3) FLU_SIDE loads s_ before a_ (declaration order): the index-3 and index-1/2 side-bar tails are cross-jumped again
as the game's (one `ret 8` less per copy): 358 -> 225; (4) `size.x = 1.9f` first in the index-0 arm (the constant
is loaded earlier): 222. Left: the game recomputes `s_->size.y + s_->pos.y` for size.y after the stores to
pivot/size.x (ours CSEs it), `push 0x5579D0` immediates vs `push edi`, XMM/ECX numbering of the sums. Tried and
worse: anchor.y first in the index-0 arm (235), `anchor.x = gap_` first in FLU_SIDE (225, neutral).
w52b 560 -> 400 (insns 459 vs 431): (1) harness: the REAL CFeBarSprite::Setup 0xB52A0 (harness/frontend/widgets/
widgets_007.febar.inc) replaces the opaque stand-in (whose this/outer registers came out swapped, this=EDI, and which
left ESI/EDI alone): 560 -> 524 alone; (2) index 3 as `if (m_108 == 0) {ALLOC2; left; side} else {ALLOC1; left; Alloc
0x54; right}` (the game's shape) 524 -> 400 only with the real callee (with the stand-in it was 516/insns 481); (3) a
mode-1/2 arm without the alloc loop (`m_58 = 1; side = Alloc; m_4c = side`, the game's shape) scored 567: the loop form
stays; `ay_` local for the a-side sum (operand order of the s-side: size.y + pos.y as the game). Left: the game's
`mov edi,0x5579D0` before every Setup call and `push 0x5579D0` immediates in the shared side-bar tail (0xEC733): ours
keeps edi across the call and pushes edi, so the two side-bar copies (index 1/2, index 3) do not cross-jump: tried a
`gap_` const local, drv-first link order, a stand-in that rewrites ESI/EDI (rep movsd: save/restore, loses `this`):
none changed it; the 1.9 constant register is loaded late in ours (game: first, before esi).
NONMATCHING: w33b 560 unchanged (skeleton diff 141 of 431; insns 446 vs 431). The game's control flow, from its
disassembly: case 1/2 (0xEC7C2) has NO alloc loop (a straight `m_58 = 1; Alloc; m_4c = it`, then the 0x4C side
bar, Alloc 0x54, then falls into the right bar); index 3 tests m_108 FIRST and has two copies of the 0x4C left bar
(one per arm: ALLOC(2) loop + bar + side bar / ALLOC(1) loop + bar + Alloc 0x54 + right bar variant); the side
bar (0x50, `mov eax,sel; jmp 0xEC733`) is one code copy shared by index 1/2 and index 3 (m_108 == 0), the right
bar (0x54, `ecx=[0x30]; ebx=sel; jmp 0xEC888`) one copy shared by index 0 and mode 1/2, and the Setup call
(0xEC8CD) shared again by the right bar variants: 7 Setup calls, 8 Alloc calls. Tried: index 3 as `if (m_108 == 0)
{ALLOC2; left; side} else {ALLOC1; left; Alloc 0x54; right}` (the game's shape): 582, insns 481 (the side-bar
tails of index 1/2 and 3 are no longer cross-jumped: 3 `ret 8` instead of 2), a `sel` local before the side bar
changed nothing. Left: bar operand order (the game computes a.size.y + a.pos.y before b's), tail sharing, the
mode-1/2 arm without the alloc loop. Older: logic follows the disassembly (frees the old bar sprites, then by mode 0/3/4 (index 0, 1-2, 3)
or 1-2 allocates one or two new bar sprites and sets up the highlight bars from the panel A, the first
row B, the selected row and (index 3) the third row C). Rebuilds the thin highlight bars beside the list
panel after the selection moved to `index`. this/index: both on the stack, ret 8. See the report for the diff.

## 0x000EC920 FeFitText

FUNCTION: 0x000ec920 ?FeFitText@@YGPBGPAY08GHHPBG@Z
(esc292: MATCH by re-using `width` for the trim loop's width instead of a new local w: one variable whose
live range spans the whole function makes the loop's `dots + width` go to a copy (movaps xmm1,xmm2;
addss xmm1,xmm0), and the loop head then gets the game's alignment pad. Earlier best 18.)
Copies a menu string into a 9-character table slot; cuts it with an ellipsis (U+2026) when wider than the box.

`WStrCat(slot, kEllipsisText);`
U+2026 ellipsis (0x398608; esc320)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

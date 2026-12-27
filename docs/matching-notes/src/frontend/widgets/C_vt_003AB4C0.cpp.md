# Matching notes: src/frontend/widgets/C_vt_003AB4C0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(q38x) DrawHelpBox reads kInvBarExtent (0x407300): x is 0.0 in the image and 1/608 after the start-up functions. Until q38x it had a copy of its own.

## 0x000C9870 CFeHelpBox::Setup

FUNCTION: 0x000c9870
(esc245: matches once the driver stops escaping g_fe_570868: the game loads it after the box stores, so its
address is not taken anywhere; escaped, our load moved one instruction earlier, score 6.)

`float cy = krHelpBarBaseY + 32.0f;`
the bar's height; a literal here and in HelpDropY: the value's address is the pool's (q24x)

## 0x000C9990 DrawHelpBox

One corner of a glyph quad from the x of one point and the y of another (h12w: two member stores in an
inline: the x goes through a GPR and the y through an XMM register, as in the game).

## 0x000C9B00 FeHelpLayoutLine

FUNCTION: 0x000c9b00 FeHelpLayoutLine (MATCH in the harness since m12w, 8 -> 0: `float &x3 = c[3].x;` in front of `c[0] = c[1]`, as in 0x1C1CB0 / 0x4E960; plain C++. Older: m10w 8 unchanged, 12 forms (named corners, equal arms on c[2] / c[3], `+=` for the slants). h12w 526 -> 8 (295 insns both): (1) the mixed corners go through
SetCorner; (2) one `break` for all three loop exits and one `if (*t == 0) {rewind; return n;}` after the loop;
(3) c, u advanced before n, u declared before baseline, c before n; (4) `!(uv.x >= 0)` for the space test (the game's
jb, not ja); (5) no CONV_STACK pins. Left: 4 rows, two orders between the c+3 pointer (EDI) and the c+2 one (EBX):
their initialisation at 0xC9C00 and their `add r,0x28` at 0xC9DEB; every other statement order, operand order, a
CVec2 reference for c[3] and SetCorner by reference are 8 or worse. Older: w60f (stays 543, analysis only): w60f's dome lesson (BuildEffectDome 0x32020: separate walked pointers per field are kept as separate IVs, while indexing or one cursor merges them) was not applied here: the game's per-k pointers also serve the .y reads through k0 + 0xC/0x14/0x1C/0x24, which needs a source that reads y and x of one point through different pointers, and no plausible form was found; w52f (stays 543): the game writes c[1] / u[1] / c[4] / u[4] with NO CVec2 temporary: x copied through a GPR (`mov ebx,[edi]; mov [eax],ebx`), y through XMM (`movss xmm2,[ecx+0x14]; movss [eax+4],xmm2`), and reads every .y as [k0 + 0xC/0x14/0x1C/0x24] while x and whole-point stores use the per-k pointers; member-by-member stores (`c[1].x = c[3].x; c[1].y = c[2].y;` x4) give insns 337 -> 312 (game 295) and stack-slot rows 59 -> 4 but score 544 (the y copy is a GPR pair in ours, XMM in the game; a float local for the y changes nothing: VC folds it); `c[1] = CVec2(c[3].x, c[1].y); c[1].y = c[2].y;` scores 487 / 483 with the redundant store (forbidden form, shows the y must go through XMM); tried no change: k=4 through `(c+3)[1]` (543), g_2dCorners[n+4] indexed (554), all indexed + local c/u (545), .y reads through a separate `r = &g_2dCorners[n]` (564); w49u 602 -> 543: the strip is written through two walked pointers `c = &g_2dCorners[n]`, `u = &g_2dUVs[n]` (c[k] / u[k], advanced with n) instead of g_2dCorners[n + k]; insns 337 vs the game's 295 (was 314), frame 0x98 vs 0x68, still more IVs than the game's 10; corners walked + UVs indexed 557 (worse). w33b 604 -> 602: `unsigned n` (the game's `ja` on the 0x1F7 limit). Left (structure, skeleton diff 141 of 295): the game has 10 walked IVs (corners k=-1..3, UVs k=-1..3) and reaches k=4 as `[C0+0x20]` / `[U0+0x20]` and the slant reads as `[C0+0xC/0x14/0x1C/0x24]`, with n itself in a stack slot ([ebp-4]); ours makes 12 IVs (k=4 too) and reads six values as `[n*8+abs]` because n sits in EAX. Moving the size/baseline/slant statements (texSize first): 624, worse. Older: NONMATCHING MVP draft from the Ghidra pseudo-C (mvploop10); esc478 715 -> 604:
arrays indexed directly (g_2dCorners[n + k]) and CVec2 scale products. Left: the game copies font->texSize to a
stack slot through EBX/EDI and multiplies from the slot (a by-value operand: ours reads it from the font), frame
0x68 vs ours 0xa0, and ours keeps some [n+4] accesses as `[n*8 + base]` instead of the game's per-index walked pointers)
Lays the help text out from *text at *pos into g_2dCorners/g_2dUVs as a strip of slanted glyph quads
(5 points each: a joining duplicate, then bottom-left, bottom-right, top-left, top-right), advancing pos.x.
Stops after a space (one word per call) with *text at the next character; at the end of the string it
rewinds *text to ctx->text and adds the gap ctx+0xC (scaled). Returns the point count.

`float &x3 = c[3].x;`
m12w: taken here, one statement early, as in 0x1C1CB0 and 0x4E960 (8 -> 0)

## 0x000C9F10 CB3HelpBarComponent::SetHelpOne

SetHelp's form (esc288, after C_vt_003AB510's FeAddChildBlock): pos, parent and size through n, then the
block pointer advanced past the header and n re-formed from it for the colour stores.

Func_C9F50's form (esc291): parent and pos through n, then the block pointer advanced past the header and
n re-formed from it for the size and colour stores (the game stores pos block-relative before `add eax,8`).

Func_CA200's form (esc612): FeAddChildInlineG's early-return FeTakeBlock with SetHelp's store order (pos, the
parent through a named slot, size, then `block++` before the colour).

Func_CA3A0's form (esc612): FeAddChildInlineH with the parent stored first.

FeResetRect with the size pair through a named CVec2 pointer (esc612: keeps the pos zeros ahead of it, Func_CA3A0)

## 0x000C9F50 CB3HelpBarComponent::Func_C9F50

FUNCTION: 0x000c9f50 ?Func_C9F50@CB3HelpBarComponent@@QAE_NXZ
esc612 MATCH (7 -> 0): FeAddChildInlineG stores the size pair through a named CVec2 pointer (`CVec2 *sz =
&n->size`), which keeps the g_fe_570868 load two size stores later, as in the game; no escape needed.
History (esc573: MATCH with g_fe_570868 in the
driver's escape array AND x read inside the AddChild expansion between the size and colour stores (a TU-local
FeAddChildInlineX(parent, float &x)), but escaping it costs 0xC9870 (6: its x load one instruction early); 10
C9870 forms with the escape (anchor first/temp/set, ax at the top/before pivot/before off, no off, off direct-init,
cy inline, a pos local) all 6-43, so kept unescaped (7). Earlier: control flow now = game: the null-block arm `jne body; xor eax,eax; jmp` comes from an early-return FeTakeBlock helper (score 31 -> 17; try it in Func_CA200/SetHelp/CA3A0 too). Left: the AddChild's first pos zeros are stored block-relative before `add eax,8` in the game, ours after; tried: raw block stores for parent+pos (worse 71), pos as CVec2 temp (38), pos before parent (same), x = g_fe_570868 hoisted (same score, fewer operand rows); esc291 17 -> 7: the suspect confirmed, FeAddChildInlineG stores parent+pos through n, then `block++; n = block` for size and colour (gives the block-relative pos stores and `add eax,8`); left: g_fe_570868 loads right after the add in ours, two size stores later in the game; x after FeResetRect / x inline in the expression (7), x at the top (13), size before the advance (7, moved rows); the global is deliberately not in the driver's escape array (esc245, 0xC9870); escaping it: 8 here and loses 0xC9870; esc303: g_fe_570848/57087C/570820 no longer escaped either (direct movss only in the XBE): same 7 here, CA200/CA3A0 better; the x load's position does not follow source position (x read inside the AddChild between size and colour: same 7), CVec4 colour / CVec2 size in AddChild, a local n for the reset, named px/py, pos/size CVec2 locals: 7-16; best score 7)
Builds the help box's root node: a child of the front end's root, placed above the help text.

## 0x000CA090 CB3HelpBarComponent::SetHelp

FUNCTION: 0x000ca090 ?SetHelp@CB3HelpBarComponent@@
esc612 MATCH (15 -> 0): FeAddChildInlineF writes the parent through a named slot (`CGt2dFrame **par = &n->parent`)
between the pos and size stores; a plain `n->parent = parent` there had sunk below the size stores.
History (esc288 16 -> 15 with FeAddChildInlineF (`block++; n = block` before
the colour, as C_vt_003AB510's FeAddChildBlock): the parent store moved up to right after the size; left: the game stores the
parent between pos and size and does `add eax,8` before the colour stores (ours after them); parent-first gives the same code; entry (this=EAX, help=EBX, width=XMM0, ret 8), frame and the Alloc call match (esc76: promoted out of B3_MVP, SetHelpOne 0xC9F10 keeps MATCH with this body; the old R7d re-homing is gone). Left: the inlined AddChild: the game stores the parent and the first two colour floats block-relative, then the rest through n (after `add eax,8`), and loads 0x570868 earlier; the tail: the game returns true (`mov al,1`: `bool SetHelp`, needs every SetHelp stand-in changed with it; esc146 made `b` bool, which fixed the raw push of b: 43 -> 24); tried: parent store between pos and size, n->colour = CVec4 temp, CVec4 *c = &n->colour, colour through a CFeSpriteDef cast, FeAddChildInlineC (worse 59: EAX/ECX swap of block/list), FeAddChildInlineE = C with `block++` before the colour (59, same swap); suspect: the original helper's node/block variable structure; best score 24)
Lays out a help box: a root node placed above the help text, and the text box sprite on it.

`return true;`
esc204/esc206: the game ends `mov al,1`, like Func_CA200

## 0x000CA200 CB3HelpBarComponent::Func_CA200

FUNCTION: 0x000ca200 ?Func_CA200@CB3HelpBarComponent@@QAE_NPBG@Z
f38b MATCH (5 -> 0): no px / w locals, each use reads the global (g_fe_570868 twice, g_fe_57087C twice). VC gives
XMM homes in definition order: with `float px = ..; float w = ..;` px took XMM0, w XMM1 and the 0.5 XMM2; read
inside `a - b * 0.5f` the tree is evaluated right to left (0.5 -> XMM0, w -> XMM1, px -> XMM2, the game's homes) and
the second reads are CSE'd (the globals do not escape, so the node stores do not kill them). One local is not
enough: w only 25, px only 15; a local declared before FeResetRect pins its load there (15-38).
History: (w21d (twins 0xCA090/0xC9F50 already ported: same FeAddChildInline family; the 5 rows = the game loads px into XMM2 at the first free load slot after `add eax,8` and 0.5 late, ours the reverse: SetHelp matches with px used once; here px and 0.5 are each used twice (root pos + SetPromptText args); tried 9 more: no px local (25), px/py/w locals (40, 48), w before px (28), pivot/pos block order (6), px in pivot block only, `half` local (5), member-wise pos.x/pos.y (77), (x = px - w*0.5f) local (6): 5 stays); esc612 17 -> 5:FeAddChildInlineH
(G's early-return FeTakeBlock with SetHelp's pos, slot-parent, size order before `block++`) puts `add eax,8` after
the size stores; left: the game loads px into XMM2 right after the add and 0.5 (0x3B1684) into XMM0 late, ours
hoists 0.5 into XMM2 and loads px late (5 regalloc rows); tried: 0.5f * w, a `half` local, pos before pivot (6),
w read first (27), the root pos through a CVec2 pointer, FeResetRectB, G + FeResetRectB, a CVec4 colour pointer: 5.
esc338 49 -> 17: Func_C9F50's FeAddChildInlineG (early-return FeTakeBlock null arm) 28, then the SetPromptText pos/pivot in their own block, pivot declared first (frame 0x14 = game); left: the same leftover as C9F50: `add eax,8` and the g_fe_570868 load after the size stores in the game (XMM0/XMM2 swap of 0.5 and px follows); esc338 also tried: size stored before the advance (34), raw block stores + FeTakeBlock (52: block/list EAX/ECX swap), px before FeResetRect (37), px after w (39); earlier: ebp frame, convention and the SetPromptText call match; left: the inlined AddChild null arm (game `jne body; xor eax,eax; jmp tail`, same as Func_C9F50/SetHelp) and its colour stores through n after `add eax,8`, plus which of 570868/570848/0.5/28.0 stay in XMM registers; tried: AddChildInlineB, block-relative raw stores + n colour (FeAddChildInlineC), px/py locals, px only)
Builds the one-line prompt box: a root node placed above the prompt (a child of the front end's
root) and the text sprite laid out by CHudSprite::SetPromptText on it (this=ESI, text on the
stack, ret 4). Like SetHelp (0xCA090) without the help list.

f38b: the box globals are read where they are used, with no px / w locals (see the note above)

## 0x000CA3A0 CB3HelpBarComponent::Func_CA3A0

FUNCTION: 0x000ca3a0 (esc624 38 -> MATCH: the heap bump as `t0 = g_feTextHeap; g_feTextHeap += 16;` (a compound
assignment on the global gives the game's `mov ecx,eax; add eax,0x20`; `g_feFade.m_strings.m_next = t0 + 16` gave lea and
moved the member stores). History: esc612 61 -> 38:FeAddChildInlineI (slot parent first, size through a CVec2
pointer) and FeResetRectB (size through a CVec2 pointer) keep the pos zeros ahead of the size stores in both
groups; I with plain size stores 65 (the pos zeros sink after the add); left: the heap bump (`mov ecx,eax; add
eax,0x20`, ours lea) and the member stores after it; slot pointers for the 0x48/0x4C stores (either, both,
declared at the top): 38. esc382 102 -> 61: BEHAVIOUR FIX, the second Func_CA700 call is (0, true) (the game pushes 1 then 0; ours had (1, false)), and the 0x6E byte as `(two != 0) + 1` (game: test/setne/inc). Left: the heap bump's `mov ecx,eax; add eax,0x20` (ours lea; also tried: member = heap then heap += 16 (66: reload), a post-increment through a 32-byte element pointer (66), an in-place `h += 16` local (61, same code)), the AddChild size stores before `add eax,8` (an AddChild with size through n before the advance: 104, it moves the pos zeros after the size stores) and FeResetRect's pos zeros stored last in ours; tried esc530 (31 differing lines base): the bump as `g_feFade.m_strings.m_next += 16; member = g_feFade.m_strings.m_next - 16` (36), through a local h (36), `(g_feFade.m_strings.m_next += 16) - 16` (36), `&t0[16]` (31), px read before FeResetRect as Func_CA200 (31), px and w both before it (40); esc338 231 -> 102: each SetText call with its own pivot/pos block (133), then FeAddChildInlineG (the early-return FeTakeBlock null arm, as Func_C9F50/Func_CA200); not retried after: the frame and heap-bump items below; earlier: convention (this=EBX, ret 8), prologue and Alloc/SetText/CA700 call shapes agree; left: frame 0x58 vs 0x48 (extra stack locals), g_feFade.m_strings.m_next bump (game: load, ecx=copy, add, store, then store member; ours lea form), the inlined AddChild null arm (game `jne body; xor eax,eax; jmp`, same as Func_CA200/SetHelp) and its colour stores; tried: named t0/t1 heap copies, ++ form, tex first, shared pos/pivot locals, FeAddChildInlineC)
Builds the two-line prompt box (this=EBX, text and optional text2 on the stack, ret 8): up to four
sprites on the layer, a root node (a child of the front end's root) and the two text lines laid out
by CFeSprite::SetText, the second one on the right.

`g_feFade.m_strings.m_next += 16;`
esc624: compound assignment on the global (`mov ecx,eax; add eax,0x20`)

`Func_CA700(0, true);`
esc382: the game pushes 1 (last) then 0 (pos); was (1, false)

## 0x000CA700 CB3HelpBarComponent::Func_CA700

The help bar's pulse state as this-relative member arrays (esc476: the phase-5 loop walks
&pulsing[i], &sprites[1 + i] and &baseSize[i] as the game does only when they are members, esc473).

One sprite's slide during the screen transition: pos copied out, y replaced, copied back (esc474).
`p` is the caller's: the game uses one CVec2 slot for this and for the arrows' slide.
m42x, m45x: `t` = 1 is the whole slide of 32 px. The sprite is read through the slot and stored through a local: two bases, so each load
has one possible alias more for the scheduler, which gives the game's load order in all five expansions.

The help text step of Slot0 (w28c: the game has this block twice, after the phase-5 arm and after the
transition arm, and reads the frame time from the stack at each: an inlined helper called from both arms).

m45x: equal arms, needed for the MATCH of 0xCA8F0 only: they add one temporary, which turns the sum in the phase-5 copy (dt first).

## 0x000CA8F0 CB3HelpBarComponent::Slot0

FUNCTION: 0x000ca8f0 ?Slot0@CB3HelpBarComponent@@ (MATCH m45x, 16 -> 0: m42x's one drop helper for all sprites (17), then the operand order of the two `dt + y`
sums computed from the numbers of the compiler's temporaries (a load's key: rule in build/reports/m45x.txt). Below: history. m35x 16 unchanged, 7 builds: dead reads of the two globals, 32.0 or size.y in front 16, drop scaled first 22. m28w 16 unchanged, 9 builds: drop before cy 24, size references for the box 19-20, cy formed behind the size read 39-85, 32.0 under two names 16. m21w 16 unchanged, 10 builds: the centre in equal arms 18-75, 32.0 from a g_k object 24-41, a BLOCK_BORDER behind the three position reads 59 (phase 5: the loads' order is right there, the registers and one store are not) / 60. m14w 16 unchanged, 11 new forms: height, y, x, 32.0 as volatile reads in the game's order 47 (phase 5) / 51-65 (transition), 32.0 as a writable global 16-36. m12w 16 unchanged, 21 forms: the centre formed inside the drop helper 19-38 (phase 5) and 40-99 (transition), 32.0 as a volatile pool read 17-94. m9w 16 unchanged, 33 forms. h6w 57 -> 16: the harness escapes &g_752D80 (30: the pulse loop's rotation gone), a size reference in two of the arrow drops (18), cy / drop read first and scaled after (16); left: 32.0 loaded after pos.x in the phase-5 drop, and the load order at 0xCABDB (g_feFade.m_progress, 32.0, size.y, pos.y, g_fe_570848); 60 forms of the helper, the two scalars and the scroll sum: 16-141. h5w 98 -> 57:one function-scope CVec2 p for the arrows' slide and every HelpDropY (83: the frame is right), the scroll through `CVec2 *scroll = &b->invSize` (the game's add ecx,0x20), the shown index in an int local, `g + baseSize`; left: a pure rotation of the pulse loop's registers (pulsing / sprites / temp = ESI / EDX / EDI, ours EDI / ESI / EDX) and two late 32.0 loads; tried on the loop: reference / pointer locals, nested tests, counter position, array views; w28c 415 -> 98: the pulse scale as a per-arm named float (`k = (half - (t - half)) * 0.5f` / `k = t * 0.5f`: the game multiplies by 0.5 inside both arms), pos = basePos + CVec2(g.x * -0.5f, g.y * -0.5f) (no product temp), the frame time read from the parameter at each use and the help-text step as one __forceinline helper (HelpScrollText) called from both arms (the game has the block twice and `b->invSize.y = dt + b->invSize.y` via add ecx,0x20), update branch order `!= -> Setup, else scroll`; left: the frame (0x2c vs 0x3c: HelpDropY's temp slot sits above the pulse temps in ours, the game's below), XMM/GP numbering of the pulse loop (pulsing/sprites/counter IV registers esi/edx/edi vs ours edi/esi/edx), dt hoisted into XMM6 at entry in ours; was: MVP draft from the disassembly and the Ghidra pseudo-C; esc474 791 -> 642: the pulse in CVec2 operator form (`g = size * (t * 0.5f)`, `size + g`, `pos + g * -0.5f`: the scalar `gx * -0.5f` was folded to a subtract, constset showed the game's -0.5 missing), `phase > 4` as the first arm (the game's fall-through), the transition arm's pos copied through a CVec2 local (HelpDropY) with the mode byte re-read per test; esc476 642 -> 415: the phase-5 loop over SHelpBarView member arrays (pulsing/sprites/baseSize/basePos/pulseStart: the game's walked esi/edx/eax and pulseStart at [edx+0x3c] follow), `t > 0.8f` expiry as the first arm, sprites[1+i] re-read per store, the 0x6c block's pos through CVec2 copies with the clamp arm first, the mode byte read at its test, the box's tail drop through HelpDropY; left: frame 0x3c vs 0x2c, dt loaded at entry (ours) and XMM/GP numbering;
this=ECX, dt on the stack (ret 4), EBP frame with `and esp, -8`)
Slot 0, the per-frame update of the help box. During the screen transition (phase 2-4) the box slides down by
32 px times the transition progress; in phase 5 the two arrow sprites pulse for 0.8 s after a press, the
arrows slide back to their rest x, and the help text scrolls (+0x24 of the text sprite) or is set up again
when the help list's current entry changed.

esc474: the game lays the transition arm out last (phase > 4 is the fall-through) and copies
each sprite's pos through a CVec2 local (HelpDropY); the mode byte is re-read after the stores.

`CFeSpriteDef *left = m_sprites[1];`
m45x: a local here gives two temporaries fewer, so the second HelpScrollText keeps its order

## 0x000CAE20 CB3HelpBarComponent::UpdateBounds

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

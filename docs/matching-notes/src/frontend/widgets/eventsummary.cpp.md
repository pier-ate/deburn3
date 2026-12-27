# Matching notes: src/frontend/widgets/eventsummary.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000C4620 CB3EventSummaryComponent::Init

esc204: an item pointer (not m_items[i]. per store) anchors the loop pointer on &pair as the game does.

esc204: the game stores m_48[0..1] before the pops and the rest after: a pair cleared by its own
inline Clear (MERGE ITEM: m_48[0..1] is probably a CFePair480 member in the header).

p5x: Show's two blank row captions are constant arrays in the game, behind the tables.

## 0x000C4690 CB3EventSummaryComponent::BuildRow

FUNCTION: 0x000c4690 ?BuildRow@CB3EventSummaryComponent@@QAEXHPBG0_N@Z (harness match since h18w 8 -> 0: the icon's position stored as size[-1] of its named size pointer. h6w: a 600 s permuter run found nothing better; left: the icon's size.x store one group late. h5w 99 -> 47, and 8 once SetPromptText takes (font, pos, pivot, colour, a, b, c, height, text, d, maxWidth), with both prompt vectors as argument temporaries (with the text second, 32 for the pivot as a local); left then: the icon's size.x store. How: the bar through the inlined SetSplitBar with item->m_10 written in the call (constants' XMM homes), the first text sprite read after its pivot / anchor, the icon's size through a named CVec2 pointer, the prompt's string slot read before the pivot, its position as a temporary; left: only the prompt call's set-up (the game reads the strings base and the text id before the pushes, strings[id] after them, and stores pivot / pos last: the same residue as 0xC3E90 and 0xCD350) and one late icon size.x store; tried: 14 SetPromptText parameter orders (60-83), all orders of pivot / pos / sprite / kind / label (46-72), id and strings locals (47-68), a prompt helper with 8 parameter lists (69); f12d 101 -> 99: promptPivot declared before promptPos; a named `iconOffset = iconPivot * iconSize`: no change; stmtsweep (11 variants over the bar / icon statements): none better; left: the 1.0 / 30.0 constants sit in XMM6 / XMM5 in the game (ours XMM5 / XMM6, same load order), the icon block stores pos.x, size.x, pos.y, size.y (ours pos.x late and size.x after pos.y), and the prompt call's argument set-up (the game stores Draw2DImage and loads the 0.5 before the pushes and writes promptPos / promptPivot after them); esc610 157 -> 101: the bar's
invSize through a named `CVec2 *invSize` (0xE3F20's slot form; a pos slot as well: no change); esc474 453 -> 157: CVec2 operator forms (`textScale = g_fe_407010 / size` from the .data (1.2, 1.2) CVec2, `pos = anchor - pivot * size` for the bar and the icon), each sprite's CVec2 locals in their own block (frame 0x24 like the game), pivot declared before anchor, the bar's 38/19 scales as separate statements (one expression folded them to *1140/*570), the icon uvs as two CVec2 copies (the struct copy took `lea ecx,[eax+0x20]`), CONV_STACK(index) (the game homes index in EBX but passes it on the stack: esc456, aligned caller Show); behaviour fix: the prompt pivot is (1.0, 0.5), the draft had 0.5; left: the bar block's schedule (the game multiplies by 38/19 before anchor - pivot*size and stores invSize before pos; a `pos` local first: 169), xmm5/xmm6 for the 1.0/30 constants; tried also: one-expression `* barSize.y` (182); the TU statics kRowBase.. are guessed names)

`CVec2 *size = (CVec2 *)&icon->size;`
h18w: size[-1] is icon->pos (8 -> MATCH; `pos` by name: 8)

the prompt text (right-aligned: pivot x 1.0, esc474 behaviour fix; the draft had 0.5)

`f = g_2dCorners[n - 1].x - (0.5f - g_2dCorners[n - 1].y) * 0.4f;`
(q35x) the text's last corner

One title line of Show: lays the text out at the screen centre, shrunk to the screen width. The CVec2
temporaries live in these helpers, not in Show's own body (esc43).

The pivot and position are built again for the shrink (esc161: the game reloads kCentreA after
SetPromptText and keeps y in a stack slot; one pair of locals for both reuses the call's copies).

esc184: pos.y is stored straight into the position (the game keeps y in pos's own slot, [esp+0x4c]); a
`float y` parameter or `pos(kCentreB, big ? 360 : 400)` spills y to a separate slot.

esc43/esc44: Show holds CVec2 locals; calling FeFormatByteText through a wrapper without any keeps the
callee's WStrFormat arg4 in EBX.

## 0x000C4AC0 CB3EventSummaryComponent::Show

FUNCTION: 0x000c4ac0 ?Show@CB3EventSummaryComponent@@QAE_NH@Z (MATCH in the harness since m12w, 58 -> 0: the title loop's second read through volatile with its index in equal arms (`i ? i : i`: the game's `mov ecx,eax`), the pointer read used in equal arms, the third index in equal arms, the slot pointer stepped by the loop. Older: l3x 82 -> 58: FeWriteSigned negates before it stores the minus sign, and case 15 / 20 sets text[1] before `extra`, the game's order (112 before `extra` lost its start value, better since). Only the title loop is left: the game reads text[i] three times and keeps the new sprite in EDI. No effect: struct / class with operator[], references, casts, byte offsets, own index copies, rule 24, one helper per read; volatile reads give 53 with other registers; CONV_EXPOSE(i) gives the third read but 110. Older: i8w 119 -> 82: `extra` has no start value and every case sets it, which frees EBX for the constant 0 as in the game; left: the title loop reads text[i] three times in the game (ours keeps it in EDI), text[1] / extra order in case 15 (the game's order scores 112), a `neg`; ~370 forms. h18w 127 -> 119: the first stores' order; h8w 148 -> 127, the whole-program score: the driver links the real SetPromptText / MeasurePromptText and escapes g_fe_5A3759; the zero web below is all that matters now (287 forms of the declarations / entry stores: 121 only with m_68 stored before m_0B, against the game's order, not kept); w14c 196 -> 148: case 15/20 assigns `extra = g_feTextHeap` before `text[1]` (stmtsweep run 24; locally worse at 0x651, but the title loop's eax/ecx/edx roles and the FeSplitTitleText arg reloads then match); permuter 148 -> 143 only through a pointer-walk strlen in case 12 (`while (g_textBank->strings[0x306c / 4][len])`: m_rows = ebx there, but the game's loop is indexed `cmp [ecx+eax*2],bx`; not kept); `extra = 0` first in case 3: 241; still two zero webs (game: EBX from the entry `xor ebx,ebx` used by the flag byte stores AND the inlined FeTakeBlock compares; ours: EBX for the bytes, a second zero EDI created after them); esc192 196, no change: no callee of Show takes an EBX argument in the game (convprobe of all 11 callees; standinaudit SAME/benign), so esc188's split-web cause does not apply; lab build/agent_esc192/lab1.cpp: extra and the CSE'd zero become one web when extra is not live across the title LOOP (title loop unrolled, footer first, or the tail in a call), and stay two webs with any loop form after the switch (function-scope i, do-while, counter from a global, slot-pointer loop); on Show itself footer-first gives one EDI web (905) and the unrolled loop still two (952), so the game's single EBX web is not reproduced by any source form found; also tried here: extra declared after big or assigned after root (197/203), count/stats declaration order (196), FeTakeBlock's empty-list arm as `= 0`, without else or `u != 0` (196/201/206); esc184 298 -> 196: the MeasurePromptText stand-in is a leaf with asm register clobbers (the opaque clobber call made kCentreB look writable, so ours kept it in a stack slot where the game re-reads the global after the call; 279), FeInlinePromptText's view stores in the game's order font/text/scale/m_0c/a/c/m_12/d (267), the footer pos.y assigned per branch into pos (266), the title y assigned whole in each arm (`y = i*36 + 140` / `+ 220`: the game stores y at both defs; 202), root read before the flag stores (201), the title slot as &m_48[i] (196); left: the free-list/m_rows/i zero web is EDI in ours, EBX in the game (extra's initial value and the CSE'd zero are one web there; tried no initialiser with extra = 0 in every case, initialiser plus assignments, assignments at the case ends: 358 each; big first/last, `int i = 0`, chained flag stores, int big: no gain), the title loop's i/text[i] registers (EDX vs EAX), the shrink's ratio register, case 15's m_rows store order, the default case's string index load order; esc172 364 -> 298: `extra = 0` as the declaration's initialiser and no assignment in the call-free cases 3/8/9/17 (the game's entry `xor ebx,ebx` and its `mov [esi+0xb],bl` / `mov [esp+0xf],bl` byte stores and case-3 `m_rows = ebx` are that initial value; removing every per-case `extra = 0` instead: 587), one function-scope `i` for the six row loops (stack slots); left: the free-list compares/stores and the m_rows = 0 of cases 3/9/17/15 still use a separate EDI zero (game: EBX = extra's 0; tried extra declared first, assigned after the flag stores, big assigned late, m_rows late in case 15: no better), text[i] reloads (a global escape of text does not give them: the reloads stay CSE'd), the 1.0f XMM; esc161 626 -> 364, instruction count now equal: `extra = 0` written at the end of each case (the game's EBX re-zeroing after FeSplitTitleText and the loops is that per-case assignment, and it puts extra in EBX for the footer), the AddTime result in a local before BuildRow, case 15/20 reading the game mode inside each arm with an int kind, FeTitleLine's size as a struct copy of (*slot)->size and its pivot/pos built again for the shrink; left: (a) the entry zero is EDI in ours, EBX in the game (game `xor ebx,ebx` first, `push edi` late; ours EBX goes to the free-list `next` temp), (b) the title loop reloads text[i] at each use in the game (three loads; ours caches it in EDI across Alloc: text looks globally escaped in the game; tried an inline taking `const unsigned short *const &`, `!= 0` forms), (c) case 2's buf/i registers swapped (game buf=EDI, i=EBX), (d) the hoisted 1.0f in XMM0 vs ours XMM1; tried also: extra declared with its initialiser, extra = 0 first, statement orders of the head stores; best score 364)
Opens the frame for a screen kind (mode 1-20): fills the rows (up to three, through BuildRow), splits the
two title lines (or takes them from the text bank), and adds the footer line (a number text) when there is one.

`unsigned short *extra;`
i8w: every case sets it (119 -> 82)

`m_0B = false;`
h18w: both flags in front of the layer and root loads (127 -> 119)

the two title lines (m12w: the game reads text[i] three times; the conditional expressions with equal arms
and the volatile read only set its registers and reloads, they change no value)

`float y;`
esc184: assigned whole in each arm (the game stores y at both defs)

## 0x000C5670 CB3EventSummaryComponent::Release

FUNCTION: 0x000c5670 ?Release@CB3EventSummaryComponent@@UAEXXZ (MATCH in the harness since i4w's null test; i5w: FreeRootInline for the link. Older: f6b 16 -> 16: all 12 rows are the inlined root free's free-list push, the esc563 skip class (ltcg-matching.md: list in a callee-saved register, else temp ECX: ours loads the heap into EDX then ECX, the game ECX then EDX) plus what follows from it: with EDX free the game reloads `this` into EAX after the last store, ours into EDX before it. The `self` copy of this is not needed for the prologue any more (plain m_60: same 16). Tried in the driver: the real 0x1C1610 body as an inline, list first 36 (list moves to ECX), block first 16; as a plain function in its own harness file it is called, not inlined (354). Older: tail, best 16 (esc254 from ddc, was 48: layerB = 1 + layer declared first, chained m_48[4] = m_48[3] = 0, a `self` copy for the root free fixed the prologue): left ECX/EDX swapped in the inlined root-node unlink and the pop/store order after it; tried before: layer locals, inline layer+1, flag local)
Widget slot 1: frees the items' blocks, the extra blocks and the root node. Byte +0x68 selects
the whole-block form (out-of-line FeFree) over the per-item form (FeFree inlined).

## 0x000C5AC0 FeFormatByteText

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

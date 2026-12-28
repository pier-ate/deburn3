# Matching notes: src/frontend/widgets/controllerremoved.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000C2DF0 C_vt_003AB4B8::Slot0

FUNCTION: 0x000c2df0 (f7d 14 -> MATCH: `pad` is "the player's pad or -1 when the player is inactive" (`if (m_b3b[i] == 0) pad = -1; else pad = padOfPlayer[i];`, the form 0x82FC0 uses), tested with `pad != -1`, and cp is formed from padOfPlayer[i] before it: the assignment in the else arm is the game's pad spill after `cmp cl,0xff`, and padOfPlayer becomes the loop's base; a `?:` for pad 6, cp from a `raw` local 14, cp inside the if 50. History: esc338: 49 -> 14: `CPad *cp = &pads[pad]` declared before a `bool on = m_b3b[i] && pad != -1` local keeps the pointer materialised before the tests (game add eax,0x4ae724; [eax+4]); on declared before cp: 49; cp = 0 when inactive then if (cp): 25 (extra test eax,eax); left: the IV base (game walks padOfPlayer with m_b3b at [edi+2], ours m_b3b with pad at [edi-2]) and the pad spill (game after cmp cl,0xff, ours right after the load); CreateEntry(i, padOfPlayer[i]) fixes the IV base but reloads pad (32); a `pp` pointer walk over padOfPlayer (m_b3b = pp[2]) also gives the game's IV base at the same 14 (init order and the spill left), with CreateEntry(i, *pp) 37; esc338 also tried: && cp in one condition, else-if, pad assigned inside the condition (43), static inline ActivePlayerPad returning the pointer (43); m31: with the real ActivePadsConnected body (0x17750) as the harness stand-in the prologue, the 0x17750 call (EDX) and the epilogue match; left: the per-player loop allocation: the game walks padOfPlayer in EDI and the label array in EBP, tests pad before m_b3b ([edi+2]) after computing &pads[pad] (imul 0x188) up front; ours walks the label in EDI, pads in EBP and tests m_b3b first; tried: &pads[pad] local before the test, m_b3b local, pointer-walked loop (55); suspect: the game reads the g_onlineActivePlayer/g_onlinePlayers globals (0x4AED45/0x4AE724, constant addresses) not g_game.input; untested because the harness driver lacks their definitions (harness/app/carviewer.drv.cpp defines them); best score 14)
Slot 0: create or free the badge of each local player as their controller goes away or comes
back; nothing is shown while every active pad is connected.

## 0x000C2ED0 C_vt_003AB4B8::Reset

One 8-byte pair (h7w): declared as two floats and read as a CVec2, its y fell on whichever global the link put next.

esc44 wrapper (esc73): CreateEntry's own CVec2/CVec4 locals took WStrFormat 0x1B2FF0's EBX param (arg4) away
in the whole program through its direct call of FormatInt 0x589E0.

## 0x000C2FC0 C_vt_003AB4B8::CreateEntry

FUNCTION: 0x000c2fc0
(h6w 6 -> MATCH: the frame's size and position read m_label[slot] at each use. Earlier notes: h5w 45 -> 6:the padding is the global CVec2 itself, not a copy (28), offset
stored through a params pointer (12), the text width is the x of a CVec2 local without CONV_EXPOSE (6: all stack
slots right); left: one load order, the game adds pad2.x + label->size.x, ours label->size.x + pad2.x (y agrees);
20 spellings of the sum: 6 or 41-130. Before: 45; f43j 88 -> 45: CONV_EXPOSE(height) (local-exposure sweep; f11b's frame
table already had the game's {height, black} slot 0x40: the game stores height there in the entry block,
`movss [esp+0x40],xmm0` at 0xC2FE6, and ours kept it in a register until the call): the frame is the game's
0x48. white exposed 82, anchor 85, the other locals the same or worse. esc678: 88 with the real SetupTextBox in the harness (controllerremoved.r2d5.cpp; = the whole-program score; the 76 below was against the clobber-set stand-in); frame 0x38 against the game's 0x48: ours shares white's slot with black, the game keeps black apart (0x40, shared with height) and shares white's with number/texture; tried esc678 against the real callee: {white, pivot, call} block, {black .. Place} block, black declared first, `pad2 + label->size`, in all 12 combinations: 88 each (scopes do not move the packing); `text` declared before `number`: 143. esc415 187 -> 76:the params are a member array indexed from `this` (SBadgeView: this + slot*24 + 0x20.., font via the slot*3+6 index for free), Place gets a fresh CVec2(0,0) pivot (the game multiplies by its XMM7 zero, not the escaped `pivot`), pad*2 is computed before `label` is loaded, and the SetupTextBox stand-in clobbers XMM0-5 only (xmmclobber MORE!) so XMM7 lives across it. Left: the frame packing (game white at 0x10 over the texture/number slot, pivot 0x30, pos 0x38, height 0x40 shared with black; ours number 8, height 0x18, pivot 0x20, pos 0x28, white 0x30), offset.y stored before the &params lea, pad.x/pad.y/2.0 in XMM1/XMM0/XMM2 rotated. Tried esc534: {number+format} and {white, pivot, SetupTextBox} as two blocks, or as two forceinline helpers
of a local struct: 143 (frame 0x38, packs more than the game's 0x48); number block alone also worse.
Tried esc415: white/pivot block-scoped (114), number block-scoped (132), offset as a CVec2 copy (118), y-then-x (76), `pad2 + size` (76). Older: pos/height declaration order x2, params through pointer vs array view, padding as two floats)
f11b (88, no change): the two frames as lifetime sets. Game: 0x10 {texture, number, white, operator results},
0x28 {text pointer, operator r}, 0x30 {pivot, anchor}, 0x38 {pos}, 0x40 {height, black}. Ours: 0x10 {texture,
number, pivot, anchor}, 0x18 {text pointer, operator results}, 0x20 {height, r}, 0x28 {pos}, 0x30 {white, black}.
So the game's white takes the number slot and black the height slot; ours gives the number slot to pivot. Tried
(variants): pivot declared before white 88, height computed after FormatInt 110, pos after FormatInt 140, white
set up at the top or before `number` 123, black set up before SetupTextBox 123, height and pos late 167.
ptrescape.py: both callees only read the locals on both sides (no escape difference).
Creates the badge of one local player: a text box with the player number and a black frame
around it.

`CVec2 extent;`
h5w: only x is used; as a CVec2 it keeps the game's stack slot, shared with black

matching: the label through the member at each use, no pointer local (6 -> 0; with one 41)

## 0x000C32A0 C_vt_003AB4B8::MakeBackdrop

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

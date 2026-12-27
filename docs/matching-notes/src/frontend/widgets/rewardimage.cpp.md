# Matching notes: src/frontend/widgets/rewardimage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000D6250 C_vt_003AB570::BuildMilestoneTexts

FUNCTION: 0x000d6250
esc186: MATCH once the harness's Utf8ToUnicode 0x1B2C60 is the real leaf body (harness/cg1/string/utf8_real.h)
instead of an opaque clobber-call stand-in: the "two loads swapped" (text id before g_textBank->strings) was the
caller scheduling around a callee it believed writes memory. Needs PIN_METHOD for this=ECX in the driver.
Formats the ten milestone texts (text id of the list at g_modeTextIdsOn0 + 10, the needed amount
as its argument) into one block of the text heap, once.

esc44 wrapper (esc72): Func_D6320 realigns; its direct call into BuildMilestoneTexts -> WStrFormat took EBX
(WStrFormat's arg4) away in the whole program.

## 0x000D6320 C_vt_003AB570::Func_D6320

FUNCTION: 0x000d6320 (MATCH i1x 107 -> 0: the shade and the whole SetupIcon call written once per arm, and the id kept in its
argument slot (without that 92; SetupIcon with the id before the pivot also gives 0, but costs 0xBCBA0). Older: w50h 131 -> 107: the prompt block builds colour, then pivot, then textPos (the game's store order: colour xyz/w, pivot, textPos.x/y; 131 -> 109) and every vector component is its own forward store (x, y, z, w; the chained `x = y = z = v` stores z first: 109 -> 107, also in MilestoneShade); frame, slots and the prompt-text block now match; left (diff rows all follow from it): the game's SetupIcon set-up (false, &colour, &pos, this pushes and the EAX/ECX/ESI/EDI register arguments) sits BEFORE the `c` test and the colour / pivot stores come after it, ours emits the arms first. Tried w50h: MilestoneShade as a statement before the call (107, same), pivot declared after the colour fill (118), pivot through an inline `MilestoneOrigin(&pivot)` in the argument list (118); older w27b 147 -> 131: one `colour` local for the prompt text and the icon (the game shares the slot, 142; frame still 0x48 vs 0x38), and the icon colour chosen by an inline helper evaluated inside the SetupIcon argument list (MilestoneShade, 131); a `c ? 0.15f : 1.0f` ternary pair was 171, text colour shared with the pivot 221. Left: the game pushes SetupIcon's stack arguments before the `c` test, ours after the arms.
esc522 291 -> 147:real SetPromptText/GetFeIcon bodies in the harness (conv SAME; the symmetric GetFeIcon sink swapped id/kind), pos/size scaled memberwise (`pos.x = ..`, `size.x *= 1.3f`: no CVec2 copy-out), the anchor computed in place (`pos -= ext * 0.5f`, the game passes &pos), mode 2's goto into the halving, pivot after the colour; BEHAVIOUR FIX: mode 2's (20, 70) margin only moves the anchor, SetupIcon gets size * 0.8 (0xD654C stores the product, the adds stay in XMM0/1). Left: frame 0x48 vs 0x38 (the game shares the text block's slots with colour/pivot), the SetupIcon pushes before the `c` test (ours duplicates them per colour arm). Tried: ext *= in place (282), colour before the mode chain (217), text locals reversed (151), a switch with fall-through (186), the second `if (mode == 2)` add (192))
Builds the milestone icon (kind `mode`, id `index`) next to its anchor: allocates the sprite,
optionally puts the prompt text on it (when the 0x0C sprite exists) and scales/offsets the icon
by kind (1: x1.3, 2: x0.8, anchored as if 20 x 70 bigger).

The game lays mode 1 out falling into the `ext = size` copy shared with the default and jumps
from mode 2 straight to the halving (0xD6533 -> 0xD64A7): a goto, not an if/else chain (esc522).

## 0x000D65B0 C_vt_003AB570::Release

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

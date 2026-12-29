# Matching notes: src/frontend/screens/recordsselect.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 238 of config/xcu/header_profiles.csv): the one picture of the choice screen (q22x).

## 0x00089A20 C_vt_003ABF7C::Slot0

FUNCTION: 0x00089a20 ?Slot0@C_vt_003ABF7C@@UAEXXZ
Choice screen update: accept confirms the highlighted row (page 0 stores the first choice and moves
to page 1, page 1 stores the second and leaves), up/down move the highlight, back returns to page 0
or leaves.
(f3c: the up and down moves share ONE `m_68 = m_0c; return` tail behind `up && Prev() || down && Next()`;
the compiler duplicates the tail per arm, and only then forwards the stored row into the reload, which
puts `movzx edx, dx` after the store. With one tail per arm the down move's movzx came before the store
in a fresh register (7, worked by esc324/esc573 as a regalloc tie).)

## 0x00089DC0 C_vt_003ABE0C::Func_89DC0

FUNCTION: 0x00089dc0 ?Func_89DC0@C_vt_003ABE0C@@QAE_N_N@Z
h4l 21 -> MATCH: the whole screen-state block (SetCurrentScreen's four stores) in front of the fader block, not in the
order the scheduler left it in the game, together with the m_04 store behind the if (either change alone: 21 / 28).
History before the match: esc328 24 -> 21: the dead CVec4 moved from the body into a call-free inline helper (R11) and Func_D5DD0's stand-in in the P23_D5DD0_EBX form now takes this in EBX directly as the game; left: the game keeps `view` in ESI and re-reads it from [ebp+8] after D4700, ours keeps it in EDI; m_04 store after the if with D5DD0 in EBX: 28 (still worse); esc304: Func_D5DD0's stand-in with the game's body shape (P23_D5DD0_SHAPE: member stores, three Allocs, an escaped CVec2) takes this in a register like the game, 24 -> 22, but ESI where the game has EBX; giving the stand-in ESI/EDI-param calls (the game's SetupFontText/SetImage) moves it to EDI and then the stack; with this in a register the m_04 store after the if (the game's place) scores 29: the game keeps `view` in ESI and reloads it after Start/Update, which needs D5DD0's this in EBX first; esc257: ddc's `view->m_04 = 0` before the help-line test (the game stores it after the two calls; sunk by the compiler) 31 -> 24 (ddc 22): this now in EDI loaded once, the game ESI and reloaded after D4700. Before: the screen pointer lives in EDI (the game: ESI, reloaded after the 0xD4700 call, `this` of Start/Update) and a few scratch registers (layer in ECX/EDX swapped) follow from that; frame, call order and store order match; tried: dead CVec4 for `and esp,-16`, escaped globals for the store order, member vs __stdcall free function, no `screen` copy local (same 43), no dead CVec4 (58: frame not aligned, this in EBP), `layer+1+1` index; suspect: live-range split of the stack `this` around the Start/Update ESI calls, maybe SetCurrentScreen inline + phase=0 / an inlined fader Open helper (untested); esc113: fader lo/hi reads through the global at the top (esc112 rule) fix the fader block, 43 -> 31; what is left is the `this` register (ESI in the game, EDI reloaded in ours))
f7d (21, unchanged): CONV_STACK_THIS is not what puts `this` on the stack here (without it: same code for the
m_04-after-the-if forms, 28; 48 for the current form), the driver's constant `this` push does. With m_04 after the if
(the game's place) VC reloads `this` from [ebp+8] as the game does, but picks ECX at entry, EDI from the global
store (clobbered by Refresh's EDI, so reloaded before the m_04 store) where the game holds ESI from entry across
Reset and reloads once after D4700 (ESI is Start's `this`): a register choice, ESI vs EDI. Forms tried on top of
it: `this` cast at each use, a view local only after D4700, a second local `again` after D4700: all 28.
Makes the screen current and opens the front-end fader in mode 8 (CB3BackgroundComponent::Open expanded),
with the help line when `flag` is set.

## 0x00089EE0 C_vt_003ABE0C::Slot0

`g_widgetMgr.m_w0D08.SetText(text, 1, 0, 140.0f);`
q33x: a plain number: 0x395D54 is carstatbars.cpp's constant

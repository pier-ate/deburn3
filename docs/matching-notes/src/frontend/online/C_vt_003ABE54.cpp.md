# Matching notes: src/frontend/online/C_vt_003ABE54.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00098050 COnlineScreen3ABE54::Activate

`SetMenuBody(&m_44[2], g_textBank->strings[0x3BB], (void *)kInviteChoiceTextIds, 4, 4);`
q10x: was the bare address 0x393524

## 0x00098370 COnlineScreen3ABE54::Slot0

esc79: the game reads `bits` before the byte store that could overwrite it (an inlined helper's argument).

## 0x00098680 COnlineScreen3ABE54::Func_98680

FUNCTION: 0x00098680 ?Func_98680@COnlineScreen3ABE54@@
The keyboard widget's navigation by the pads and the menu buttons (states 1 and 2 of Slot0).
MATCH: one if / else-if chain with the Play call written in each arm (no returns in the arms, no goto).
Tried and worse: goto play/closed/right labels (155, 79), a bool closed flag (171).

## 0x000988D0 COnlineScreen3ABE54::Func_988D0

The keyboard widget's typed text (m_w0F40 + 0x30D4 = 0x553F44). The game re-reads it at every use
(esc177): a `name` local took EDI and pushed `this` to the stack.

## 0x000989F0 COnlineScreen3ABE54::Func_989F0

esc177: this=EDI once the typed text is re-read at every use; the EBX zero register (and the frame's
spare dword) comes from five zero stores before tail merging (m_e0 = 0 on each of the three paths);
the item's type is read straight off the item array (no item pointer); FeSetPrompt for the prompt.
FUNCTION: 0x000989f0 ?Func_989F0@COnlineScreen3ABE54@@QAEXXZ
Takes what was typed in the keyboard widget: page 0 is the name (copied as UTF-16 and UTF-8), page 1
the password (4..17 characters, else a prompt asks again). Then refreshes the page's menu item.

## 0x00098BC0 COnlineScreen3ABE54::Func_98BC0

FUNCTION: 0x00098bc0 ?Func_98BC0@COnlineScreen3ABE54@@
(esc151: MATCH from BuildText calling SetupTextBox through the member (frontend/textpanel.h; the sprite then
takes ESI and text/texture EDI/EBX, no EBX zero) and the panel anchor/size statics the right way round:
anchor 0x405180 (64,304) in ESI, size 0x405188 (512,96) in ECX, height = size.x - 16)
Rebuilds the help text and replaces the text box and its panel.

## 0x00098D20 __declspec

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

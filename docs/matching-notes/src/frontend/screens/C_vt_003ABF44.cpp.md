# Matching notes: src/frontend/screens/C_vt_003ABF44.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00080290 C_vt_003ABF44::Show

FUNCTION: 0x00080290 (f7d 13 -> MATCH: the menu array through an `items` local, used for item 0's stores and as Setup's argument (the f6c lever of 0x7B970): the game's late &list EDX / &items ECX leas and the CX selection copy; history: esc340: 53 -> 13 by escaping g_feCurrentScreen/g_feFlag_55927F/g_feScreenTimer/g_feScreenPhase in the driver (escapeaudit: address-taken / field of g_feObject); without the escapes LTCG sank the four global stores below the menu-item stores; left: scratch tie, the game builds &list in EDX late and &items in ECX (ours ECX early, EDX), and the selection copy temp CX vs DX; tried esc340: a named CFeListPos *list for the pos/count stores and the Setup arg (13, no change); earlier: CONV_STACK_THIS, inlined build-menu helper, int zero for the flag store, help-string local hoisted (70), no help local (68), switch on a copied int selection; best score 13)
Makes this the current screen: builds the four-entry menu with its caption and help line, opens the
grid panel and shows the page for the cursor.

`if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {`
BEHAVIOUR FIX (b2x): 0x80297 compares with 0x559F8C, not this screen (0x55A394)

## 0x000804D0 C_vt_003ABF44::Slot0

FUNCTION: 0x000804d0 ?Slot0@C_vt_003ABF44@@UAEXXZ (MATCH: list.pos-- / ++ in place, `int selected = list.pos`, break out of the switch to the shared Func_806D0; ddcb4)
Per-frame input of the menu: back leaves (phase 4), up/down move the cursor (re-laying out the grid
panel), accept on the last entry continues (phase 3).

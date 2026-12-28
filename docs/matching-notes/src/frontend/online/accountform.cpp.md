# Matching notes: src/frontend/online/accountform.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AC02C: the game's source file of row 246 of config/xcu/header_profiles.csv. Part of accountdetails.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0008E0C0 COnlineScreen3AC02C::Slot0

FUNCTION: 0x0008e0c0 ?Slot0@COnlineScreen3AC02C@@UAEXXZ
(esc67: matches once Func_D5DA0 takes the mask as one unsigned __int64 (`*d | 4` loads lo then hi). The harness
needs config/function_starts_vtable_agent.csv without the false start 0x8E800 or its window stops at the jump table.)
Per-frame update in phase 5 for the account form. State 0: the form's list (up/down move, left/right
edit the entry under the cursor, accept on the last entry leaves, back goes back); 1: the keyboard
(as the lobby name screen's); 2: the error prompt; 3: waits for the account request. this = EBP.

## 0x0008E8D0 COnlineScreen3AC02C::Func_8E8D0

FUNCTION: 0x0008e8d0 ?Func_8E8D0@COnlineScreen3AC02C@@
j1o 10 -> MATCH: cases 1 and 2 each end in their own SetItemEnabled + return instead of `goto check`. VC merges the
copies backwards, so the call's ESI / EDI set-up comes out in the game's order, and the prompt text moves to EDI.
(Older: i8o 142 -> 10: BadEntry expanded per error, CheckForm and return in each arm instead of one hand-made tail (VC merges them as the game does). Left: the length failures' text / button index in EDI / EBP (ours swapped), ESI / EDI set-up order before the last SetItemEnabled. History: ~116 of ~446 lines differ: the game keeps ONE prompt tail (text in EBP) at the last-char e-mail copy with the strchr-failure copy after the ret jumping back into it; ours merges the tail at the last copy and keeps text in ECX, and the length-fail tail uses EDI/EBP swapped; tried: goto prompt with break/badmail label, g_fe_550E8C escape (fixed the store order))
The typed text was accepted: stores it in the field the form is on (0 name, 1 password, 2 its
confirmation, 3 e-mail) and checks it. A bad entry shows a message; otherwise the form can go on.

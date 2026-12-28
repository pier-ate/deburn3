# Matching notes: src/frontend/online/accountdetails.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`static const unsigned s_daysOfMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };`
0x00392CF8 (q10x: twelve, by month - 1)

## 0x0008F580 COnlineScreen3ABF3C::Slot0

FUNCTION: 0x0008f580 ?Slot0@COnlineScreen3ABF3C@@UAEXXZ
i7o 640 -> MATCH: the stand-ins of its callees repaired first (the game's registers for the box's Setup, the scroll bar's Init
and the Release calls; the real COption bodies; NumRows calls ceil), then the record and its two strings as locals here.
Per-frame update of the date-of-birth screen in phase 5. First the terms download is polled; then by
state: 0 the date list (up/down move, left/right edit the entry, accept on the last row creates the
account or opens the terms), 1 the keyboard, 2 waits for the account request, 3 the error prompt,
4 waits for the terms, 5 shows them, 6 the parent's e-mail list. this = EBP.

## 0x00090BC0 StartEaTosDownload

The e-mail check's message box (text with the prompt's two buttons); 0x90C50 expands it in three arms,
one of them reading the text by id inside (esc253, from ddc).

## 0x00090C50 COnlineScreen3ABF3C::Func_90C50

FUNCTION: 0x00090c50 ?Func_90C50@COnlineScreen3ABF3C@@
j1o 11 -> MATCH: every arm ends in its own SetItemEnabled(1, IsEmailValid()) + return instead of one after the ifs. VC
merges the copies backwards: the call's ESI / EDI set-up and the prompt's EDI / EBX are then the game's.
(Older, answered by that: w54b: the game's arms 1 and 2 are one text web (EDI in both: `mov edi,[eax+0xf60]` / `[eax+0xf64]` then a shared tail at 0x90E4D, button indices in EBX) while arm 3 (own expansion) has the index in EDI, text in EBX; a probe with a shared `const unsigned short *text` assigned in arms 1 and 2 and one ShowEmailPrompt(text) after them (valid path through a goto, not applied) still gave text EBX (51: the phi does not raise the web's rank); score 11 (esc253, was 49): ddc's if/else-if arms with ShowEmailPrompt/ShowEmailPromptId helpers; left: text EBX vs game EDI and the button index register swapped (ddc 11 too); button2-first in the helper 13; esc276: FeSetPrompt / FE_SET_PROMPT_DIRECT in all three arms, a `bool ok` local for the tail: all 11 (note the tail loads ESI before EDI=1, CheckEmail 0x90F00 the other way round). Older note: differs only in register allocation: shared prompt tail has text in EBX/button idx in EDI (game: EDI/EBX), strchr args in EAX (game EDX); tried: CheckEmail call vs expanded, text local shared vs duplicated, goto layouts, button2 declared before button1 in the tail (51 -> 49); suspect: the prompt arms are separate copies merged late, or FeSetPrompt-style helper expansion; best score 49)
The e-mail was typed: copies it into the date record and checks it. Too short, no '.' or '@', or ending
in one of them shows a message; otherwise the form can go on.
esc326 class: register tie (text EBX/EDI and the button index swapped; the tail's ESI-before-EDI set-up of
SetItemEnabled follows from it: CheckEmail 0x90F00 sets EDI first, as the esc293 rule says); skip class.
f38w (11, unchanged): the arm form does not reach the code at all: a function-scope `text` assigned per arm, a
per-arm text local, a strings local, ShowEmailPromptId(id) in all three arms, ShowEmailPrompt(text) in all three
and an `int id` local all build the same 11. Arm 3 differs from arms 1 and 2 in the game by more than registers
(first-button load before the strings load, `push 2` before the this set-up), which ours reproduces from context
alone, so arms 1 and 2 are probably ONE expansion in the game (text a two-definition value: EDI, taken before the
button index); one shared ShowEmailPrompt(text) after the arms still has text in EBX here (51, needs a goto).

# Matching notes: src/frontend/online/online_004.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000A6EE0 COnlineScreen3ABDF4::Open

FUNCTION: 0x000a6ee0 ?Open@COnlineScreen3ABDF4@@QAE_NXZ
(esc126: HarnessOpen calls Open after ALIGN_PROVIDER(), the game's caller 0x6EEE0 being realign8; `wide` is [100];
esc128: the last register, Func_A86D0's this in EAX, came from addressing A86D0's tables from `this`.)
Becomes the current screen: reserves the row texts, shows the lobby's name and the page widgets,
resets the menu and (unless the buddy client is in state 6) logs the player in to the buddy service
under the lobby name.

## 0x000A71E0 COnlineScreen3ABDF4::UpdateMenu

FUNCTION: 0x000a71e0 ?UpdateMenu@COnlineScreen3ABDF4@@
States 0 and 9: the main menu (this EAX). Accept runs the selected entry, back asks to leave.
Cases 0 and 1 each carry the whole accept tail: the duplicated zero stores (counted before the
identical tails are merged) are what give the game its constant zero in EBX (esc50).

## 0x000A7410 COnlineScreen3ABDF4::Func_A7410

esc593 (esc577's sublink fix): Func_A76D0's frame is aligned in the game too (its by-value CVec4 colour copy
temporaries), but its two direct CSfxPlayer::Play calls carried that aligned context down to FindSound
0x1C9E50, which lost its EBX id in the whole program (keep-ddmin culprit on the C_vt_003AD188 path). Called
through this forceinline wrapper the path keeps EBX (esc575: wrap the calls, not the game's own objects).

## 0x000A76D0 COnlineScreen3ABDF4::Func_A76D0

m10l (3): pos, scroll, top or shown copied out with memcpy 3-20; 7 forms.
m12l (3): 16 forms of the clamp written out here 11-21 (the same 16 on 0xA3460, which parts at the same place: 2-16).
m17s (19 forms, 3 holds): equal arms on the count or position stores 3; on the colour copy, prompt flags or scroll read 34-79.
FUNCTION: 0x000a76d0 ?Func_A76D0@COnlineScreen3ABDF4@@QAEXXZ (MATCH m39x 3 -> 0, computed with tools/regorder.py --blocks: the block behind the clamp cut at `flags` lowers the key of `top` (80 -> 40) below that of `shown` and `cur`, both live past the sum. History: esc257:ddc's form, m_24/m_26 written through a CFeListPos view pointer with top = pos + scroll read after SetCount and the prompts widget in a local, 16 -> 3; left: the sum in AX where the game uses DX (regalloc only); view->pos vs m_24 = top same 3; esc128 tried before: q = p; q += scroll, short add, int p, a sum local; esc576: top from ListSetCountInline's return value (8; 35 stored directly), view declared before SetCount, scroll + pos (3), permuter 600 s mix (3); best score 3)
m13l (3, unchanged): the game keeps `shown` (EAX) busy at `mov dx,cx`. Equal arms on the pos load, on shown and on the
clamped cursor (0xA3460's form) 3-96: they take DX only with the clamp's own registers changed (16-23).
f38t (3, unchanged): ListSetCountInline with the count store after the pos store 12 (the m_2a store leaves the
cmp/jl pair, the sum stays in AX). Same idiom as 0xA0BF0's tail (scroll bar pos = cursor + scroll).
f38w (3, unchanged): the view written by an inline setter (pos + scroll, total) with unsigned short / int
parameters 3; `shown` reused for the Style index (to keep EAX busy over the sum) 3.
State 2 (the game list): refreshes the nine rows from the lobby list, then handles the pads: up/down
move the cursor (scrolling at the ends), accept asks for the picked name, back returns to the menu.

m39x: only for the match. All arms are equal and leave no code; the two tests keep `cur` (CX) and `shown` (EAX) busy
past the sum above, so `top` takes DX as in the original (0xA7797).

## 0x000A7FF0 COnlineScreen3ABDF4::ResetMenu

FUNCTION: 0x000a7ff0 ?ResetMenu@COnlineScreen3ABDF4@@ (MATCH with the SetMenuItem __forceinline helper, ddcb4)
Back to the four-entry main menu (this EDI); leaves any lobby game still open.

`CONV_ALIGN_NEED();`
W in the game: PollLeavePrompt 0xA8E60 pads for it (esc97)

## 0x000A80F0 COnlineScreen3ABDF4::Func_A80F0

`g_widgetMgr.m_w0F40.Func_CED80B(g_widgetMgr.m_w0F40.m_19 ^ g_widgetMgr.m_w0F40.m_18,`
b3x: m_19 first (0xA812B)

## 0x000A8330 COnlineScreen3ABDF4::Func_A8330

FUNCTION: 0x000a8330 ?Func_A8330@COnlineScreen3ABDF4@@QAEXXZ
(esc139: the old residual, mov eax,size before lea ecx,pivot, was SetupAnchoredRect's declaration
order; it matches with the (pivot, size) declaration, R9.)
Opens the game list (state 2): a framed text box with a background panel, the scroll bar and
the page hint, and clears the nine row styles to the fade colour (this EDI).

## 0x000A86D0 COnlineScreen3ABDF4::Func_A86D0

FUNCTION: 0x000a86d0 ?Func_A86D0@COnlineScreen3ABDF4@@QAEXXZ
i4o 75 -> MATCH: the nine records are one `for` loop that VC unrolls (written out by a macro, rows 3-8 stored `style`
first), m_4c before text, and the header stores in an order found by an order search.
(older notes; w56b (not changed, 75): rows 0-2 of the unrolled records already agree with the game; rows 3-8 emit the cell-fn `style` store (+0x11c, +0x14c ..) first where the game stores m_4c, fit, text, style, and the head loads m_454 into ECX with the two CVec2 temp words in EDX/ECX where the game pushes ESI first and uses it for all three; frame 0x14 vs 8, the 9 unrolled style/callback records are interleaved differently (game: colour copy, floats via [esp+8]/[esp+0xc] temps, table words in between) and the column tables are written in another order; behaviour is the same; esc128: every table addressed from `this` (no cols/extra/fns/styles pointer locals) gives this=EAX as in the game (was EDX, which cost the caller 0xA6EE0 its MATCH) and 483 -> 407; pointer locals for cols/extra/fns only: 480)
Fills the menu's row styles: every row gets the normal colour, the small font and its text slot; the
column tables start at 8 / 26 (and 216 for the extra column).

## 0x000A8BA0 Func_A8BA0

FUNCTION: 0x000a8ba0 (MATCH: spritePos local, y += 2, root loaded into a local, then the pos store; ddcb4)
Sets up the help text box after a pop-up state (called from RestoreState): hides the prompt
widget, copies the layout into the text widget g_widgetMgr+0x4160 and builds its frame sprites.

## 0x000A8EA0 COnlineScreen3ABDF4::PollLobbyRequest

FUNCTION: 0x000a8ea0 ?PollLobbyRequest@COnlineScreen3ABDF4@@ (MATCH with the Play tail written in each case, ddcb4)
State 8 (waiting for the lobby while leaving): any answer backs out of the screen.

## 0x000A9120 COnlineScreen3ABDF4::Func_A9120

FUNCTION: 0x000a9120 ?Func_A9120@COnlineScreen3ABDF4@@QAEXXZ
(esc253, from ddc: back arm inside the pad loop and an if/else-if chain for the rest; the previous body had
lost the back arm's code entirely.)
State 5 (the page list is shown): navigation of the 0xF40 widget by the pads and the menu buttons;
back (any pad's sixth repeat) returns to the main menu.

## 0x000A94C0 OnlinePromptCallbackB

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

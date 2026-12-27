# Matching notes: src/frontend/screens/posteventpage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file (q37x).

One prompt-list row: text, not enabled, not highlighted (esc545: through this setter the induction pointer is the
game's EDI+0xD and the constant 8 is no longer hoisted into EBX).

## 0x00087600 CMaskScreenView::Func_87600

FUNCTION: 0x00087600
Rebuilds the prompt list from the rows the front end shows (g_frontEndRequest+0x24 bits 1, 2,
4 and 8: one list entry each) and re-lays out the vertical menu (the help bar decides its place).
h1l: an if / else with SetMaskItem in each arm (a `?:` argument put count and the text in each other's register, 55);
no local for the item array (esc409).

`switch (g_frontEndRequest.m_promptRows & bit) {`
esc389: 0x463C9C (+0x24), not +0x1C

## 0x00087860 CMaskScreenView::RefreshButtons

esc682 (esc568 wrapper; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): Init called
FormatTextArgs 0x7CC90 directly.

## 0x00087900 CMaskScreenView::Init

FUNCTION: 0x00087900 (match_m20: m_49 branch = `else if (flag) {49=1; 4c=1} else {49=0; 4c=1}` (if/else inside one arm gave setne), caption bump allocation through a local; esc112: the fader block's lo/hi member reads)
The dead CVec4 gives the game's realign16 frame (alignscan: provider, entry not aligned); without it the
callers 0x87AD0/0x87B40/0x87BA0 pad and Init's this moves from EBX to the stack (R7d/esc43).
(0xC8F10 FeTitleSetStyle (frontend/widgetmgr.h) sets the caption style without a text.)
Opens the screen: `list` is the (position, count) pair of the menu list (null: none), `id` the
text id of the caption (>= 0xF90: no text).

esc112: the layer numbers are separate member reads, +1 first, here after the m_active store (the game's order).

## 0x00087D30 CMaskScreenView::Func_87D30

esc538: the flag goes through a setter so the `ready || m_48` value is materialised (AL) and stored once.

## 0x00087DE0 C_vt_003ABE3C::Slot0

FUNCTION: 0x00087de0 (history: was NONMATCHING; w3b permuter 28 -> 0: a dead `bank = g_textBank->strings` read at the top of the help arm (the game keeps the bank pointer in a register before the text pick) and the text store after list.pos; older notes: esc538 100 -> 28: the w0D80 flag store goes through a forceinline bool setter (SetW0D80Flag), so `ready || m_48` is materialised in AL and stored once; with that the zero constant lives in ECX only up to SetHelp and later tests are `mov al; test al,al` as the game (the zero register was a consequence of the per-path constant stores); the driver's SetArrow stand-in now takes this in EBX (two longer-lived locals, conv SAME; 100 -> 92 on its own). Left: the else arm loads m_28 into ECX (game EAX, then `mov ecx,this` before the store) and the m_48 copy after the join uses DL (game CL): 1 byte longer (`mov [abs],ecx` vs `a3`); tried esc538: m_28 through a local (28), a Release stand-in with a real store through this (it then takes ESI). esc387 115 -> 100 with a BEHAVIOUR FIX: the arrow switch reads 0x463D40 (g_frontEndRequest+0xC8), not m_1c (+0x1C); SetArrow's value is an int (the game pushes the full dword at +0x18); `ready = a && !b; w0D80.AC = ready || m_48;` (the game's shared `mov al,1` store; if/else arms 118, a char `!= 0` setne 121); help text stored before list.pos (game order). Left: ours stores the constant per path instead of one `mov [m],al`, and the zero register. Earlier: the `and esp,-8` frame, call set-ups and branch layout match; the game holds the zero constant in ECX only up to the SetHelp call and tests later bytes with `mov al,[m]; test al,al` / immediate 0, ours keeps zero in EBX for the whole body (cmp [m],bl; mov [edi+4d],bl; sub eax,ebx); tried: if/else vs `ready || m_48`, bool local init-false, stand-ins with ALIGN_NEED on SetHelp/SetArrow/Release)
Per frame while the screen runs (phase 5): shows or hides the help text when the status flag
changes, then (nobody on the pick list) resets the arrow and updates the active online player.

`const unsigned short *help = g_textBank->strings[0xC1];`
esc142 help-bar form

`switch (g_frontEndRequest.m_seriesMedal) {`
esc387: 0x463D40 (+0xC8), not +0x1C

## 0x00087F40 CMaskScreenView::Func_87F40

FUNCTION: 0x00087f40 ?Func_87F40@CMaskScreenView@@ (h6d 25 -> MATCH: the back arm's four stores once, before PlayFeBackSound(), with the timer read into its local before the flag and the stores in the order 557A68, timer, phase, flag. History: esc627: still 25;the game stores flag/557A68/timer/phase before the m_backStarted jne (both arms share them), but the stores written once before PlayFeBackSound() give 38 (flag, 3, timer, phase order) / 44 (phase first), and only the flag store hoisted above the test 38: the per-arm form stays best; esc259 38 -> 25 with ddc's body; earlier: only load scheduling: the game loads `mov al,[edi+4c]` / `movsx edx,[b38]` before the sound-flag test and the timer xmm0 after it, and indexes the signed bytes with ECX (ours EDX, shifting the jcc offsets by 1); ours loads the timer first; tried: BeginScreenExit helper vs open-coded stores with the pad in a local, CFeListPos pos index, 557A6C last, store order of flag/557A68, sv31_06: open-coded exit with g_onlinePlayers[4] for b38 and 557A6C stored last (38, same), 557A68 before the flag in the back arm (43); suspect: register preference, ours gives m_4c ECX and b38 EAX so the sfx-flag load is scheduled first; best score 38)
Per-frame input of the mask screen. With the session flag set the prompt of the screen's kind
(m_38: 0 results, 1 select, 2 confirm, 3 countdown) is polled; otherwise back leaves (when the
mask allows it), and with the button bar showing the pad moves the selection (+4 of the
signed bytes at +0x2C) or confirms, without it accept starts the fade-out.

## 0x00088380 CMaskScreenView::PromptCountdown

FUNCTION: 0x00088380 (CONV_ALIGN_NEED(): the alignment pad of its caller 0x87F40 needs this callee to hold an 8-aligned object; MATCH with it)
The countdown prompt: answer 1 leaves for phase 3 (state 0x45); otherwise the timer runs down
and the screen is left (Func_88720) when it expires or every player finished, else the
remaining time is formatted into the prompt text.

## 0x000887C0 CMaskScreenView::Func_887C0

`if (m_3c > 115.0f) {`
q33x: a plain number: 0x3A1234 is carviewcamera.cpp's krShotFovWidest

`extern float g_boardCellSizes[9];`
0x003EAFF4 (b6x: a table of its own, not g_fe_3EAFEC's [2]-[10])

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`float g_boardCellSizes[9] = { 15.0f, 170.0f, 100.0f, 110.0f, 115.0f, 5.0f, 5.0f, 5.0f, 5.0f };`
0x003EAFF4 (q25x: with krSessionWaitSeconds the rest becomes start-up code)

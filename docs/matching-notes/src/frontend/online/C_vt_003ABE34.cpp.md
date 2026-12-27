# Matching notes: src/frontend/online/C_vt_003ABE34.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`const CVec2 kErrorPivot(0.5f, 0.5f);`
0x00405E98 (q38x: in the order of the addresses)

Link-only escape (p572, esc229 linkctx.py kind 2): the online/front-end harnesses escape these (fe_standins.h,
online_globals.h drivers); the game reloads them after pointer stores. /OPT:REF drops the array.
Not g_feFadeDuration: escaping it cost 8 front-end functions (its load scheduled later: finallink_esc229).

## 0x000B3020 COnlineScreen3ABE34::Activate

FUNCTION: 0x000b3020 ?Activate@COnlineScreen3ABE34@@
esc143: the help text read into a local first (esc141 help-bar form); the harness calls this unaligned
with the this=EAX/help=EBX SetHelp stand-in (SS_CA090_HELPEBX).
Makes this the current screen: text buffers, the title widgets and help line, then either
continues the connection (a session message is pending) or shows the sign-in text, and plays the
front-end cue once.

## 0x000B3340 COnlineScreen3ABE34::Func_B3340

FUNCTION: 0x000b3340 ?Func_B3340@COnlineScreen3ABE34@@
i1o 148 -> MATCH: real members instead of byte-offset locals, the list pointer set in each arm after the count. (History: w56b: named walking pointers `t++, it++` in the user loop (the game's loop adds 4 / 8 to esi / edi) 148 -> 162 (121 insns vs the game's 116), reverted; structure/callees/order right; register homes differ: the game keeps this=ESI (reloaded once from the stack), users count via EBX, EBP=1 hoisted at entry and shared by m_110 and list->count, and walks texts/items by pointer (esi/edi) in the user loop with the item[0]/[1] stores after the branch; ours this=EBX/users=EBP and index loops; tried: one build only, structure from the disassembly; esc404 (ours now this=EBP, the game ESI with the constant 1 hoisted into EBP for m_110 and the else arm's list->count): `int n = users->m_count` + list pointer assigned per arm + texts[i] read at both uses + text-then-enabled item stores (157), item[0]/[1] stores in game order text/enabled/text/enabled alone (151); kept the original (148))
Starts the sign-in list: closes the open widgets, makes sure the Live user is in state 2 (not 3),
fetches the signed-in users into +0x6C and builds the menu (two fixed entries then one per user,
texts at +0x2D0, items at +0x17C, the list position at +0x2CC) before showing it.

## 0x000B34F0 COnlineScreen3ABE34::Func_B34F0

esc602: the CVec2 temporary in a call-free inline helper (as ClearTextBoxOffset below, R11). Written in
OnlineEnterWait's body it made OnlineEnterWait an aligned-class caller of Func_D4700, and AddHint 0xD3F30 /
Func_D45E0 0xD45E0 lost their EBX `this` for the whole program (keep-ddmin + stub search: this object, this
function; sublink with the helper: both EBX = game).

## 0x000B3840 OnlineEnterWait

FUNCTION: 0x000b3840 ?OnlineEnterWait@@YAXXZ
(esc151: MATCH with SetupTextBox called through the member m_30 (as BuildText in frontend/textpanel.h) and
the harness g_widgetMgr storage covering m_w7634 (online_standins.h: it overlapped g_fe_56F598))
Leaves the open prompts and the passcode widget for the waiting state: replaces the help text
box and its panel, and shows the wait text (0x12) with the title bar (0x76).

esc121: ShowTextPanel (frontend/textpanel.h) written out: the panel's texture read, then BuildText's
own read (`root`) and its store order.

esc151: the sprite stays the member (store, then call through the member), as in BuildText.

## 0x000B3A80 COnlineScreen3ABE34::PollUserState

FUNCTION: 0x000b3a80 ?PollUserState@COnlineScreen3ABE34@@
esc126: MATCH with the OnlineScreenAccept() helper (source order 557A68, 55927F, 557A6C); the game emits the
557A6C store first anyway, so the emitted store order is not the source order (hand-inlined 6C-first: 23).
Polls the Live user: when signed in (state 5) it leaves for the screen phase and plays the cue,
on an error it shows that error's message prompt (this=EBX).

## 0x000B3E70 __declspec

FUNCTION: 0x000b3e70 ?Func_B3E70@COnlineScreen3ABE34@@
Matched by permuter_tier2_1104, tidied by tools1104b (which restored size = 32.0f: the permuter's -1 matched only
because the harness masks the float pool address; the game stores .rdata 0x3B17C8 = 32.0). What the permuter
changed from the score-89 version (esc157-170: a function-wide EBX zero): no bool locals for the m_active tests,
no `int root` copy (the text-box Alloc reads m_textureId itself), `a = b = -1` written separately is the same.
Kept from before: the struct local { empty[0x1E]; name } (esc155: the name spill to [ebp-0x18]), the call-free
ClearTextBoxOffset helper (R11), noinline + CONV_STACK_THIS (the two callers keep calling it, ret 4).
Shows the passcode entry for the chosen account: formats the prompt text with the account's name, puts
it in the text box with its panel (like OnlineEnterWait), resets the passcode to "0000" and enters state 3.

## 0x000B4350 COnlineScreen3ABE34::Func_B4350

FUNCTION: 0x000b4350 ?Func_B4350@COnlineScreen3ABE34@@
(esc84: MATCH once the 0xD5AD0 Release stand-in is a leaf that reads `this` as a shift count: the game
pushes ECX after the call because the real leaf never writes ECX.)
Passcode entry (state 3): appends the typed pad character (shown as `*`), accepts the four-character
code with A (sends it, state 2), and removes the last character / leaves with B.

## 0x000B4520 OnlineShowBackPrompt

FUNCTION: 0x000b4520 ?OnlineShowBackPrompt@@
Pads (`push ecx`) because it calls SetPromptTexts (W) directly: the written-out prompt form (esc97).

## 0x000B4590 COnlineScreen3ABE34::PollExitPrompt

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

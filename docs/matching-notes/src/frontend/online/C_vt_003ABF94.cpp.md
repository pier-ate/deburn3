# Matching notes: src/frontend/online/C_vt_003ABF94.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000923F0 COnlineScreen3ABF94::Slot0

FUNCTION: 0x000923f0 ?Slot0@COnlineScreen3ABF94@@
i1o 226 -> MATCH: `break` (not `return`) after the back cue of cases 0 and 1 keeps the top copy of the cue where the
game has it; case 19 calls a twin of PollDialog4.
The screen's per-frame update: the lobby kick-out, the buddy-server reconnect and the roster
list size, then the per-state input polling (a jump table over m_state).

## 0x000931B0 COnlineScreen3ABF94::PollBrowseInput

FUNCTION: 0x000931b0 ?PollBrowseInput@COnlineScreen3ABF94@@
(formerly not matching: formerly not matching: `this` now arrives directly in EDI like the game (esc29: driver). Left: the game keeps ESI (MenuAccept\'s this) saved to every exit, ours shrink-wraps it (`pop esi` right after the MenuAccept test); ltcg-matching.md "does *not* shrink-wrap", unsolved; tried a named `CInput *in` local)

## 0x000932B0 COnlineScreen3ABF94::Func_932B0

FUNCTION: 0x000932b0 ?Func_932B0@COnlineScreen3ABF94@@QAEXXZ (k2o 6 -> MATCH: the harness's FormatWithText stand-in no longer keeps the name's address; the link had 0 already. i8o 97 -> 6:FeSetPrompt per case instead of two hand-made shared tails (VC merges them itself), FormatPresence by value. Left: one scheduling pair before FormatWithText (`mov eax,[esp+0x10]` one row early). History: w56a 153 -> 97, instruction count now 378 vs 380: case 7's text is a named local loaded before the button loads (`text = strings[0x250 / 4]`: the game hoists it into EDI before the button indexes), promptA's `button2 = 0` declared before `button1 = 0` (the game's `xor ecx` before `xor edx`; case 7's and promptB's keep button1 first), the presence name as ONE `CUtf8Text name` whose `.text` GetPresence fills (frame 8 as the game, was 0x10 with a separate pointer local + copy); left: the game copies name.text through EAX onto itself (`mov eax,[esp+0x10] ... mov [esp+0x10],eax`, 2 rows; a COnlineName / CUtf8Text(name) temporary goes to a new slot = frame 0x10, 153), promptB's text lands in ECX and the button index in EDI (game EDI / ESI; promptA already matches), the zero of case 6 in EAX (game EBX), and the m_name `lea` pushes pick EDX/ECX/EAX in another order; promptB's `button2`-first order made no difference (152); esc389 BEHAVIOUR FIX: the third prompt's buttons are g_promptButtons[7] (0x3EBCD0, the game also reads [2] 0x3EBCA8 and [0] 0x3EBC98), not [4])
Real extent 0x932B0-0x93845 (the start list's false start at 0x93500 lies inside it). The
accept action of the browse list: switch on the selected entry's value (17-entry jump table at
0x93848; 6 and 16 share an arm) that starts the matching buddy/lobby request and opens its
prompt. Structure, callee order, constants and case order follow the game; differs (311 diff
lines): the game keeps this in EDI with a frame of 8 (ours EBX, 0x10), and the callee stand-ins
harness/frontend/online/C_vt_003ABF94.p520.cpp are not yet shaped like the originals (the
CBuddyList IsJoinable/GetPresence stand-ins get this on the stack / EDX instead of ECX, SetPrompt's
prompt arrives in EAX instead of ESI), which shifts every case. Tried: one pass of stand-in
tuning (shift-count `this`, prompt used after two calls); not yet tried: gotos vs per-case tails.

`if (g_promptButtons[7].first <= 9)`
esc389: the game reads 0x3EBCD0 = [7] (prompt 7)

## 0x000938C0 COnlineScreen3ABF94::PollPageInput

FUNCTION: 0x000938c0 ?PollPageInput@COnlineScreen3ABF94@@
The three Play tails (CE080/CE140/CE200 arms) merge at the first copy: one if / else if chain with no
`return` in the arms (esc108 rule; esc109, was 59 with returns + goto).
The page list's navigation of the 0xF40 widget by the pads and the menu buttons; back closes the
busy dialog.

## 0x00095190 LobbyGameInfoCb

FUNCTION: 0x00095190 ?LobbyGameInfoCb@@YA_N_NPBDHHH0IPAVCOnlineScreen3ABF94@@@Z (MATCH m13s, 39 -> 0: `if (!ok) {..} if (ok) {..}` instead of a goto to the prompt, plus `goto session`; each alone 39 / 237. History, i1o 117 -> 39: one whole FeSetPrompt call per region text, the start sound's first arm returns itself, the timer read into a local before the stores; left: the 0xB27 load stands at the function's end in the game, ours after the userId block, and EAX/ECX/EDX one step off from the first bank load; block at the end / inline test / early exits: 39 to 399; esc421 202 -> 117: the region test is ONE shared block reached from both alt arms (`if (alt) { if (pal) goto regionOk; } else if (!pal) goto regionOk;` then CCC90 + `text = alt ? B28 : B27`): the game re-tests alt (bl) after CCC90, so alt is not constant in that block, and alt is computed into EBX at entry again; tried `alt ? !pal : pal` (172, sete), `(alt && !pal) || (!alt && pal)` and goto-into-else-if (225), the block written per arm with an inline text helper (229: alt folds per arm), FeSetPrompt called in the region block (165); left: the game's region block also carries the prompt tail's first loads (strings, button id, two zero registers) and jumps into the shared tail after them (cross-jump), the B27 load at the function end; earlier: the game has no frame (no push ebp/and esp, flags/ok read straight from [esp+N], bl=flags bit 4, edi holds the prompt text into one shared SetPromptTexts tail); ours becomes an `and esp,-8` provider (ebp frame, push ecx) because the shared ONL_ALIGNED_CALLEE stand-ins (CCC90, CDDD0, EnterBrowse) make >= 4 W callees, so everything shifts; tried: ternary/nested-if/goto-to-shared-prompt shapes; hk2_04: alt as bool/unsigned char/int (int 223 worse, bool 202), alt declared inside the userId arm, text=0 init, int 0 stores for the bool fields: all 202; suspect: the game keeps flags (alt) in EBX from entry and uses immediate zeros, ours CSEs a zero into EBX and sinks alt into the userId arm; best score 202)
The lobby's answer for a game lookup: shows an error prompt, or stores the host and session ids in
the screen and moves it to its next state.

`if (ok) {`
not an `else`: the second test puts the error prompt in front (m13s)

## 0x00095510 COnlineScreen3ABF94::Func_95510

FUNCTION: 0x00095510 ?Func_95510@COnlineScreen3ABF94@@QAEX_N@Z (MATCH i8o, 262 -> 0, with one behaviour fix (the down arrow's y): the list set-up in the form of the solved Activate 0x90FC0 (row layer, no pitch / zero locals, SetImageHere by reference), the first arrow colour assigned after `y`; harness: Func_E3140 writes XMM0-3 only, a second SetupBar site. History: w56a 396 -> 329: the row sprite stores through `CFeSpriteDef **rowSprites = &w->Raw<..>(0x14)` + `rowSprites[i]` (the game's `[esi*4 + 0x550BD0]` indexed store; `Raw<>(0x14 + i*4)` strength-reduces to `add edi,4`: 362 -> 329; the loop still hoists layer+1 into EDI where the game recomputes it from its spilled layer [esp+0x18]), the up arrow's y in a `float y` computed before the colour test, as CB3ScrollVSelectComponent::Setup 0xE2D80 (the game: cvtsi2ss..subss before `jne`); left: the game keeps each arrow colour in a stack CVec4 ([esp+0x30], movaps in both arms) where ours holds it in XMM4 (the same open issue as Setup 0xE2D80 / Activate 0x90FC0: the game holds ~8 XMM values there), which also puts the CVec2 temps in fresh slots (frame +0xC: the game shares them with the dead byte locals); the row loop is `[esi*4 + 0x550BD0]` indexed in the game, ours strength-reduces to `add edi,4` (rowSprites[i] as in ABFAC is untried here); tried w56a: size/pivot declared before the colour block (370), `pitch` loaded before the width stores (389); earlier: the roster-entry half (calls, branch layout, AddEntry call/expand split) agrees with the game; left: byte-local frame offsets (-0xC), the final m_numEntries increment through a register, and the inlined list-widget Setup block (hoisted constant loads and store order of the widget fields, SetImage expanded with folded size*pivot through CVec2 stack temps); tried: inline AddEntry (fixed the repeated mov eax,edi), invited/blocked order, StoreEntryHere + shared increment, GetBuddyState real-body stand-in)
Rebuilds the roster list for the buddy named m_name: which actions apply to it (invite, block,
join, ...) become entries, then the list widget (g_widgetMgr+0xC8C) is set up over them.

## 0x00095EE0 COnlineScreen3ABF94::PollDialog14

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

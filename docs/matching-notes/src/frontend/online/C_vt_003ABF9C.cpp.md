# Matching notes: src/frontend/online/C_vt_003ABF9C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000B1A70 COnlineScreen3ABF9C::Func_B1A70

esc44 wrapper (esc72): Func_B1EA0 realigns its frame (CVec4 colour stores); a direct call from it into
FormatRankField -> FormatTime -> FormatArgs -> WStrFormat takes EBX (WStrFormat's arg4) away in the whole program.

## 0x000B1EA0 Func_B1EA0

FUNCTION: 0x000b1ea0 ?Func_B1EA0@@YG_NPAVCOnlineScreen3ABF9C@@H@Z (m48x 14 -> MATCH, plain C++, 11 builds: the grid indexed [row][col] with the
column variable, whose value each arm knows; with constant columns or row pointers the rows' addresses are stepped in another order.)
The row counter starts at 2 and `first` steps in the loop header (esc385). The list position is stored in both cases (k2o).
Fills the visible leaderboard rows (at most five) from rank entry `first`: per row the cell colours,
the five cell texts, the draw callbacks and the car icon. With no entries it shows the failure
prompt and returns false; otherwise it clamps the list view and (re)opens the list widget.

`pos = view->pos - 1;`
re-read: `pos--` gives `add eax,0xffff`, the game has `dec eax` (k2o)

## 0x000B2350 COnlineScreen3ABF9C::ShowResultPrompt

`#define g_fe_3EB098 g_settingsCaptionIds[1]`
0x003EB098 (b6x: an entry of the caption table): the help text id of the open settings page

## 0x000B08A0 COnlineScreen3ABF9C::Func_B08A0

FUNCTION: 0x000b08a0 ?Func_B08A0@COnlineScreen3ABF9C@@
Phase 0 -> 1: closes whatever widgets are open, lays out the text box and the scroll list, and
shows the first prompt (this=EAX).
(The volatile read of +0xF00 reproduces the original's full dword load narrowed only at the store.)

## 0x000B0AC0 COnlineScreen3ABF9C::Func_B0AC0

FUNCTION: 0x000b0ac0 ?Func_B0AC0@COnlineScreen3ABF9C@@QAEXXZ
Phase 2 (waiting for the lobby): when the request has finished, asks for the leaderboard rows
of the current board (phases 5/6 key it by track, 7/8 by vehicle): the top, a range, or (page 2
with a buddy list) the buddies with a pending invite; moves on to phase 3, or shows the result
prompt when the request fails (or on a page above 2). this is on the stack.
n15x: each arm tests its own request (as in 0xB0D20) and `i` stands in front of `count`: that gives `this` the uses it
needs to be placed first, and with it the registers of count and of the names.

## 0x000B0E50 COnlineScreen3ABF9C::Func_B0E50

FUNCTION: 0x000b0e50 ?Func_B0E50@COnlineScreen3ABF9C@@
(esc317: matched once the F00 store and the EF8/EF0 reads all go through the one `list` pointer; through
raw `this` casts the add operands came out EF0 first, through mixed bases the reads moved after the store.)
Phase 3 (waiting for the rank list): a failed request shows the result prompt; a finished one
centres the view on the player's own rank (when on the first page), loads the rows and opens the
list.

Store and reads go through `list` (+0x20 = 0xF00, +0x18 = 0xEF8, +0x10 = 0xEF0): one base
pointer lets the reads be scheduled before the store (esc317).

`g_netSession.m_lobby.m_busy = g_netSession.m_lobby.m_failed = false;`
b3x: 0xB1002 stores m_failed first

Prompt 2's buttons (0x3EBCA8/0x3EBCAC; esc317 fixed [0], which read the wrong prompt).

## 0x000B1190 COnlineScreen3ABF9C::Func_B1190

FUNCTION: 0x000b1190 ?Func_B1190@COnlineScreen3ABF9C@@
i1o 128 -> MATCH: real members, both list positions set through one inline SetListPos (it makes the count an int
read), the reload + list + sound tail written whole in every arm (no goto), the row counts of the last key in
locals. (History: w34b: the game's reload tail is a duplicated call sequence merged by cross-jumping (each branch `push eax` = the new first, then jmp to the shared `push edi; call B1EA0`); a forceinline ReloadRankRows(this) at the four goto sites does not cross-jump (insns 262, 187); FeListPrev with a `moved` flag: no change; 128 at HEAD. Older: structure/branches/callee conventions match; the list-row store tails differ: the game re-reads view->pos from memory after the inlined Prev decrement (add dx,[edc]) and loads w[f00] as a dword between the adds, ours forwards the stored pos and loads a word; the Down branch keeps &view in EBX not ESI; esc398 tried: the real out-of-line Prev 0xCBDA0 (ONL_LIST_PREV in the driver + view->Prev(): the harness calls it instead of inlining, 171), `int count = total;` before the Up store (re-reads view->pos as the game but adds pos first and stores count first, 129; the sum as `(start + first) + pos`, a short/ushort partial-sum local and `pos + (start + first)` all 129); tried: view pointer local vs macro, FeListPrev forceinline, total int/short, rows local before pos)
Phase 4 (browsing the rank list): accept stores the highlighted entry and leaves, back returns
to the start phase, the 0x10 button leaves with a sound, up/down/page keys move the view and
refill the rows (Func_B1EA0) when it scrolls past the first or last row.

`char                   m_38[8];`
i4o: was missing, so the four members below sat 8 bytes too low

## 0x000B1660 COnlineScreen3ABF9C::Func_B1660

FUNCTION: 0x000b1660 ?Func_B1660@COnlineScreen3ABF9C@@ (k2o 7 -> MATCH: the head's stores in plain order, sizes and pointers first, then x, y, flag column by column. History: i4o 224 -> 7,instruction count equal: SSettingsCell lacked 8 bytes (behaviour bug: text size, font and text were stored 8 bytes too low), the row vectors are CVec2 temporaries in the loop, the second nest names `first = i * 5` after j, the head's store order from an order search. Left: three head stores (+0xC90, +0xC98, colsB[4].flag) in rotated places. Older: w55c 408 -> 224: the first nest writes `cells[i * 5 + j].f` directly (the game keeps no `cell` pointer / `idx` local there: every store recomputes `lea edx,[esi+ecx]; lea edx,[edx+edx*4]; shl edx,4`; a named `cell`/`idx` made VC keep a pointer register and fold differently) and tests j == 1 before j == 4 (game order); the SECOND nest stays on a named `idx` (direct expressions there: 238, hoisted-store order draw,drawText,data / j == 4 first: 226-229). Left (224): the head stores of the column tables are a permutation (game groups colsB/colsA by hoisted XMM0-4 and keeps i spilled at [esp+0x10] from the zero register EDI), the second nest hoists `draw = 0` above the j == 4 test and folds idx once (game: per-arm, j=4 folded: `lea edx,[ecx+ecx*2+0x35a]`); older: frame, loop structure (rolled) and cell/draw record stores match in shape; the head differs: the game keeps zero in EDX/EDI (byte flag stores `mov [..],dl`, `mov [esp+0x10],edi`) and hoists -1/140/64/0/26 into XMM0-4 once, ours reloads constants per store and uses immediates; the store order of the column tables is a permutation; tried: int/char loop counters (int unrolls fully), do-while loops, pointer locals vs macros (locals spill this out of EAX), explicit flag stores)
Builds the settings table: column widths and offsets, the colour / text / font of every cell (row 1
holds the captions) and the draw callbacks of every cell record.

## 0x000B15A0 COnlineScreen3ABF9C::PollBack

FUNCTION: 0x000b15a0 ?PollBack@COnlineScreen3ABF9C@@ (MATCH i9o in a fresh harness build and in the link, source unchanged. Older, at 19: the game keeps `pop edi` at every exit (no shrink-wrap hoist above the first jne); we hoist it after the Poll test; tried: early return, nested if, if/else order, local result, phase-first, ternary channel, sv58: switch on the result, widget pointer local, g_sfx pointer local, phase copy, back flag, goto exit, do-while 0, r kept to the Play arg; suspect: esc23 lazy-save placement, possibly the Poll stand-in shape or the direct driver call instead of via Slot0 (esc159: dropping the driver's direct call, leaving Slot0 as the only site as in the game (0xB0A92), changes nothing); best score 19)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

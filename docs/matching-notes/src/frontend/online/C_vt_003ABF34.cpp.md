# Matching notes: src/frontend/online/C_vt_003ABF34.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

`const CVec2 kScrollBarPivot(0.5f, 0.0f);`
0x00405490 (q38x: in the order of the addresses)

The three row colours (dp1: here, between the hint's and the popup's place, by their address).

## 0x0009EE60 CB3OnlineLobbyPage::Slot0

FUNCTION: 0x0009ee60 ?Slot0@CB3OnlineLobbyPage@@UAEXXZ (k3o MATCH 6 -> 0: the first two reads are volatile)
Older notes: (2 moved: cmp of m_state scheduled before the dt load; tried: see below, sv45_03 no new attempts; suspect: scheduler tie, maybe volatile-read `x = g + x` form or a switch on m_state; esc213: `timer = g + timer` once before the test (6), a `float *timer` local (90), an int state local (6); best score 6)
w54a: `At<float>(0xC) = g_timeStep + At<float>(0xC);` once before the test (6, same two rows) and a
`switch (m_state) { case 0x10: .. }` for the test (500: the layout changes) tried; still 6.
2 lines of 644 differ: the game loads g_timeStep, then `cmp byte [this+0x13ac],0x10`, then the timer
addss/store; ours has the cmp first. The timer update is written in both arms (state 0x10 and the rest,
the compiler hoists the shared add/store before the branch), which got 3 lines down to 2.
Tried: += g directly, dt local first, state in a bool / byte local (worse), update once before the test.
k2o (6, unchanged): the timer update through four inline helpers, the state test in five forms (19 builds).
f38t (6, unchanged): `float timer = g_timeStep + At<float>(0xC)` before the test with `At<float>(0xC) = timer` in
both arms: the same two rows (the cmp is still emitted before the load).
Per-frame update of the lobby screen (CB3OnlineLobbyPage): follows the lobby request status
(join / create / error prompts), refreshes the rows, hints and NAT data, then runs the page
handler for the current state (+0x13AC).

k3o: MATCH_VOLATILE on both reads: the game loads the step before it compares the state; every plain form
(about 50, see above) and either one alone compares first (6).

## 0x0009F7D0 CB3OnlineLobbyPage::Func_9F7D0

FUNCTION: 0x0009f7d0
Lobby menu buttons: back, the widget's own navigation and select, then any pad's page-4 button.
One if/else-if chain with no returns (esc108): the m_10 and m_1C arms' identical Play tails then
merge at the m_10 copy, as in the game (early returns and a goto put it after the m_1C arm).

## 0x0009FA60 CB3OnlineLobbyPage::Func_9FA60

FUNCTION: 0x0009fa60 ?Func_9FA60@CB3OnlineLobbyPage@@ (k3o MATCH 3 -> 0: only the store to `posted` is volatile)
Older notes: (the loop guard's jle goes straight to the pops in the game, ours repeats `test ebx,ebx; jle` after the loop before testing posted; tried: `count > 0 &&` on the posted test (25->10), plain bool (60), early return on count<=0 (20), block/float temporary, count local forms, struct/array instead of volatile; suspect: the loop + posted test sit inside one `if (count > 0)` block, or a different loop form; esc213: do-while inside `if (count > 0)` with the posted test inside (62) or after (62), for inside `if (count > 0)` (78, posted goes to BL), `i > 0 &&` (63), `posted && count > 0` (65), `count >= 1 &&` (39); esc280: the loop + posted test in a forceinline local helper with count and posted as its locals threads the guard's jle to the end like the game (38: posted then lives in DL, not the game's stack byte, which the game zeroes at entry), posted by reference/pointer into that helper (60, = plain `if (posted)`), char flag (10), while loop (26); esc576: plain `if (posted)` re-tried (60), `posted == true` (64), `posted & (count > 0)` (86), `count <= 0 || !posted` early return (10), nested `if (count > 0) if (posted)` (10); best score 10)
k1o 10 -> 3: `posted |= true` with a plain `if (posted)`: the read-modify-write keeps posted in memory and count in
EBX, and the guard's jle goes to the pops as in the game. Left: `or byte [esp+0x12],1`, game `mov byte [esp+0x12],1`.
60 more forms (each switch arm setting posted, post / posted combined, nested loops, guards on i or count): none 0.
w54a (cause of the 10): with `posted` declared after `count` and a plain `if (posted)` the structure is
the game's exactly (one guard, its jle straight to the pops, no second test; 38) and only `posted` differs:
ours holds it in DL (dead across every call, so VC enregisters it), the game keeps a stack byte [esp+0x12].
A MATCH_VOLATILE posted at the top + plain test: the guard's jle goes to the posted test (25: volatile
stops VC knowing posted == 0 on the no-loop path; so the game's byte is not volatile); volatile + the
`count > 0 &&` test is the old 10. A forceinline helper with `if (count <= 0) return false;` (44), `char`
posted (38), nested `if (count > 0) { for..; if (posted) .. }` (20/25). What makes VC keep a bool in memory
(as the dead HasHeadset result byte [esp+0x13] is) is still unknown.
f38t (10, unchanged; corrects w54a): `posted` is NOT volatile in the current source; it is a plain bool that VC
spills to [esp+0x12] by itself, because the `count > 0 &&` test gives count one more use and with it EBX. With a
plain `if (posted)` (60) posted takes BL for the whole function and count is the one spilled ([esp+0x14], frame
8): the remaining difference is a spill-priority choice between count and posted, not a memory-homed bool.
Tried at 60: `int count;` declared before posted, the whole body as a forceinline helper returning posted with
the timer store in the caller; `if (count <= 0) return;` before the loop 78 (posted still BL: not a plain
reference count, the late `count > 0` use after the loop is what flips it). `i < g_netSession.m_numPlayers` with no local 41 (re-read after the calls, the
harness callees are opaque; the game's single load into EBX could be an LTCG-hoisted global read).
Per-frame voice chat upkeep: routes the voice to the TV speakers while no headset is plugged
in (and back when one is), reports the talkers, cycles the voice mode on request and posts every
player's voice state about once a second.

k3o: MATCH_VOLATILE: a plain `= true` puts posted in BL and count on the stack (60), `|= true` keeps
it in memory but stores with `or` (3); about 150 plain forms tried, none 0.

## 0x0009FC20 CB3OnlineLobbyPage::ShowRows

FUNCTION: 0x0009fc20 ?ShowRows@CB3OnlineLobbyPage@@QAEXXZ
l2s 13 -> 0: text[] at function scope, every other local in one block, and the width summed inside that block. Without
the volatile read of sz.x VC sinks the sum to its use behind the block, which keeps sz / out alive there, so the
MaxF temporaries cannot take the block's slots (the game's reuse +0xC and +0x10). One vector is the origin
argument and then the size (k3o).
Back to the row list (state 1): closes the pop-up widgets and the heap block of the box widget, then
shows the page number "20" in the title text and re-lays the box and the scroll bar out around it.

`CVec2 sz(0.0f, 0.0f);`
the origin first, then the icon's size (one slot in the game, k3o)

## 0x0009FE30 CB3OnlineLobbyPage::Func_9FE30

FUNCTION: 0x0009fe30 ?Func_9FE30@CB3OnlineLobbyPage@@
(esc123: the late g_fe_56EB58 load and push came from the harness, which put the three pop-up
float globals' addresses in an escape array, so ours treated them as aliased by the list stores;
the game never takes their address.)
Builds the in-game pop-up (state 3): closes the front end's other widgets, then lists the entries
that apply to the joined game (the host-only ones first) and shows them in the pop-up menu.

## 0x000A01F0 CB3OnlineLobbyPage::Func_A01F0

FUNCTION: 0x000a01f0 ?Func_A01F0@CB3OnlineLobbyPage@@
i2o 43 -> MATCH: three entries through the inline helpers above, the count in a byte local stored after `pos`, the
panel's layer read before the test.
Builds the pop-up for the chosen player (state 3): closes the front end's other widgets, queries the
buddy roster for the player's name, lists the entries that apply (add buddy, ...) and shows them.

## 0x000A05B0 CB3OnlineLobbyPage::UpdateNATData

FUNCTION: 0x000a05b0 ?UpdateNATData@CB3OnlineLobbyPage@@
i2o 238 -> MATCH: the pair searches leave with `k = -1` and one report after both; the host test is IsSessionHost
(net/sessionhost.h: its `if (==) return true; return false;` puts the compare after the first pair loop); the search
with a second player reads +0x580/+0x5A0 of both (it read +0x500/+0x520 of `a` before: a behaviour bug).
Earlier notes (w55a 302 -> 238): the player's two 8-int tables at +0x500 and +0x520 are INLINE arrays (`PlayerAt<int[8]>(a, 0x500)[k]`, game `lea edx,[ecx+0x520]; cmp [edx-0x20], ..; cmp [edx],4`), not pointers read from those offsets (a stale `PlayerAt<int *>`: it loaded `mov ecx,[esi+0x500]` per iteration; CNetPlayer in net/netsession_min.h still has pad500[0x80], merge item: declare int m_ids500[8] / m_state520[8]); the `isHost` ternary for the owner/host guard 241 (not kept); left: the else (host id) guard's early `pop..ret` sits in the middle of the pair loops in the game, the `push 3` before the i>j choice. Earlier notes: register homes and block layout: the game keeps this in EBP and the first player count in EBX (the re-read count in EDI), compares the state with an immediate 3 (ours hoists 3 into ESI and keeps this in EBX), and shares one `push 3` before the i>j choice; structure and calls agree; tried: CONV_STACK_THIS, who-pointer vs ternary slot-2 call, per-arm Func_1BC900 calls, found-flag vs break forms; esc213: AllPeersReady pinned (__stdcall) and SendPlayerList's dummy dropped (p=EDX) in the driver: 330 -> 302; left: the second loop's `!= 3` hoisted into EDX in ours and the g_fe_5A375A/host-id block order; best score 302)
Per-frame NAT check of the lobby: sends every player the player list, notes (+0x13A4) whether
all are ready, and when this machine is the host and not everyone is, reports every pair of
players that has no confirmed link yet to the lobby.

## 0x000A07F0 CB3OnlineLobbyPage::UpdateNormalPageMode

FUNCTION: 0x000a07f0 ?UpdateNormalPageMode@CB3OnlineLobbyPage@@
(formerly NONMATCHING 49; esc213: the head's lobby info and case 5's params are locals of disjoint
blocks (they share the frame's bottom slot, the 4 spare bytes above), not one union; the kick
prompt is one inline FeSetPrompt per owner arm, tail-merged)
The pop-up list's input: up / down move the selection, accept runs the chosen entry (join, ask a
confirmation about the game's settings, cycle the voice mode, ...); also the kick prompt request.

Kick prompt: one inline FeSetPrompt per owner arm, tail-merged by c2 (esc213: 49 -> 5).

## 0x000A0BF0 CB3OnlineLobbyPage::UpdateSelectPlayerPageMode

FUNCTION: 0x000a0bf0 ?UpdateSelectPlayerPageMode@CB3OnlineLobbyPage@@ (MATCH m1p 2 -> 0: the else arm's sum behind a ternary with equal arms (rule 24 of wave i). Before: the else arm's 16-bit sum is `add ecx,edx` (sel's register) in the game, ours `add edx,ecx`; esc213: the 0x1282 count store after the if/else (hoisted back by c2) gave the game's `lea edx,[eax-1]` (7 -> 2); tried at 2: top+sel / ushort casts / sel += top / CFeListPos reference / count <= sum / ternary (12) / one local v (9-12) / m_top or At<>(4) re-read (6-14) / top declared first (4); esc576: `<` with the arms swapped (21), `sel + (unsigned short)top`, `s = sel; s += top`, count declared first, `&& this` (all 2), int sel (13), m_top direct (14), sel by reference (6), permuter 600 s mix (2); class: commutative-add destination tie; best score 2)
k2o (2, unchanged): 14 forms with the position set through an inline member or helper.
w54a: also tried `short sel` (5: movsx), still 2.
f38t (2, unchanged): `sel = sel + top; m_1280 = sel` in the else arm, an `int pos = sel + top` local for the test
with `top + sel` stored: both 2. Both arms store DX in ours (one value web for the two stores); the game's else arm
stores CX.
The player list's input: the active player's up / down move the selection (scrolling the window
at the ends), accept copies the chosen player's name and runs the pop-up; also the host's
kick prompt and the page footer.

esc213: the count store comes after the clamp (keeps count live across it: `lea edx,[eax-1]`);
c2 hoists the identical store above the branch.

m1p: the ternary decides nothing (equal arms, no memory read) and leaves no instruction; it only makes the sum
use sel's register as in the original.

## 0x000A1560 CB3OnlineLobbyPage::UpdateLaunchGame

SetRowBars(row, -1) as ClearRow, UpdateLatency and RebuildList inline it. A call-free forceinline helper,
so the CVec4 does not count as the caller's own aligned object (esc198, R11: SetRowStyle /
SetPlayerHeadsetStatus / CheckCarClassLimit keep their register params; written out they lose their MATCH).
i2o: every store computes its own address (no `bar` / `r` pointer local) and the clears come first in the
source: that puts the clears after the colour build.
i9o: the colour comes from a helper that returns it by value; with a local built in place `shl eax,4` slips
below the first three component stores (ClearRow 8 -> 0, UpdateLatency 8 -> 0, RebuildList 10 -> 2).

## 0x000A16E0 CB3OnlineLobbyPage::UpdateLatency

FUNCTION: 0x000a16e0 ?UpdateLatency@CB3OnlineLobbyPage@@ (MATCH i9o, 8 -> 0: OnlineNoBars takes black by value from
OnlineBlack(). Older: esc337 26 -> 14: the no-player tail is
SetRowBars(row, -1) through the shared OnlineNoBars helper; tried: bar offset first / `(row*5)<<4` helper (worse),
level as one expression with `sum +=` (worse); esc259 56 -> 26 with ddc's body (8 moved rows left, no register or operand diffs); earlier: depends on SetRowBars' convention (level=ESI in the game); loop/count/divide structure and the inlined SetRowBars(row,-1) tail match, but we keep `this` and the float constants in registers across the calls (the game reloads `this` from [ebp+8] and the constants each time) and the inlined tail copies the colour with four integer moves instead of movaps)
w54a: same `shl eax,4` residue as ClearRow; `int off = row * 0x50` first and a `char *r` row pointer in
OnlineClearBars changed nothing (VC re-schedules both to the same order).
Refreshes the signal bars of the player rows from each player's lag (60..500 ms mapped to 4..0)
and of the own row from their mean; without players the own row has none.

`CNetPlayer *player = g_netSession.m_players[i] ? g_netSession.m_players[i] : 0;`
i8a's form (14 -> 8)

## 0x000A1AB0 CB3OnlineLobbyPage::Slot1

The icon UV rectangle as four dword copies (a whole CFeUVRect assignment compiles to a `lea` pointer copy; w34a).
i6o: the four CVec2 references are what lets VC move the stores past the next vector (0xA1AC0 63 -> 0 against
a helper taking the two rectangles).

## 0x000A1AC0 CB3OnlineLobbyPage::Func_A1AC0

FUNCTION: 0x000a1ac0 ?Func_A1AC0@CB3OnlineLobbyPage@@ (i6o MATCH 518 -> 0: the row records as arrays of typed structs (base registers of the strength-reduced loop), the widths written cell by cell in memory order, `int` counters, the grid through its full path instead of a reference, CopyUV on component references. Older: &g_fontSmall escaped in the driver)
Lays the screen out: the list widget parameters at +0x60..+0x118, the cell sprites (text at +0x750/+0x7A0,
icons from +0x890) and the six rows' sprite records (+0x390.., +0x7E0.., +0xA10.., +0x1100.., +0xF20..),
then the 7x6 grid of column callbacks at +0x11C.
i2o (values found by i3n, read again at 0xA200E..0xA2099, one push deep before the `add esp,4` at 0xA20A7): the row
pivot +0x580 is (1, 0) and the icon sizes +0x7E8 / +0xA20 / +0xA60 / +0xAA0 are 42x21, 13x15, 10x16, 21x16.

The game calls CVec4::operator= (0x116A0) out of line for most row colours: inlined from an
inline_depth(1) caller, this wrapper keeps the operator one level down as a call (esc254 from ddc).

## 0x000A2640 CB3OnlineLobbyPage::SetRowLabel

FUNCTION: 0x000a2640 ?SetRowLabel@CB3OnlineLobbyPage@@
esc375: matches with the four out-of-line colour copies through the forceinline, inline_depth(0)
OnlineCopyColour (plain `inline` left one copy as an out-of-line OnlineCopyColour: 17) and plain `=` for
g_feRowColours[0]/[2]; RebuildList's inlined flagB=false call is written out (LobbySetRowLabelOff, plain
copies as the game expands them there), else it costs 0xA3460 68 points. Earlier notes: (convention and prologue match (this=EDI, name=EDX, flagB=BL, flagA on the stack, ret 4) and so does the first colour arm; in the other five colour copies the game inlines operator= only for g_feRowColours[0] and [2] and calls 0x116A0 for the rest, we inline all but one; tried: shared vs per-arm destination reference, named globals vs (&g_feFade.colour)[n], const rows, flagB-outer, pointer select, dummy copies)
Sets the label of the visible row `row` to `name` and its colour: the highlighted row of the
list state, else by `flagA` (marked) and `flagB` (own).

`At<CVec4>(0x390 + row * 0x50).v = g_feRowColours[2].v;`
(i7o) `.v`: `=` stays a call in the link

esc375: SetRowLabel(row, name, flagA, false) as RebuildList 0xA3460 inlines it: there the game expands every
colour copy (movaps), while SetRowLabel's own body calls operator= for four of its six (OnlineCopyColour).

esc600: IntToWStr written in an inline candidate. SetPlayerHeadsetStatus's CVec4 colour copies (by-value
operator= temporaries) make it a 16-class holder; its direct IntToWStr call took IntToWStr's dst out of EAX for
the whole program (sublink string_001 + this TU: dst on the stack; the game keeps EAX). Same rule as worldtime's
RaceMsgDigits (esc598, esc568).

## 0x000A2AE0 CB3OnlineLobbyPage::SetRowBars

SetRowStyle(row, 0) as ClearRow inlines it (SetRowStyle itself is called out of line everywhere else, i2o).

## 0x000A2C20 inline_depth

FUNCTION: 0x000a2c20 ?ClearRow@CB3OnlineLobbyPage@@ (MATCH i9o, 8 -> 0: OnlineNoBars takes black by value from OnlineBlack(). Older: esc301 24 -> 12: SetRowBars(row, -1) through the call-free OnlineClearBars helper (colour built first, `.v` copy) puts the callback clears after the colour build; written out in ClearRow's body the CVec4 is ClearRow's own aligned object and SetRowStyle 0xA28F0 / SetPlayerHeadsetStatus 0xA2760 lose their MATCH (esc198); left: `shl eax,4` of row*0x50 scheduled after the lea ecx (game right after lea eax*5) and ECX/EAX swapped in the final flag clears; tried: bar pointer first (35), flag stores swapped (19), the flags as a SetRowBlocked-style helper (12, reverted); earlier, best 24 (esc254 from ddc, was 67): SetRowLabel written out with the colour copy through the inline_depth(0) OnlineCopyColour wrapper under inline_depth(1) gives the game's one operator= call; left: SetRowBars' +0x1A0/+0x1A4 stores scheduled before the colour build (game after) and ECX/EAX swapped in the flag clears (pointer-copy form same 24))
f38w (12, unchanged): the two clears at the end are the row's draw callbacks (the pair RebuildList sets to
DrawFeIcon / FeDrawIconTextAt), typed void * now; `row * 0x48 + K` operand order 12; one 64-bit store of 0 over
both 17 (a single lea: the game's two index forms, row*9 and row*9+0x2d, mean two separate stores).
Empties the row `row`: no label, value, icon, bars or draw callbacks (the helpers above, inlined
with constant arguments), and its two flags cleared.
The game calls CVec4::operator= (0x116A0) out of line for the label colour: OnlineCopyColour (above
SetRowLabel) keeps the operator one level down as a call (esc254 from ddc).

## 0x000A30D0 CB3OnlineLobbyPage::UpdateHints

FUNCTION: 0x000a30d0 ?UpdateHints@CB3OnlineLobbyPage@@ (i5o MATCH 172 -> 0: the prompt mask is one unsigned __int64
changed in place, no halves; `(state == 0 && !enabled) || state != 0` gives the second m_state test; the status in an int
before the compare; one idx for both branches (the old draft's `goto refresh` jumped into a second, unset idx); the
active branch goes straight to the release.)
Older notes: (NONMATCHING 172; w55a 191 -> 172: the two flag words are the halves of the 64-bit prompt mask the function ends by passing (`push ebx(hi); push ecx(lo)` to Func_D4700), so they are one SHintFlags union (a, b) and the tail passes `flags.mask`; the frame becomes the game's 0x40+ layout with b in memory at +0x14. Still left: the game keeps b in EBX and a (with `mov [esp+0x10],0x104; mov edi,[esp+0x10]`, i.e. a memory-homed word) at [esp+0x10]; ours keeps a in EBX and b in memory; a plain `unsigned __int64 flags` with `flags.mask = 0` / `= 0x104` puts both halves in memory (178). Earlier notes: register homes and frame: the game keeps this in EBP, flagsB in EBX and base in EDI, flagsA at [esp+0x10] and kind in the dead `this` argument slot (frame 0x48, the 0x3C-byte lobby info above 12 spare bytes); ours puts flagsA in EBX/EBP and frames 0x3C-0x44, so the registers, the status==2 compare (game: xor edx,edx / sete dl / cmp ecx,edx; ours bool or sbb idiom) and the extra test al,al after the entry test differ; structure, calls and conventions agree; tried: separate base local, volatile flagsA/kind (slots swapped, frame 0x40), unsigned short selector, bool vs int locked, one EDC70 call per arm. esc163: ALIGN_NEED() in the Func_D4700 stand-in (callsiteaudit alignfix `callee`; its plain callers 0x70400/0x70ED0 pad for it) gives the game's entry pushes, 248 -> 218; the status==2 compare written inline twice (`enabled == (GetRequestStatus() == 2)`, then SetItemDisabled(idx, GetRequestStatus() == 2)) gives the game's sete form, 203. Left: the frame (0x48 vs 0x40: kind in the dead `this` slot, flagsA at [esp+0x10]) and the selector test (game: m_state, enabled, then m_state again, `test al,al; je` to the m_state == 1 test); best score 203; esc417: CONV_STACK_THIS dropped (this stays on the stack anyway; the dead asm pinned its slot, without it ours reuses the dead this slot for a local like the game, which puts kind there; ours puts flagsB): 191; condition forms (bool flag, triple test, nested, `en` set under if then `!en || m_state`) 191, int en 186 (not kept))
Chooses the button hints (a 64-bit button mask and a caption kind) for the lobby's state and shows them on the hint
widget at g_widgetMgr+0xD80 (rebuilt only when they changed); in a game with two or more players the host
also gets the "start" caption and the Start entry enabled or disabled by the countdown (+0xC).

## 0x000A3420 CB3OnlineLobbyPage::ScrollBack

`int total = g_fe_4A1D4C + g_netSession.m_numPlayers;`
esc62: the game loads 0x4A1D4C first

## 0x000A3460 CB3OnlineLobbyPage::RebuildList

m4p (2): clamp helper and block pointer forms, 19, 2-12.
m12l (2): 32 forms: the clamp written out, equal arms 2-16; the block pointer read before the store 11.
m10l (2): the block pointer or the cursor copied out with memcpy: 2; 6 forms.
FUNCTION: 0x000a3460 ?RebuildList@CB3OnlineLobbyPage@@ (MATCH m13l 2 -> 0: the clamped cursor kept busy up to the next load, see
`cur ? m_top : m_top`. i9o 10 -> 2: black by value (OnlineBlack). i2o 399 -> 10: SetRowStyle not `inline` (called at all four
sites, as in the game), the player loop bottom-tested with its counter in memory, the slot search / count clamp / buddy cell /
BuddyApiFind call in inline helpers (each arm then computes its own cell addresses), the found-slot arm first, the cursor sum in
one local)
Rebuilds every visible row of the lobby list from the session's players: label, value (ping),
vehicle icon, style, buddy-block icon and voice cell, then fixes the selection window and the
scroll widget.

m13l: the ternary decides nothing (equal arms) and leaves no instruction; it keeps `cur` in ECX up to here, so
the block pointer above takes EDX as in the original.

## 0x000A3D80 CB3OnlineLobbyPage::BuildGameOptionsText

FUNCTION: 0x000a3d80 ?BuildGameOptionsText@CB3OnlineLobbyPage@@ (k1o MATCH 54 -> 0. The harness GetGameInfo let `info`
escape (CONV_STACK on its pointer): that hid every other difference. Then: the vehicle's text id in one variable with the
table read once behind the if / else (VC copies the read into both arms), the first three appends through an inline
AppendText (WStrNCat directly puts `this` in ESI and caches m_trackLo in EBX), the lap condition as one test.
i5o 300 -> 66: SetText 0xCAD00's stand-in
is an 8-aligned callee (the call-by-call `add esp,4` is the alignment mode, not a source form); the record in its own block
shares its slot with the limit line's 0x40-byte { empty, text } (the 0x80 buffer is separate); each WStrNCat whole in its
arm; the limit test is signed.)
Older notes: (NONMATCHING 300; w55a: the real WStrNCat body (string_001.cpp) instead of the opaque stand-in in the harness: same 300, per-call `add esp,4` unchanged (stand-in restored); register homes now follow the game (esc50: this in EBX reloaded after WStrFormat, constant 0 in EBP from the real WStrFormat arg4=EBX plus the zero-filled space[4]; frame 0x148); left: every local sits 4 bytes higher than the game's, the game pops cdecl args after every WStrNCat (ours batches add esp,8) and hoists the common push 0x100 above the first branch; tried: lazy CgsID construction, ternary on string pointers, early vs late info reads; esc157: the game's limit block is the esc155 struct { empty[0x1E] [esp+0x18]; name [esp+0x54]; buf[0x80] } overlapping `info` (frame 0x148 = 0x140 + space), but per-arm or function-scope struct, with `info` in its own block, all score the same (306 in tryfn context) with frame 0x184: the harness WStrFormat takes dst/fmt differently here, fix that first; esc170: WStrFormat's arg4 is EBX in ours too (no R11 symptom). Ours tail-merges the two limit arms into one WStrFormat call (264 insns vs 286), the game keeps both (text in ECX vs EAX); the esc155 struct with fmt read first in both arms 314 (more merging), with the WStrFormat1 wrapper 314, WStrNCat through a forceinline wrapper (to get the game's per-call `add esp,4`) 300; best score 300)
Builds the one-line description of the joined game in the text buffer at +0x1384 (mode, track
or vehicle, laps, vehicle limit) and shows it in the info widget.

## 0x000A4220 OnlineArrowsDraw

FUNCTION: 0x000a4220 ?OnlineArrowsDraw@@YAXPBUCVec2@@0HPBUSOnlineTint@@@Z
m14s 18 -> MATCH: the slots tell the scopes. In the second centre the product temporary keeps off `at` (0x20): `at` is the first
arrow's variable, whose address has escaped by then; in the second placement 0x20 is free again: the block of `at` ends behind
the second SetImage, so spr and out belong to the function. First product: m9l's form.
i4o 266 -> 18: `at` is the centre moved in place (`at.x -= 9; at.x -= 1` / `at.x += 10`); the ic stores in the game's order.
w55a: 418 -> 308 with the placement written as DrawFeIcon (0x1C4320, MATCH) does: `out` is a copy of the sprite's
pos/size/colour, then transformed in place (`scaled = out.pos * tint->size; out.pos = scaled + tint->pos`,
`out.colour = Vec4Min(out.colour * tint->colour, one)`; the game's `movaps [0x40], xmm0` is that copy of the colour);
308 -> 287 with each SOnlineIconCtx in a block closed after SetImage, next to `CFeSprite spr` (the game's slot order is
min result 0x50, one 0x60, product 0x70, ic 0x80: with ic live to the end of the block the product temp went above it);
287 -> 266 with `CVec2 centre;` declared, then assigned `centre = *origin + *extent * 0.5f` (the game's sum temp is a
separate pair slot from centre). No change: operand order of the two products and of `scaled + tint->pos`, a named
`tinted` product, the ic stores in another order; worse: centre at function scope (353), `at` declared then assigned
(374), ic.colour stored last (275). Left (266, 290 insns vs 286): the CVec2 temporary pair slots of the centre sum
(game +0x28/+0x2c then copied to +0x20/+0x24, ours the sum in +0x20/+0x24), the order of the ic stores, delayed `add esp, 8`.
Frame (0xF4), calls and instruction mix agree. Before w55a: the game's local slots sat 0x10 higher (its SOnlineIconCtx at +0x80, `one` +0x60,
product +0x70; ours ic +0x70) and the CVec2 temporaries (centre, at) go through different scratch slots (+0x28 vs +0x20).
Tried earlier: scalar vs operator forms, CVec2/CVec4 assignment vs field/.v stores of the ctx, SFeIconRect vs CFeSprite for `out`,
product hoisted to function scope.
Draw callback (cdecl) of a row's arrow pair: two 9x11 icons (UV rectangles 2 and 3 of the icon sheet) just
left and right of the cell centre, each laid out by SetImage and passed through the cell's placement
(position, scale and a colour multiplied in, clamped to 1) to the sprite's draw callback.

## 0x000A48D0 CB3OnlineLobbyPage::FindEntry

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec2 g_fe_4A2FD0(0.0f, 0.0f);`
0x004A2FD0 (q33x: zeros through the constructor: a block of their own in .bss)

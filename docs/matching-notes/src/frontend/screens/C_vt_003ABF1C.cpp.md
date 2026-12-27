# Matching notes: src/frontend/screens/C_vt_003ABF1C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CIdList::GetRegion as Start expands it. The name buffer must hold CgsIDToString's 13 bytes (12 characters + NUL):
the game's is 16 (frame 0x18; `lea edi,[esp+0x1c]` at 0x8CAA1 after 3 pushes and the 8-byte id argument is
frame+8, so the buffer is frame+8..+0x18). It was 8 here, an overrun the PC port's /GS check caught when the
Single Event set-up screen opened (2026-11-24).
f43b: 13 bytes, not 16: with char[16] (or [20]) the frame is 0x20 here, the counter and the region one slot
up and 4 dead bytes on each side; char[8] / [12] / [13] give the game's 0x18, and 13 still holds every byte
CgsIDToString writes. Not a general rule: 0x78DD0 and 0xED280 keep their bigger frames with char[13].

## 0x0008C920 C_vt_003ABF1C::Start

FUNCTION: 0x0008c920 ?Start@C_vt_003ABF1C@@ (MATCH m2c 68 -> 0: l1s's two volatile reads and the four screen stores volatile, all six needed; plain C++ with the same values. Before: 68; l1s: two volatile reads in the third loop, `i < count` in the for
head and `ids[i]`, give all of (1) (68 -> 6), not kept without a match; then only `mov edi,0x2cb` is left, six rows early
(SetCurrentScreen(this) at the top: 8, one row; ~30 forms of the head stores). i3s 77 -> 68: mode 2 calls an equal twin of ShowMenuTwo. Third loop: 380 climbed forms (loop kinds, scopes, find / region locals, text store) none below 68. h6d 85 -> 77, a climb over 700 forms: the screen pointer stored after flag, timer and phase, the first
count stored through the member and `countA` bound after it. Left: the third loop (1) and the unmerged arm (3) below. f43b 101 -> 85: TrackIdRegion8's name buffer is char[13] (frame 0x18 as the game; [16] / [20] give 0x20 with the counter and region one slot up). Left, three things: (1) the game's third loop re-reads g_game.trackList.count at the loop top (`mov ecx,[0x4D3004]` at 0x8CBE2) where ours carries it in ECX from the guard and the bottom test (for / while / do-while / nested ifs / a list pointer / function-scope counters: same code or worse); (2) `mov edi,0x2cb` and the first id's low store one row early (the +0x518 store or countA moved: 85-132); (3) the game calls 0x8D490 from two unmerged arms (case 1 and case 2: a linker-folded twin of ShowMenuTwo, f42l's rejected duplicate-function form). Before: port fix 2026-11-24: 89 -> 101 with TrackIdRegion8's name buffer at 16 bytes (8 overran it by 5 bytes: CgsIDToString writes 13); was w28c 571 -> 93 (298 insns = the game's): the IsLocked loop as a do/while (the `for` form is unrolled by 2 by VC 7.1: 571 -> 251), `cursor >= count` clamps, the region text as a 4-arm switch on r, case 1 and case 2 as separate arms (dec-chain, not a ladder), screen stored first, `i >= 0 ? i + 0x5AD : 0x47B`, an 8-byte name buffer in the TU-local TrackIdRegion8 (frame 0x18 as the game); left: the game stores the screen pointer after xorps and `mov edi,0x2cb` later (ours hoists it), the 0 store to 55927D uses EBX there, two name-buffer slots in ours vs one at esp+0x1c, Start returns bool in the game (`mov al,1`; screenmgr.h declares void: merge item), the second ShowMenuTwo arm is the game's fall-in; was esc567 579 -> 571: the driver no longer escapes &g_feFade.m_phase (tools/escprune.py);MVP draft from the Ghidra pseudo-C and the disassembly (mvploop10); esc165: the game expands CIdList::Find, FindTrackIndex and CIdList::GetRegion here (Func_8D020 calls them), so the track loops use the assets/trackregion.h twins: 778 -> 613, best score 613; esc423: the switch reads the stored m_20, not the mode param (the game reloads [esi+0x20] at 0x8CD27): mode now arrives in EAX as in the game (conv SAME), 585 -> 579; a plain driver call site did not move mode (body cause, not R7d); left:the IsLocked loop is unrolled in ours)
Opens the event set-up screen (this=ESI, mode=EAX; returns true in AL in the game): three pick lists, each
with a random entry (text 0x2CB) first: the cars/unlockables (+0x1E8 ids, +0x518 texts, +0x6B0 count,
+0x6BC cursor), the regions that have an open track (+0xCC values, +0xDC texts 0x2CC..0x2CE, +0xEC count,
+0x6B4 cursor) and the open tracks of the chosen region (+0xF0 ids, +0x190 texts, +0x1E0 count, +0x6B8
cursor); then the menu for the mode (two or three rows), the title (text 0x181) and the help bar.

matching (m2c): SetCurrentScreen's four stores, volatile so that they stay together and in order in front of the
constant 0x2CB (8 with plain stores; no three of them are enough)

matching (l1s / m2c): the count and the spilled index are both read again at the loop head (68 with plain reads)

## 0x0008CDB0 C_vt_003ABF1C::Slot0

FUNCTION: 0x0008cdb0
The `and esp,-8; push ecx` frame: a deleted CVec2 (CONV_ALIGN_OBJ) in a virtual (never aligned entry) that calls
aligned-mode callees (esc34); the `sub eax,0; dec eax` dispatch is a switch.
Per-frame update: while the screen is in phase 5, runs the step for its sub-state.

esc683: the move cue through an inline candidate, like this file's Play calls (sfxplayer.h's SfxPlayInline):
Func_8CDF0 runs under Slot0's realigned frame, and its direct sound calls took FindSound 0x1C9E50's id out
of EBX for the whole program (hubscan depth 2; stubbing named Slot0 and this function). esc568's rule, one
level below the holder: wrapping Slot0's own calls loses its provider frame (esc577).

## 0x0008D630 PickRandomUnlocked

---- screens_031.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x0008d630
Callers 0x6B4E6, 0x6D7E4, 0x7464E, 0x78E48, 0x8C984, 0x99904, 0x9AA5B, 0x9BBC7.
The loops are do-while: VC 7.1 unrolls the equivalent for loops x5.

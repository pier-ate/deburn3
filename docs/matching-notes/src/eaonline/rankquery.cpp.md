# Matching notes: src/eaonline/rankquery.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

LobbyApiCloseList 0x2163B0 / LobbyApiCancel 0x217010 come from eaonline/lobbyapi.h (ea10e)

## 0x00219EB0 RankQueryNotify

FUNCTION: 0x00219EB0 _RankQueryNotify (ea17e: the event block scoped to the if, its two zero words in one chained store; callback of a slot's lobby list request, lies in the protohttp split range)

## 0x00219F10 RankQueryListDone

FUNCTION: 0x00219F10 _RankQueryListDone (k1s 48 -> MATCH: one body per code. Earlier notes: only the status switch layout: the game compares all four 4ccs (time, iper, strt, ulst) in a tree, with the -7 default as its own block after the -8 arm, ours merges ulst/default into the -7 block (6 missing, rest are jump offsets); tried: merged / separate default, default with goto notify, case 0 inside the switch; ea21e: every arm `goto notify`, the -7 after the switch instead of a default, the switch in a `static __inline` returning the status (51), the default through `((RankQueryT *)pUser)`, permuter 300 s: all 48 (ours also sends iper / ulst to the CHAN < 0 block: a late pass merges equal `store -7; jmp notify` blocks reached from one compare, the game's doesn't); suspect: switch source form; best score 48; the callback of RankQueryRequest's 'span' request: reads the reply record into the slot (CHAN = slot + 6, SEQN, RANGE, DESC, CC, FC, COLn..) and notifies)

## 0x0021A280 RankHashStr

the same hash expanded inline (RankQuerySet; ea14e: a static called at one site and expanded at another is a
plain static plus a `static __inline` copy)

## 0x0021A3C0 RankQueryMatch

FUNCTION: 0x0021A3C0 _RankQueryMatch (k1s 20 -> MATCH: a while loop with `apNames[i++]` (no iResult variable needed).
Earlier notes: pure EBX/EBP swap: the game keeps pSlot in EBP and apNames in EBX; tried: || chain, nested ifs, separate ifs (the layout now agrees), permuter 4 min stuck at 17; suspect: declaration order of locals; ea23e: the hash loop in a static __inline helper (with and without a
uHash local), a pSlot local copy: 20, `if (..) iResult = 1` 54; best score 20; does the slot already hold this
request?)

## 0x0021A460 RankQuerySet

FUNCTION: 0x0021A460 _RankQuerySet (ea23e: 53 -> MATCH; the per-name hash is RankHashStrInline, not the loop written
out: the helper's own hash variable lets pSlot keep EDI and the sum sit in EDX)
store a request in the slot

## 0x0021A500 RankQueryCreate

FUNCTION: 0x0021A500 _RankQueryCreate (ea23e: 44 -> MATCH; the slot array in a local pSlots, stored to
pQuery->pSlots, cleared and indexed `pSlots[i].f` through it: the game's EBX base)

## 0x0021A6E0 RankQueryStatus

FUNCTION: 0x0021A6E0 _RankQueryStatus (ea23e: 12 -> MATCH; the 'list' query without flag 2 returns -6, not 0: a
behaviour bug the "block layout" note hid)

## 0x0021ACA0 RankQueryGetField

FUNCTION: 0x0021ACA0 _RankQueryGetField (k1s 99 -> MATCH, behaviour bug: the second parameter is the field and the
third the row; ours read row = field = the third (the `[esp+0xc]` after `push esi` is parameter 2, not a reload of
parameter 3). Earlier notes, wrong: ours keeps iField in EDI across the LobbyListGet call, the game reloads it from [esp+0xc] each time and returns 0 inline for a null entry; tried: if chain (162), switch (99); ea23e: default-first switch in either case order (the game's body order is
default, -1, -2, -3), the switch in a static __inline helper (225), the list read in a helper: 99; best score 99)
one field of the selected entry into pOut (-3 name, -2 rank, -1 score, else a list item); pOut, or 0

## 0x0021AD80 RankQueryFunc_21AD80

FUNCTION: 0x0021AD80 _RankQueryFunc_21AD80 (ea23e: 15 -> MATCH with the switch written default first, then the
cases in reverse; the selector switch's shape decided where the earlier -6 block went)

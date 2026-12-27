# Matching notes: src/eaonline/buddyapi.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

the buddy client's functions are declared in include/eaonline/buddyclient.h (ea17e). BuddyApi's callbacks keep
their BuddyApi argument types and are cast to the client's callback types where they are registered.

ea11e: the module's inline roster tests. The SDK expands them inside its own functions (0x211C80, 0x211CD0,
0x212320, 0x212450); the exported getters (0x211340, 0x211360, 0x211390, 0x211C80) are separate copies. The friend
test keeps the exported getter's null check: an inlined two-return function leaves its result in a stack home,
the game's dead `mov [esp+N], reg` store (ltcg-matching.md "ea11e").

## 0x00210DE0 BuddyApiEventCode

FUNCTION: 0x00210DE0 _BuddyApiEventCode (ea21e: the last return in an `else` gives the game's layout, 'brdc' jumping back to the first `mov eax,7; ret`; 15 -> MATCH, found by the permuter)

## 0x00210F00 BuddyApiAddEntry

---- ea11e: the rest of the module ----

## 0x00211020 BuddyApiMakeEntry

FUNCTION: 0x00211020 _BuddyApiMakeEntry (ea11e: 67 -> MATCH with the entry cleared by memset; field by field +8 and
+0xA are two half-word stores. p1x: the NONMATCHING note was stale)
the roster entry that wraps pRec, made at the first call; 0 without a record

## 0x00211090 BuddyApiApply

FUNCTION: 0x00211090 _BuddyApiApply
ea24e: the error arm (`pApi->iLastResult = iResult; return 0;`) is the else of `if (iResult == 0)`, so it is laid out
after the MakeEntry tail and shares the `return 0` epilogue with the pRec != 0 exit (45 -> MATCH).
sends the changed record tNew to the client (tOld = the roster's copy before the change) and returns its entry

## 0x00211150 BuddyRosterOldestMsg

FUNCTION: 0x00211150 _BuddyRosterOldestMsg (ea21e: 53 -> 26 with the list read into a local for LobbyListGet, then MATCH with the `uBest < max ? uBest : *pTime` ternary order; ea11e had tried both orders without the local)
index of the entry's oldest queued message (bReadOnly: only read ones), its time in *pTime; -1 if none

## 0x002114B0 BuddyRosterFreeMsg

FUNCTION: 0x002114B0 _BuddyRosterFreeMsg (ea17e: the list in a local, as the inlined BuddyEntryDropMsg has it)

## 0x00211500 BuddyRosterSetMark

FUNCTION: 0x00211500 _BuddyRosterSetMark (ea21e: 16 -> MATCH with the message list read into a local for the LobbyListGet call, the ea17e BuddyRosterFreeMsg lever; found by the permuter's introduce_temp; ea11e wrote the removal as the inline BuddyEntryDropMsg)

## 0x002116E0 BuddyApiPresence

FUNCTION: 0x002116E0 _BuddyApiPresence
ea24e: the "re-read" stack slots were three different parameters: arg3 is the presence (the game callers pass
m_presence there), arg5 the SendIdle delay; ea17e's two separate `return -4` ifs kept.

## 0x002117A0 BuddyRosterClearFlags

FUNCTION: 0x002117A0 _BuddyRosterClearFlags
ea24e: returns the masked flags (the game's callers 0x9565E, 0xBB496, 0x1BE5A5 read EAX; the SDK header names it
BuddyRosterGetFlags): the live return value keeps the `and eax,K` ahead of the test. pEntry->pRec at both uses gives
the memory `and` (a pRec local made VC reuse the loaded flags).
the state of the game invite with this buddy (BUDDY_GAME_*); one that timed out is reported once, then forgotten

## 0x00212450 BuddyApiDropOldest

FUNCTION: 0x00212450 _BuddyApiDropOldest (k1s 58 -> MATCH: iResult = 0 before the free, -1 in an else arm, one
return; the initialisers in the order message / time / best; the list pointer a local in BuddyEntryFreeMsg.
Earlier notes: ea24e, was 116: block layout now the game's: one
`if (roster && count > 0)` block with the early exit (`return iResult`, -1) after it, `int iIndex = 0;` + `for (;`
(the count tested once), `if (pBest != 0) { return free; } return -1;` (the -1 block after the tail), and
BuddyEntryFreeMsg __forceinline (a plain __inline stays out of line here: 101 insns); left: register homes: the game
keeps the -1 in ESI (pushed at entry, returned by the early exit; ours: EBP, ESI pushed lazily) and the 0 result in
EBX across the free calls (`xor ebx,ebx`; ours `xor eax,eax` at the end); tried: a chained -1 init (59), an
`int iResult = 0` result in the inline (58), separate early returns (166), iResult = 0 + one return (single register)
; ea11e: the inline (230), declaration order (211); best score 58)
frees the oldest queued message over the roster (bTempOnly: only of users that are no friends; bReadOnly: only read
ones); 0, or -1 if there is none

## 0x002125F0 BuddyApiRequestEx

FUNCTION: 0x002125F0 _BuddyApiRequestEx (k1s 46 -> MATCH: the first test is the inline BuddyApiOnline, with an
if / else inside it (the same if / else under the test written out scores 169). j1s 130 -> 46: the old mark in an
unsigned int, usMark updated with `|=`)
sets the flag iFlags of buddy pName: puts the name on that list, or only into the roster (BUDDY_TEMP; iMarks = its
mark bits, and without a connection the name also waits for one)

## 0x002127F0 BuddyApiRosterEventCb

FUNCTION: 0x002127F0 _BuddyApiRosterEventCb
the client's roster event handler. 'pget' (a presence changed) goes to pPgetCb. 'ginv' (a game invite changed, iWhat
= BUDDY_GAME_*): once it is accepted the other user has 600 s to come; ready, over and rejected end that wait,
rejected also takes the invite back; then pRosterCb and event 5. (p1x: the comment had 0x4000000 as received and 8 as
sent)

## 0x00212B00 BuddyApiConnectCb

FUNCTION: 0x00212B00 _BuddyApiConnectCb (k1s 36 -> MATCH: the tree has eight values, one of them dropped at its leaf. Earlier notes: ea17e, was 151: the message type is a switch with the unknown-type default first (the game lays the sprintf, 'conn', then 'auth' out in that order), conn bodies 1, 3, 2/4, 6, auth bodies auth, 0, netw, user, miss/bsod/msrc, default; left: the game's code tree still tests 'bsod' (`cmp; jg dflt; je dflt`), ours drops it as a default case (the miss/bsod/msrc body equals the default one before the tree is built in ours, only after it in the game); tried: bsod alone in its own body; ea24e: a 240-s permuter run reached 29 only with an unused stack local (not applied); best score 36)
connection / login progress: iState 1 connecting, 2 online, 3 bad login, 4 bad user, 5 network, 6 other, 7 ..

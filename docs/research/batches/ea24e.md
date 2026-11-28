# ea24e (Opus escalation): EA SDK buddyapi / buddyclient (2026-11-29)

Results: 5 new MATCH, 0 lost (tuscore.py --cmp against build/ea24e/<tu>.base.json). buddyapi 70 -> 73 / 76,
buddyclient 61 -> 63 / 73. One more function is better (BuddyApiDropOldest 116 -> 58).

ea21e's rule (module-private globals file-static, in address order) has nothing to apply to in buddyapi: the TU
defines no globals.

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x2117A0 | 0x23 | MATCH (was 12) | 2 + permuter 1 s | BuddyRosterClearFlags returns the masked flags (the game callers 0x9565E / 0xBB496 / 0x1BE5A5 read EAX; SDK name BuddyRosterGetFlags); `pEntry->pRec->uFlags` at both uses gives the memory `and` (permuter, clean) |
| 0x2116E0 | 0x66 | MATCH (was 26) | 2 | BuddyApiPresence: **behaviour bug**: arg3 is the presence (the `!= -1` test and SetPresence), arg5 the SendIdle delay; the source passed arg5 everywhere |
| 0x211090 | 0xB2 | MATCH (was 45) | 1 | BuddyApiApply: the error arm is the else of `if (iResult == 0)` |
| 0x221050 | 0xD2 | MATCH (was 13) | 1 | BuddyLookupCreate: failed-start cleanup as the then-arm of `!= 0`, `return pLookup;` last |
| 0x21E6E0 | 0x1D1 | MATCH (was 56) | 2 | BuddyClientOnRoster: `iResult = -2;` on the failure path + one return, the 'D' exit an if/else arm; old-flag tests `> 0` |
| 0x212450 | 0x14E | NONMATCHING 58 (was 116) | 9 + permuter 240 s | BuddyApiDropOldest: block layout now the game's; BuddyRosterFreeMsg copy `__forceinline`; register homes of the two result values left (permuter 31 only with volatile + dead code, not applied) |
| 0x212B00 | 0x138 | NONMATCHING 36 | permuter 240 s | BuddyApiConnectCb: 'bsod' compare; permuter 29 only with an unused stack local |
| 0x220460 | | NONMATCHING 64 | 3 | BuddyClientInviteReply: goto-shared `return iResult` with `iResult = -3` in the default still folded (both defs -3); reverted |
| 0x21CB70 | | NONMATCHING 78 | 1 | BuddyClientRecvChat: swapped if arms put the no-'@' block first (worse); reverted |
| 0x2125F0, 0x21E8C0, 0x21F3A0, 0x21CCF0, 0x21F630 | | not attempted | | out of budget |

## Rules (ltcg-matching.md "ea24e")
- A 0 / -1 kept in a callee-saved register from the top and returned with `mov eax, reg` is a result variable
  with a second assignment that reaches the same return; VC constant-folds per use (0x21E6E0).
- A parameter "re-read at each use" can be different parameters: recompute `[esp+N]` per push depth (0x2116E0).
- Callers that read EAX mean a return value (0x2117A0).
- An error arm placed after the main tail is the else of the success test (0x211090, 0x221050).
- `static __forceinline` for an inline copy with calls that /Ob1 leaves out of line (0x212450; ea23e's rule).

## Header changes (include/eaonline/buddyapi.h)
- `unsigned int BuddyRosterClearFlags(BuddyEntryT *)` (was void; include/cg1/buddyclient.h already declared
  `unsigned`).
- `BuddyApiPresence(pApi, iState, iPresence, iArg, iDelay)` (parameter names; the game TUs already pass m_presence
  third).
No other src TU includes eaonline/buddyapi.h.

## symbols.csv
No new addresses.

# ea12a: EA SDK buddyclient, third pass (Sonnet, partial)

src/eaonline/buddyclient.cpp went from 38/45 to 45/57. The worker wrote 12 functions: 7 match and 5 are
NONMATCHING. tuscore --cmp: 7 gained, 0 lost. buddyapi is unchanged at 66/76.

The coordinator copied this report from the worker's build/reports/ea12a.txt, which also has the context-pack notes.

## Results

| va | name | status | note |
|---|---|---|---|
| 0x21DD10 | BuddyClientCreate | MATCH | [+0x8C0] loaded before the +0x1C store (a uFlags temp); BuddyXboxNew's result is stored even when the allocation failed, as in the game |
| 0x21DA70 | BuddyClientApplyFlags | MATCH | the body inside `if (pRec != 0)`; the last test is `(uOld & 0x3C000000) > 0` (jbe) |
| 0x21E5F0 | BuddyClientDisconnect | MATCH | returns int 0 |
| 0x21E1E0 | BuddyClientAdd | MATCH | aNames is [21][0x27] (0x333 bytes zeroed) |
| 0x21D840 | BuddyClientSendReply | MATCH | (client, user, tag, answer, pres flag, id); plain cdecl |
| 0x2202C0 | BuddyClientRequest | MATCH | `default: return -3` in the first switch; tag 'RDEM'; the cases written 1, 0, 3, 2 |
| 0x21EEE0 | BuddyClientReconnect | MATCH | unsigned `% 0x55` on the masked seed |
| 0x220460 | BuddyClientInviteReply | NONMATCHING 64 | the game preloads eax = -3 before the range test |
| 0x21CAF0 | BuddyNameSplit | NONMATCHING 5 | static; the registers of the three pointer parameters differ (try the ea10e parameter-order sweep) |
| 0x21DBD0 | BuddyClientAddReply | NONMATCHING 15 | only the BuddyNameSplit call set-up differs |
| 0x21E3A0 | BuddyClientSendIdle | NONMATCHING 9 | its callee 0x21D0E0 takes the client in ESI and is not written yet |
| 0x221050 | BuddyLookupCreate | NONMATCHING 13 | the failure exit's stores come after the pops in the game |

**Not written:**
- 0x21CAB0, 0x21D230 and 0x21C930: their callers are only in 0x21F630 and 0x21CCF0, two functions over 600 bytes.
- 0x21D0E0, 0x21CB70, 0x220DF0, 0x21D550, 0x21E6E0, 0x21DF60 and 0x21D2F0: the worker ran out of budget.

**Data check:** harness.py prints DATA? WRONG for 0x2202C0. Its tables (0x3C5E50, 0x3C5E9C) are static arrays in our
.data, not at the game's addresses. That is harmless to the harness MATCH, but the final link needs them at the game's
addresses.

## Rules

- **One exit through a variable:** a function that returns a constant (-1 / -3) on an early exit and another value
  on the main path matches only when written as one exit through a variable:
  `int iResult = -1; if (ok) { iResult = 0; ... } return iResult;` (0x21DBD0: 159 -> 15).
- **Trip count and unrolling:** a search loop `for (i = 0; i <= 20; i++)` (trip count 21) unrolls by 3, while
  `i < 20` unrolls by 5. Check the trip count against the game's unroll factor.
- **Out-of-range case:** write it as `default: return -3` inside the switch. That lets the compiler skip the range
  test on a path that already knows the value; an explicit test before the switch puts it in the wrong place
  (0x2202C0).
- **Multi-character constants** read in reverse against the bytes in memory: the bytes "MEDR" are 'RDEM' = 0x5244454D.
- **Unsigned bit tests:** `x > 0` emits jbe / ja, while `!= 0` emits je / jne.
- **Reused parameter slots:** the game stores later values over dead argument slots, and plain locals reproduce it.

## Merge items

- **Done:** buddyclient.cpp includes buddyxbox.h and protoaries.h, and its local BuddyXbox* / ProtoAries*
  declarations are gone. In include/eaonline/buddyclient.h, BuddyClientT's unknown byte runs are split into named
  members, and pXbox / pAries have real struct types.
- **Not done:** moving buddyapi.cpp's local buddy-client declarations into buddyclient.h.
  - BuddyApiT::pClient has to become `BuddyClientT *` first.
  - BuddyReplyT should become BuddyReqReplyT.
  - These signatures disagree between buddyapi.cpp and the real functions:
    - BuddyClientSendIdle is (client, const char *pRes, int iPres, int iDelay);
    - BuddyClientInviteReply reads only 3 arguments;
    - BuddyClientConnect takes a host string;
    - BuddyClientDisconnect returns int;
    - BuddyClientCreate returns BuddyClientT *.
  - The declarations of the 12 new functions are still in harness/eaonline/buddyclient.drv.cpp.

## Proposed symbols.csv rows

14 rows are in build/reports/ea12a.txt:
- BuddyClientDisconnect / Add / SendReply / ApplyFlags / Reconnect / AddReply / SendIdle;
- BuddyNameSplit, BuddyLookupCreate;
- guesses for 0x21D0E0 and 0x220FC0;
- the data tables s_apShow 0x3C5E38, s_apAnswer 0x3C5E50 and s_aReplyModes 0x3C5E9C.

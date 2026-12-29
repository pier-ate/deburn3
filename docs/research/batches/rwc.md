# rwc: second reader of rwb's 10 files (src/eaonline)
Comments only. Evidence: `build/coord/second_rwc.json`. 6 HOLD, 4 FIXED, 0 OPEN. `commentcheck.py` shows no row for these files.

| Verdict | File | What was wrong, and the proof |
|---|---|---|
| FIXED | include/eaonline/protohttp.h:14 | iSecure "1 = https": nothing ever sets it. ProtoHttpRequest compares it (protohttp.cpp:354) but stores only host, mode and count (machine code 0x219864-0x2198F8) |
| FIXED | include/eaonline/protossl.h:66 | iRdEnd is first the count of the header's bytes, up to 4 (protossl.cpp:889-915) |
| FIXED | src/eaonline/rankquery.cpp:614 | "the test holds before all rows have come" read as if 'list' could answer 1 too early; iState > 0 is tested first, until RankQueryNotify has seen all rows |
| FIXED | src/eaonline/buddyxbox.cpp:104 | a failed request for the mute list gives an empty text, not a wrong one (below) |
| FIXED (same file) | src/eaonline/buddyxbox.cpp:198 | BuddyXboxReset does not stop all tasks: BuddyXboxStop never touches hMuteTask |
| HOLDS | cryptrsa.h, cryptrsa.cpp, protohttp.cpp, protossl.cpp, rankquery.h, buddyxbox.h | |

## The three possible mistakes, in the machine code

- **0x224240: CONFIRMED, but practically not reachable.** 0x2243B1 calls BuddyLookupCreate, 0x2243B9 stores the result untested and sets state 1; 0x224551-0x224555 then calls through
  [0 + 8]. BuddyLookupCreate returns 0 when XNetDnsLookup (0x3392D6 -> 0x342FC7) fails at once: a host name with an empty part ("a..b", 0x342A49), no memory (0x2747), no event
  (0x277B), network not started (0x276D). A name that does not exist is no such case: it ends in state 0x1001. The names come from the game or from EA's server (web addresses), so it
  needs a malformed address from the server or a lack of memory.
- **0x2258E0: WRONG.** The code in the game has no test, as rwb says, but the count cannot stay at -1. XOnlineMutelistGet (0x324F63) writes 0 to it (0x324F87) and clears the array
  before anything else; its task writes the real count only after success (0x32231F-0x32233C). The one path that leaves -1 is "XOnline not started" (0x324F71): it returns an error,
  BuddyXboxStart sets hMuteTask to 0, and BuddyXboxPollMuteList does nothing. With count 0 the text is empty and BuddyClientSendMuteList (0x21DB40) sends nothing.
  **Take the row 0x2258E0 out of original-bugs.md.**
- **0x21E3A0: CONFIRMED and reachable, but it ends sooner than "the next sign-in".** 0x21E42B-0x21E441 starts the list again only for 5 or 6 -> 1. The race sends 5
  (onlinestage.cpp:138), which stops and empties it (BuddyXboxReset); "Appear offline" in the online pause menu (pausemenu.cpp:643) sends 0; going online later is 0 -> 1, no start.
  The next online race that the player starts visibly sends 5 again and the room afterwards 1 (lobbyroom.cpp:129): that is 5 -> 1, and the list starts. Until then no invitations
  come in, and inviting somebody fails too, because BuddyXboxGameAction looks in the emptied list (buddyxbox.cpp:327). Read in the code, not seen in play. Better row:
  `| 0x21E3A0 | the Xbox friends list | "Appear offline" chosen during an online race does not start the list again, nor does going online later | A new start | No invitations in or out until the end of the next online race, or the next sign-in | read in the code |`

## Another row to correct
- 0x21A8B0 RankQueryRequest, "perhaps empty rows in the online rankings": the game cannot get there. All four callers (rankrequests.cpp:30, 47, 65, 86) call RankQueryReset(.., 1)
  first, which empties the slots. The effect is "Nothing: the game empties the slots before each request".

## New possible mistakes of the original
| Address | What happens |
|---|---|
| 0x219570 (machine code) | iSecure is never stored: an https connection is never reused, and a plain request to the same host after an https one would go out over the secure connection. No effect: the game makes a new client for each text |
| 0x2190E0 (source) | Mode 2 (header and body) does not count the body bytes that came with the header, so a body of known length ends as failed. No effect: the game asks only in mode 3 |
| 0x225980 (machine code) | The request for the mute list is not closed on a stop; the next start overwrites its handle, and the task is lost. Only when the friends' connection ends or a race starts before the list has come |

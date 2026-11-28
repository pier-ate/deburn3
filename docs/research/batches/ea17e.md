# ea17e (Opus escalation): EA SDK buddy / lobby / rank / xluser TUs (2026-11-28)

Results: 5 new MATCH, 0 lost. 2 more functions are better, and the ea12a / ea14e merge items are done.
buddyapi 66 -> 67 / 76, buddyclient 57 / 72 -> 58 / 73 (0x21DB40 written), xluserxbox 9 -> 10 / 13, rankquery 10 -> 11 / 18,
eaonline_2262e0 9 / 9. The rest of the assigned TUs are unchanged. Checked with tuscore.py --cmp against
build/ea17e/<tu>.base.json: 0 lost in every TU I touched.

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x21DB40 | 0x86 | MATCH | 1 | BuddyClientFn21DB40, the BuddyXbox notify callback: written. Its stand-in is gone. |
| 0x2114B0 | 0x50 | MATCH | permuter | BuddyRosterFreeMsg: the list is read into a local `pList` before LobbyListGet. |
| 0x2109F0 | 0x90 | MATCH | permuter | XlUserStatus: uses `pRef->aStatus` at every use; there is no local status pointer. |
| 0x219EB0 | 0x5A | MATCH | permuter | RankQueryNotify: aEvent is scoped to the if, and its two zero words are one chained store. |
| 0x212B00 | 0x138 | NONMATCHING 36 (was 151) | 5 | BuddyApiConnectCb: the type test is a switch with the default first. Left: the game still compares 'bsod' (see the rules). |
| 0x2116E0 | 0x66 | NONMATCHING 26 (was 54) | 2 | BuddyApiPresence: two separate `return -4` ifs. Left: the game re-reads iPresence from its stack slot; ours keeps it in edi. |
| 0x211090 | | NONMATCHING 45 | 1 | BuddyApiApply: a goto tail for the error return scored 63 and was reverted. |
| 0x219F10 | | NONMATCHING 48 | 2 | RankQueryListDone: case 0 inside the switch scored 92 and was reverted. Same pattern as 0x212B00: 'ulst' carries the default's body. |
| 0x217360 | | NONMATCHING 1 | 0 | LobbyApiUpdate: 30 variants were tried earlier. The permuter can't build lobbyapi ("symbol _LobbyApiOnce: 2 candidates"). |
| 0x2209B0 | | NONMATCHING 6 | permuter 120 s | BuddySockClose: no gain. |
| 0x210BB0 | | NONMATCHING 7 | permuter 120 s | no gain |
| 0x2109B0 | | NONMATCHING 8 | permuter 120 s | no gain |
| 0x21BFC0 | | NONMATCHING 15 | 0 | LobbyListCompare: read only. The game finishes `**ppA` in eax before it loads pList. |
| 0x21A500 | | NONMATCHING 44 | 0 | RankQueryCreate: read only. The game keeps pSlots in EBX for the memset and the loop. The loop pointer's base is +0x9E (uKey0, the lowest ushort), ours +0xA8. |
| others in the brief | | not attempted | | buddyxbox, lobbysession, lobbytracker, protohttp, protoaries, netconnxbox (out of budget) |

## Merge items done
- **ea12a / ea14e: buddyapi.cpp's buddy-client declarations moved.** They are now in include/eaonline/buddyclient.h,
  with the real signatures.
  - BuddyApiT::pClient is `struct BuddyClientT *`.
  - BuddyApi's callbacks keep their argument types and are cast to BuddyReqReplyT / BuddyClientEventT /
    BuddyClientChangeT where they are registered.
  - New names, set in symbols.csv: 0x21F210 BuddyClientBlockRec, 0x21F290 BuddyClientAction and 0x21F320
    BuddyClientRosterSend (previously BuddyClientFn21F210 / Fn21F290 / Fn21F320).
  - BuddyClientSend, BlockRec, RosterSend, Action and InviteReply now have typed parameter lists, including the
    trailing arguments BuddyApi passes and the bodies ignore.
  - harness/eaonline/buddyclient.drv.cpp only declares the helpers the header does not.
- **EaLookupCreate 0x2262E0** is `struct BuddyLookupT *(const char *pName, int iTimeoutMs)`. eaonline_2262e0.cpp includes
  buddyclient.h, and buddyclient.cpp no longer needs the `(int)pName` cast.
- **0x21DB40** is written, and its stand-in line is gone from harness/eaonline/buddyclient.standins.nogl.cpp.

## Merge items open
- **protossl.cpp (ea16e's file, not touched):** it still declares `void *BuddyLookupCreate(const char *, int)` locally.
  It could include eaonline/buddyclient.h instead and cast the result: the header returns `BuddyLookupT *`.
- **BuddyApiConnect(pApi, int iAddr, ..):** the public signature is unchanged, because game TUs call it. buddyapi.cpp
  casts `iAddr` to the host string BuddyClientConnect takes. BuddyApiPresence's iArg is handled the same way (cast to
  `const char *` for BuddyClientSetUnk).

## Rules (ltcg-matching.md "ea17e")
- If the game lays out an if chain on a message type backwards (the else branch first), the source is
  `switch (t) { default: ..; case B: ..; case A: .. }`. The case bodies follow source order, and a leading default
  falls through. 0x212B00: 151 -> 36.
- Cases whose body equals the default's: give them their own body to keep their compares in the tree. This was
  partial: 'bsod' is still dropped.
- Reading a member passed to a call into a local fixed a later eax/ecx tie (0x2114B0).
- Cross-module prototypes for non-/GL cdecl callees may list trailing parameters the body never reads.

## symbols.csv
- Appended: 0x0021DB40,BuddyClientFn21DB40 (source ea17e).
- Renamed: 0x21F210, 0x21F290 and 0x21F320 (see above).

## Process notes
- At 120 s per function, the permuter found MATCHes on 3 of the 7 functions it ran on (all three in under 10 s), but a
  buddyclient run takes about 6 minutes. A follow-up batch could rerun build/ea17e/permall.sh over the rest of
  build/ea17e/permlist.txt, starting at `lobbyapi 0x216D50`; lobbyapi needs a fix for the permuter's duplicate-symbol error first.

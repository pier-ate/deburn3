# rvz: second reader of rvw (network code)

**24 files: 16 HOLD, 7 FIXED, 1 OPEN** (`build/coord/second_rvz.json`, 23 entries). Only comments were changed; commentcheck.py shows one CODE row, rvw's local `recent`. No full link. Files are in src/net unless named.

| Verdict | File | Proof |
|---|---|---|
| HOLDS | resetmessages, playeraddress, sortplayerids, ipaddress, netmsggamemodestatus, netmsgvoicestate, voicepeers, voicemode, voiceinit, acosdeg, rotationmaths; include/net: netmsg, recentplayers, ipoctets, networkplayer, sessionhost | see the evidence |
| FIXED | snapshothandlers.cpp:55; snapshotheaderhandler.cpp:1, 68 | the snapshot is neither the host's nor a race's, but the best crash of a Crash Party, sent by its player (onlinemode.cpp:747-788; only call 0x2ADEB) |
| FIXED | sessionreset.cpp:22; recentplayers.cpp:41 | also empties the send buffer and stops the exchange; a player met again keeps his place |
| FIXED | redteamcount.cpp:51; normalisefast.cpp:1; include/net/netvoice.h:1 | half is rounded down (0xFEECC): one red player of three gives false; all eight calls are in the audio, none in the camera; 0x82FC bytes, not 0x8300; 0xFC420 is Construct, not the constructor |
| OPEN | netsession.cpp | needs SNetMsgEntry, ResetNumFramesDropped, NotifyLobbyEvent renamed. Corrected: the 24 "message entries" at +0x3B70 are traffic poses; no poses are sent in the Crash Party; the host reads the new-host messages too |

Also corrected in files that rvw left open: netmsgblocks.cpp:1 (NETMSGTYPE_PEERS; NAT_DATA does not exist), networkplayer.cpp:2137 (path of connecting.cpp).

## Possible mistakes of the original (no others found)

| Address | Verdict | Proof; can the game get there? |
|---|---|---|
| 0xFD830 | CONFIRMED, no effect | 15.0 stored at 0xFDAA2, overwritten at 0xFD9B4 before the comparison at 0xFDA12; returns during the look-up (0xFD8E6) |
| 0xFCE80 | CONFIRMED | netsession.cpp:764-774. Needs two new-host messages in one frame to skip a player. The one who told us is always told again; harmless |
| 0x100E80 | CONFIRMED | 0x100ED7 to 0x100EE6. Only when both cars are wrecks (only call 0x100C9C) and some 75 ticks of messages wait: a very bad connection |
| 0x1024C0 | **WRONG: not harmless** | With a size that is a multiple of 1000 the last block (0x10255D) is sent with 0 bytes *instead of* its 1000. The receiver takes the recording as complete (onlinemode.cpp:801) and the replay ends on what the buffer held before. Crash Party only; packets are 3 bytes (driving) or 8 (crashed), so by estimate 1 replay in 1000 |
| 0xFD7D0, 0xFE1E0, 0xFE230 | CONFIRMED | 0x1B7136 passes 0 for a refusal, no handler reads it. Reachable when the other console does not know us yet or has dropped us; mostly harmless, as the answer shows that the way works |
| 0xFE320 | CONFIRMED, not reachable | 0xFE366 jumps over the store, but the sender always sets NETMSG_PENDING (0x1B6E10) |
| pausemenu.cpp:258 | CONFIRMED | 0x86452 reads 0x5A3740, written at 0xA1652 (launch) and in Prepare; SetNewHost writes only +0x80. After a change of host the new host gets the plain question; text only |

## Rename wishes (for rn3)

| Address | Old | New | Verdict, reason |
|---|---|---|---|
| written by 0xFDBA0, 0x6B130; 0xFE520; 0xFE590 | SNetSlot; m_slots, m_numSlots; ResetSlots; FindSlot | SNetPlayerResult; m_results, m_numResults; ResetResults; FindResult | AGREE: results (g_netResults exists already); FindPeerSlot, FindLocalSlot, FindSlotInline (onlinemode.cpp) with them |
| +0xBE0; +0x4F6; +0x307E0 | m_peers; m_newestStamp; m_freePlayers | m_startData; m_snapAckedStamp; m_allPlayers | AGREE: start message's payload; last confirmed block; all eight records |
| +0x30DC0 | m_lobbyHostId, g_hostPlayerId | m_launchHostId, g_launchHostId | AGREE: not changed with the host |
| 0xFE410 | ResetNetworkTime | ResetForNewEvent | better than ResetForNewGame: also called between rounds (0x28155, 0x2873F, 0x2BA8C) |
| 0xFD400; 0xFED70 | ResetNumFramesDropped; IsReliableMsgType | StartCountingDroppedFrames; IsGameDataMsgType | AGREE: starts the count (0x29CFB); cars, results, mode |
| 0x102B50; 0xFD720 | ClearPlayerLive; NotifyLobbyEvent | OnPlayerAddressChanged; LeftGameCallback | AGREE: address hook; leave callback (/alternatename line in netsession.cpp must follow) |
| 0x468928; inline; - | g_playerMsgBuffer; PhysicsMonitor; CNetRecQueue; CNetRaceState::finished; VOICESTATE_ (netvoice.h) | g_outMsgBuffer; NetClockSinceBaseInline; SCarMsgPoses; finishReason; NETVOICE_ | AGREE: as rvw says |
| +0x3B70 | SMatPair; SNetMsgEntry (new) | STrafficPose; STrafficPoseCtor | AGREE; the second is a stand-in for the same record and needs a name of its own |
| files | netsession_min.h, sessionslots, joinhandlers, netmsgblocks, netmsgdata | netsession.h, sessionresults, eventhandlers, netmsgpeers, netmsgsnapshot | AGREE: what they hold; none is taken |
| 0x142990; 0x142CD0; file | AmbientLoopStart; AmbientLoopStartSkid; ambientloop.cpp (AmbientLoopResetFields, CheckSize_CAmbientLoop) | WreckLoopStartCrash; WreckLoopStartSkid; wreckloops.cpp (WreckLoop..) | first one better than WreckLoopStart: it starts the two crash voices; others AGREE |
| 0x677FB0; 0x731F98; 0x572988 (rvr) | g_localSlotB; g_localCountB; g_netCars | g_firstNetworkCar; g_numNetworkCars; m_players of the session | AGREE |
| 0x667E90; 0x731F90 (rvr) | g_localSlotA; g_localCountA | one name with g_playerCars; g_numPlayers | better: hud/racestate.h:12 names 0x731F90 so already |

SRec16, SObjD0, GetRec (networkplayer.cpp) stay open: a vector and a vehicle's spin, e.g. GetSpin.

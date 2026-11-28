# ea10a: EA online SDK, buddyclient (and buddyapi, not reached) (2026-11-28)

Files touched: src/eaonline/buddyclient.cpp, include/eaonline/buddyclient.h, harness/eaonline/buddyclient.{drv,standins.nogl}.cpp.
tuscore --cmp: buddyapi 0 changed / 0 lost; buddyclient 7 gained, 0 lost. `progress.py eaonline`: buddyclient 38/45 (was 31/37), EA SDK 272 / 345 attempted.
buddyapi.cpp untouched: 0x210F00 + caller 0x2125F0 (a 600-byte function calling the statics 0x211090 (two 0x108-byte structs by value) and
0x2123D0, plus 0x210F50 / 0x210E70) is a cluster of its own; the other 13 functions of the list were not reached (budget ~70 calls).

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x21D280 | 31 insns | MATCH | 5 | BuddyClientReqSet, static (EAX seconds, ECX slot, ESI client, pReply/pArg stack): `(iSlot, iSeconds, pClient, pReply, pArg)` param order; row through `(int *)pClient + slot*5` int indices 0x241.. (not &aSlots[i], that folds +0x904), `piRow` assigned AFTER the timeout `if`, store order tag, id, arg, reply, timeout, return piRow[0x242] |
| 0x21D780 | 64 insns | MATCH | 1 | BuddyClientSendRaw(client, tag, rec, pReply, pArg, seconds): BODY <= 255 and no SUBJ else -3; tags 'SEND' (slot 2) / 'BRDC' (slot 4); ProtoAriesSend(pAries, tag, 0, rec, -1) |
| 0x21E4C0 | 49 insns | MATCH | 1 | BuddyClientBroadcast(client, rec, pReply, pArg, seconds) (new name): the 'BRDC' half of SendRaw |
| 0x21DE90 | 49 insns | MATCH | 1 | BuddyClientClear: pop every table node into pRemoved(LobbyListRemove), roster callback event 'rost', destroy table + list |
| 0x21EB80 | 21 insns | MATCH | 1 | BuddyClientDestroy: pPeer->pClose, Clear, Disconnect(0x21E5F0), BuddyXboxDelete(0x225B60), Clear, ProtoAriesDestroy, pRemoved(client) |
| 0x21CA20 | 44 insns | MATCH | 4 | BuddyClientDeviceId (new name): `$%c%c%c%c` of aDevice[0xC..0xF] -> TagFieldGetHex(text, value, 0x11); first 16 bits, else NetConnElapsed(pAries). Needed `aDevice` as a real struct field (eax+const addressing), `char aText[0x14]` before the value, `memset(v,0,0x10); v[0x10]=0` (the game's 4 dword stores + byte; `= {0}` gives a different layout) |
| 0x221190 | 74 insns | MATCH | 3 | BuddyAddrLocalize (new name): AF_INET only; copies the address, zeroes the IP, XNetGetTitleXnAddr (0x33932E, stdcall) & 0x60 -> IP bytes from the XNADDR; -1 length mismatch / -2 no address / -3 not AF_INET. `if (family == 2) {..; if (flags) {...; return 0;} return -2;} memset; return -3;` |
| 0x221290 | 39 insns | NONMATCHING 22 | 4 | BuddyLocalIp (new name): localizes 192.168.1.1:79. The game zeroes both structs with xor/dword stores, stores port[0] explicitly and reads the result IP as one dword (cl/ch) plus bytes 2,3; ours byte loads; tried memset (22), +aPort[0]=0 (29), aggregate initialisers (worse) |
| 0x21CAB0, 0x21D230, 0x21CAF0 | | not attempted | | statics whose callers are inside 0x21F630 (3199 bytes) / 0x21DBD0 (wave 2) |
| 0x2202C0, 0x21EEE0, 0x21DD10 | | not attempted | | 0x2202C0 is a 4-way switch with slot calls to 0x21D280 (static is ready for it); 0x21DD10 BuddyClientCreate (0xD6C zeroed client, TagFieldCopyStr x2, ProtoAriesCreate) disassembled only |

## New facts and rules

- A static whose original takes EAX/ECX: with two int params the compiler gives the FIRST declared param to the register that is used first; to get (EAX = seconds, ECX = slot) declare `(slot, seconds, ...)` when the body uses slot first (check with tools/dlldis.py).
- `&client->aSlots[i]` folds the +0x904 into the displacement; the game's `lea ecx,[esi+ecx*4]` + `[ecx+0x904]` is `((int *)pClient + i*5)[0x241]`: the pointer must be computed after the earlier code (assigning `piRow` after the `if` kept it out of a callee-saved register).
- Statement order inside a store group is scheduler-neutral EXCEPT the position of the returned load: `reply store; timeout store; return row[0x242]` matched, `timeout; reply; return` did not.
- 0x243210 (NetConnElapsed) takes the ProtoAries ref as an argument when called from the buddy client (`push [esi+0xC]`), nothing elsewhere: declared `unsigned int NetConnElapsed(...)` in buddyclient.cpp.
- `if (p->field == 2) { ...; if (flags & 0x60) {...; return 0;} return -2; } memset; return -3;` puts the -2 block right after the success ret (the game's layout); an early `return -2` for the inverted test puts it before.

## Header changes (include/eaonline/buddyclient.h, layout unchanged; shared but EA-only)

- `int iUnk08` -> `BuddyPeerT *pPeer` (new BuddyPeerT with pClose at +0xC); `int iUnk0C` -> `void *pAries`; `aUnk24[0x104]` split into aUnk24[0x84] + `char aDevice[0x80]` at +0xA8; `aUnk8D4[12]` -> `void *pRosterUser` (+0x8D4), `BuddyClientEventT pRosterCb` (+0x8D8), aUnk8DC[4].
- merge item from ea8a (include buddyxbox.h instead of loose BuddyXboxSetCb/Command/SetHook declarations): NOT done, no budget; buddyclient still declares them loosely.
- BuddyClientSendRaw's declaration changed to `(client, tag, const char *rec, BuddyReqReplyT, void *, seconds)`; BuddyClientSend (0x21E490) casts its ints. buddyapi.cpp declares `BuddyClientClear(void *)` / `BuddyClientDestroy(void *)` separately (other TU, harmless).

## Proposed symbols.csv rows (not applied)

0x0021D280,BuddyClientReqSet,func,register,likely,ea10a,static; EAX seconds ECX slot ESI client + pReply pArg stack; fills a request slot (tag table 0x3C5E28)
0x0021D780,BuddyClientSendRaw,func,cdecl,likely,ea10a,"(client, tag 'SEND'/'BRDC', rec, pReply, pArg, seconds): BODY<=255, no SUBJ"
0x0021E4C0,BuddyClientBroadcast,func,cdecl,likely,ea10a,"(client, rec, pReply, pArg, seconds): 'BRDC' request"
0x0021DE90,BuddyClientClear,func,cdecl,likely,ea10a,drops all records; roster callback event 'rost'; frees table and list
0x0021EB80,BuddyClientDestroy,func,cdecl,likely,ea10a,tears the client down (peer close; Clear; Disconnect; xbox delete; ProtoAriesDestroy; free)
0x0021CA20,BuddyClientDeviceId,func,cdecl,likely,ea10a,16-bit id from "$"+4 chars of the +0xA8 token via TagFieldGetHex else a tick
0x00221190,BuddyAddrLocalize,func,cdecl,likely,ea10a,"(out, len, in, len): AF_INET copy with the console IP (XNetGetTitleXnAddr 0x33932E)"
0x00221290,BuddyLocalIp,func,cdecl,likely,ea10a,console IPv4 (host order) via BuddyAddrLocalize on 192.168.1.1:79
0x0033932E,XNetGetTitleXnAddr,func,stdcall,likely,ea10a,"XDK (XNADDR *): flags, ina in the first four bytes"

## Context pack / tooling gaps

- No ctxpack existed for ea10a. xbedis + `--callers` + tools/dlldis.py (own-build disassembly) were enough.
- harness.py prints a `DATA?` line for static tables: a static table defined after the other module data gets the wrong address; define it in address order (0x3C5E28 before 0x3C5EB0).

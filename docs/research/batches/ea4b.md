# ea4b: EA online SDK rankquery, dirtynetxbox, 21c3e0 (2026-11-28)

Nothing committed. `progress.py eaonline`: EA online SDK 156 matched / 187 attempted / 433 (before: 118 / 140; ea4a's work included).

| va | size | status | note |
|---|---|---|---|
| 0x21A280 | 35 | MATCH | RankHashStr, `static` (hash in EAX, string in EDX); hash `h*0x83 + (c & 0x5F)` over chars > ' ' |
| 0x219EB0 | 87 | NONMATCHING 8 | RankQueryNotify (slot callback): EAX/ECX swap only; lies in the protohttp split range |
| 0x21A3C0 | 152 | NONMATCHING 20 | RankQueryMatch: pure EBX/EBP swap; separate `if (..) return 0;` per compare gives the game's layout |
| 0x21A460 | 156 | NONMATCHING 53 | RankQuerySet: load order of pQuery/pSlot differs |
| 0x21A6E0 | 133 | NONMATCHING 27 | RankQueryStatus ('cate'/'list' tags): epilogue layout |
| 0x21A860 | 79 | MATCH | RankQueryReset |
| 0x21ABF0 | 108 | MATCH | RankQueryGetFlags |
| 0x21AC60 | 58 | MATCH | RankQueryCount (tail `jmp` to the 0x1B35F0 getter) |
| 0x21AD80 | 107 | NONMATCHING 15 | RankQueryFunc_21AD80: -6 block position |
| 0x21ADF0 | 90 | MATCH | RankQueryDestroy |
| 0x214820 | 29 | MATCH | SocketLookupFree (XNetDnsRelease at +0x54, then CRT free) |
| 0x214BF0 | 39 | NONMATCHING 25 | SocketHtonl byte swap (game: `xor ecx,ecx; mov ch,al`) |
| 0x214C20 | 34 | MATCH | SocketNtohl (`x >>= 8` chain into a byte array, read back as dword) |
| 0x214C50 | 58 | MATCH | SocketInAddrGetText (sockaddr_in shaped local, buffer 0x41CD40, 20 bytes) |
| 0x214C90 | 57 | MATCH | SocketInTextGetAddr |
| 0x21C3E0 | 12 | MATCH | LobbyListSetUser (list +0x34 = LobbyListT::iUser34) |
| 0x21C3F0 | 8 | MATCH | LobbyListGetUser |
| 0x21C540 | 11 | MATCH | NetTimeGetSeconds (CRT time(0) at 0x245D18) |

Not attempted: 0x21A8B0, 0x219F10 (as told), 0x2147A0, 0x214840, 0x214910, 0x214A30, 0x214AB0, 0x2148D0 (XDK-heavy dirtynetxbox
rest), 0x21AE50/0x21AEB0, 0x21C400/0x21C440/0x21C550/0x21C580/0x21C5A0, the 0x21C5C0 module (budget).
0x21A5D0 (RankQueryOpen) and 0x21A770 (SetRange) not done either. Totals: 11 MATCH of 18 attempted (new this batch), 7 NONMATCHING.

## New matching rules

- VC 13.10 non-/GL: separate `if (c1) return K; if (c2) return K;` statements give the early returns INLINE at the point
  of the first test (the jumps of both tests share one block there); a single `if (c1 || c2) return K;` or `&&` form
  moves that return block to the end of the function. 0x21AC60/0x21ABF0 MATCH only with separate ifs; 0x21A3C0's layout
  likewise (six separate `return 0` ifs). If the game's early-return block sits between the tests, split the ifs.
- A `switch` with sparse cases (-98, -92, -91) emits the case arms out of line in the game's order where an if-chain does
  not (0x21AD80, 0x21A6E0 tag test).
- A comparison `uSeq >= getter()` where uSeq is unsigned short and the getter returns int needs `(unsigned int)` on the
  getter result to get the game's `cmp; sbb eax,eax; inc eax` (else `setge`).
- A sockaddr-shaped local (16 bytes, address bytes at +4) is what `sub esp,0x10` + bytes at [esp+4..7] means (0x214C50).

## Split corrections

- 0x219EB0 (87 bytes) is a RankQuery function (callback taking a RankSlotT), not ProtoHttp: rankquery starts at 0x219EB0.
- 0x21C3E0 and 0x21C3F0 (setter/getter of LobbyListT +0x34) belong to LobbyList; 0x21C540/0x21C550 are NetTime.
  config/tu_split_eaonline.csv ea12 could be renamed `eaonline: NetTime, LobbyList user, hex parse` (the 0x21C400
  helper is a static hex parser used by 0x21C440; its caller 0x21C440 is not written yet).
- 0x214820 / 0x214840 / 0x214910 / 0x2147A0 are the lookup-block (XNetDnsLookup) functions of dirtynetxbox; 0x214A30/0x214AB0 are
  text<->sockaddr parse/format with the address at +4.

## Merge items

- include/eaonline/rankquery.h (own): renamed iUnk10/14/18/1C/20 to pfNotify/pUser/uFlags/iState/pBuf, slot gained iState,
  uCount/uSeq/uMax, uHash; new typedef RankNotifyT; added declarations for the 9 new functions.
- New headers: include/eaonline/dirtynetxbox.h, include/eaonline/eaonline_21c3e0.h (LobbyListSetUser/GetUser are declared
  there, not in lobbylist.h: merge item, add them to lobbylist.h when the TUs are unified).
- New harness files: harness/eaonline/{dirtynetxbox,eaonline_21c3e0}.{drv,standins.nogl}.cpp.
- RankQueryCreate's field renames changed only names (score unchanged at 44).
- config/tu_split_eaonline.csv: ea7 start 0x219EB0; see above for ea12.

## Proposed symbols.csv rows

0x00219EB0,RankQueryNotify,func,cdecl,likely,ea4b,"slot callback (_,_,RankSlotT*): if the list getter equals slot+0x9A, iState=-1 and calls the query's pfNotify with a 'list' event"
0x0021A280,RankHashStr,func,custom,likely,ea4b,"static; EAX = hash, EDX = string; h*0x83+(c&0x5F) for chars > ' '"
0x0021A3C0,RankQueryMatch,func,cdecl,likely,ea4b,"(query,slot,first,last,names,count): does the slot hold this request"
0x0021A460,RankQuerySet,func,cdecl,likely,ea4b,"(query,slot,first,last,names,count): store the request and its name hash"
0x0021AD80,RankQueryFunc_21AD80,func,cdecl,likely,ea4b,"(query,arg,sel): -0x62 counts, -0x5C max, -0x5B 0"
0x00214820,SocketLookupFree,func,cdecl,likely,ea4b,"XNetDnsRelease(+0x54) then CRT free"
0x00214BF0,SocketHtonl,func,cdecl,likely,ea4b,"byte swap"
0x00214C20,SocketNtohl,func,cdecl,likely,ea4b,"byte swap via a byte array"
0x0021C3E0,LobbyListSetUser,func,cdecl,likely,ea4b,"list+0x34 = v"
0x0021C3F0,LobbyListGetUser,func,cdecl,likely,ea4b,"returns list+0x34"
0x0021C540,NetTimeGetSeconds,func,cdecl,likely,ea4b,"CRT time(0)"
0x0021C400,HexParse,func,custom,likely,ea4b,"static helper of 0x21C440; eax = text, esi = out; returns the advanced pointer"
0x0021A8B0 is named RankQueryRequest already (not done).

## Context pack gaps

- No ctxpack existed for ea4b (task named none); work used xbedis/convprobe directly.
- build/agent_ea1/waves.py wave names no longer match the task's ea-w numbers.
- convprobe disassembly mid-instruction output at function tails (0x21AC90) is garbage when read past the ret.

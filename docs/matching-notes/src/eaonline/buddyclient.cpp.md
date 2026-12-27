# Matching notes: src/eaonline/buddyclient.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

---- module data ----
(p4x) in the game's order (.data 0x3C5E28-0x3C5ECC): a native object keeps the source order.
tags of the request slots, indexed by slot. The game's table has four entries: slots 4 and 6 read on into s_apShow and
send a pointer as their tag, which BuddyApiAddCb takes for an unknown request (event 10), as it does the zeros.

file statics (ea21e, as XlUser's 0x41CD30): no pointer store can alias them, so VC may move their loads and
stores across stores through pointers (BuddySockClose 0x2209B0 6 -> MATCH)
(p4x) all with an initialiser: the zero data then stand in definition order, as in the game.

(p4x) 0x41CFC8 (12 bytes) and 0x41CFE0 (4 bytes) belong to this object too and nothing in the game reads them: public
data nobody uses, names and types unknown (an unused static would not be in the image)

---- ea14e: the presence / roster handlers, the connect call and the update pump ----

## 0x0021C9A0 BuddyAttrBits

FUNCTION: 0x0021C9A0 _BuddyAttrBits (a handler: (client, event by value); ATTR flag bits 20 -> 24, 18-19)

## 0x0021CA20 BuddyClientDeviceId

Two copies of each of the next two helpers: the game calls BuddyNameStrip / BuddyClientSetState out of line from
BuddyClientUpdate (0x21FDAF; 0x21F714, 0x21F80F, 0x21F957, 0x21F9A5, 0x21FAEA) but has the same code expanded in
the handlers (0x21D2F0, 0x21D550, 0x21E6E0), BuddyClientConnect and the connect-timer branch of BuddyClientUpdate
(ea14e: one __inline helper gives all-or-nothing, and an out-of-line call where the game expands it costs the
caller's frame). The expanded copies are the *Inline ones.

## 0x0021CAF0 BuddyNameSplit

FUNCTION: 0x0021CAF0 _BuddyNameSplit (static: the two lengths FIRST in the parameter list (stack), the three pointers last take the registers (ea13b); register conv: eax = text, ebx = tag out, edi = resource out; "tag/resource" copied into the two outputs; the resource copy starts at the cut, so it is empty)

## 0x0021CB70 BuddyClientRecvChat

FUNCTION: 0x0021CB70 _BuddyClientRecvChat (k1s 78 -> MATCH: the domain part has its own `if (pAt != 0)` after the USER if / else. Earlier notes: convention matches (EBX = event, client on the stack); the game saves EDI only inside the '@' branch (pDomain) and merges the two USER SetString tails with the no-'@' block placed last, ours saves EDI at entry; first draft, TIME went to iD (+0xC); best score 78) (static, register conv: EBX = event; client on the stack)
'RECV': a chat message. The sender "user@domain/resource" is split into USER / DOMN / RSRC, the event becomes 'chat'
with the message's TIME, and goes to the message callback.

---- ea12a: presence / request / lookup functions ----

## 0x0021CCF0 BuddyClientParsePresence

FUNCTION: 0x0021CCF0 _BuddyClientParsePresence (k1s 227 -> MATCH: the code letters by shift instead of byte pointers
into aLang (227 -> 56), BuddyLangFind returning short with its register parameters second and third, a return in the
last arm. Earlier notes: control flow and calls agree; register homes differ: the game keeps pEv in EBX, pProd in EBP, iFull in EDI and &pRec->aStatus in a stack slot, ours pEv in EBP / the status pointer in EBX; the middle BuddyLangFind call (count 1, local code) is expanded inline in the game and called in ours; tried a pStatus local and direct pRec->aStatus (153 -> 227 once the function stopped being static: as a static it took a register convention); best score 153 as static, 227 cdecl as the game)
A presence record ('PGET' / roster) into a buddy record: SHOW index, CHNG, TITL, PROD (+ EXTR), STAT (EX, the
language fields), ATTR bit 10 -> flag 0x1000. Returns 1 when the record has no CHNG field (a full update).

## 0x0021E1E0 BuddyClientAdd

(p4x) Not in the game's image: nothing calls it and the linker dropped it (/OPT:REF). One or more functions of the
original file between BuddyClientAdd and BuddyClientXboxFriends used these literals: "ENAB", the action text, "Bud ",
"Game" and the event format stand at 0x370500-0x370542, in front of their first users' other literals. What they did
is a guess; only the literals and their order are known.

## 0x0021E6E0 BuddyClientOnRoster

FUNCTION: 0x0021E6E0 _BuddyClientOnRoster (a handler: (client, event by value))
ea24e: one `return iResult;` at the end with `iResult = -2;` assigned on the failure path (the 'D' change an if/else
arm, not an early return): iResult then has two values, so VC keeps the 0 in ESI from the top (`mov eax,esi`) instead
of folding it; the old-flag tests are `(x & m) > 0` (jbe) (56 -> MATCH).
'RNOT': a roster change. CHNG "D" drops the user's list flags; otherwise the ATTR bits are merged in, and for "X" /
"A" a user that left the blocked (0x80000) or invited (0x40000) state is marked pending (4). 0, or -2 on failure.

## 0x0021E8C0 BuddyClientXboxFriends

FUNCTION: 0x0021E8C0 _BuddyClientXboxFriends (j1s 180 -> MATCH: pEvents[i].x written out at every use, no pointer local:
VC then makes the game's single running pointer) (the BuddyXboxSetup callback: (xbox, count, send, changes, client))
Xbox Live friend changes: each one ("name|type|state|title,") is appended to a list that goes to the server as
'LCKT' (TCKL) with the resource; an 'A' change with state bit 30 is added to the roster as a 'ROST' record, and
the friend's state bits are applied to its record ('ginv' change when an event bit stays set).

## 0x0021F3A0 BuddyClientDropRec

FUNCTION: 0x0021F3A0 _BuddyClientDropRec (j1s 97 -> MATCH: iResult is 0 only when a flag was cleared)
(client, record, reply, its argument, timeout): removes a user from the lists its flags name: request slot 1
('delu'); B -> 'RDEM' then 'RDEL' (ID -1), I -> 'RDEL', 0x800000 -> 'PDEL'. -2 without a record or a roster, or if
the record had none of the flags.

## 0x0021F630 BuddyClientUpdate

FUNCTION: 0x0021F630 _BuddyClientUpdate (k1s 398 -> MATCH: the 'USCH' error arm comes first and drops the search
callback even when there is none to call (`pReply = 0` stands outside its if); that alone gave 8. Earlier notes: ~398 of 959 instructions: frame, calls and block order agree; the game loads the packet kind (ev.iB) into EAX once and reuses it across the if chain until a call, ours compares memory (`cmp [esp+0x14], imm`), and the game hoists the constant 1 into EBP where ours hoists -1 (ESI) and 'auth'; tried the out-of-line helper copies (1040 -> 544), the host ternary (-> 410); best score ~398)
The buddy client's pump (BuddyApiFlush): the host lookup -> ProtoAriesConnect + 'AUTH'; connection / reconnect
timers; presence refresh; the request time-outs; then every queued ProtoAries packet, by kind (ltcg-matching.md
"ea14e"; game-architecture.md "EA online SDK"). Returns the client clock.

## 0x00220460 BuddyClientInviteReply

FUNCTION: 0x00220460 _BuddyClientInviteReply (l2s 16 -> 0: one `return iResult` at the end, reached by the null record with iResult still -3, and the client re-read through volatile behind sprintf; j1s 64 -> 16: the cases in the game's body order 1/4, 0, 2) (answer 0..4; a blocked/unknown answer is -3; the Xbox command follows the answer's mode)

## 0x00220550 BuddyUtf8Decode

UTF-8 sequence at pText (ECX) -> one UCS-2 unit in *pOut (ESI); returns the sequence length (1-3, or the lead-bit count)
FUNCTION: 0x00220550 _BuddyUtf8Decode (k1s 20 -> MATCH: the 2-byte arm reads the lead byte from pText again.
Earlier notes: convention matches (ecx text, esi out); the 2-byte arm's `mov eax, 2` sits before the ands and the zero-extend of c uses dx in the game, ax in ours; tried locals usLo/usHi, iLen set first, c copy for the lead-bit loop (fixed the convention); best score 20)

## 0x002205E0 BuddyUtf8ToAnsi

FUNCTION: 0x002205E0 _BuddyUtf8ToAnsi (j1s 103 -> MATCH: the table walk is an inlined helper)
(dst, dstLen, UTF-8 text, default byte, range table) -> bytes written incl. the NUL

## 0x00220760 BuddyXmapAddr

FUNCTION: 0x00220760 _BuddyXmapAddr (static, register conv: eax = address, esi = scratch copy; returns the address
to use). ea18e: pMap and pRule each read the global (the game keeps pMap in EDI and copies it to ECX), and the
null test is an early return, so EBX is pushed after it (36 -> 21 -> MATCH)

## 0x002209B0 BuddySockClose

FUNCTION: 0x002209B0 _BuddySockClose (ea21e: 6 -> MATCH once the socket lists are file statics) (unlinks the node, shuts the socket down, recycles the node on the free chain)

## 0x00220B90 BuddySockSend

FUNCTION: 0x00220B90 _BuddySockSend (j1s 101 -> MATCH: the parameters pBuf / uLen themselves are changed, no locals)
(sock, data, length, unused, optional destination + its length; protocol 254 UDP gets a 2-byte zero header)

## 0x00220C70 BuddySockRecv

FUNCTION: 0x00220C70 _BuddySockRecv (k4s 24 -> MATCH: each arm has its own copy of the 0x20 tail, which VC merges
after it has placed the pops)
(sock, buffer, size, flags (0x20: report "would block" as 0), optional source address + length)

## 0x00221050 BuddyLookupCreate

FUNCTION: 0x00221050 _BuddyLookupCreate (name or dotted quad, timeout ms -> lookup object; 0 for a negative timeout or a failed start)
ea24e: the failed-start cleanup is the then-arm of `!= 0` with the final `return pLookup;` last: that return shares
the parse's success tail, so the parse failure keeps its own tail with the stores after the pops (13 -> MATCH).

accessor macros of DirtySock's generic `struct sockaddr` (BuddySockaddrT above)
(ea21e: BuddyLocalIp 0x221290 matches only through these: the port's high byte stored explicitly after the memset,
the address bytes written last to first, and the bytes read back as `(unsigned char)sa_data[n]`)

## 0x00221290 BuddyLocalIp

FUNCTION: 0x00221290 _BuddyLocalIp (the console's own IPv4 address, host order, found by localizing 192.168.1.1:79; ea21e: written with DirtySock's sockaddr macros, 22 -> MATCH)

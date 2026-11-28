# ea16a (Sonnet): EA online SDK, the last large unwritten functions

Tools: tuscore.py --cmp per TU: 0 lost everywhere. Progress after: EA SDK 339 / 427 attempted / 433.

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x224CA0 CryptMd5Transform | 2210 | MATCH | 3 | RFC 1321 macros; F/G in the xor-and-xor form `((y^z)&x)^z`, `((x^y)&z)^y`; all 64 steps unrolled by the game's code as in ours (799 insns); words read back to front in a `for (i = 16; i > 0;)` loop whose counter must be unsigned (`ja`); last constant is 0x2AD7D2BB (a typo of mine cost one run) |
| 0x21A8B0 RankQueryRequest | 823 | MATCH | 1 (+ 'snap' constant fix) | `(pQuery, iUnused, iFirst, iLast, apNames, iNames, pfNotify, pUser)`; reply callback RankQueryListDone; the multi-char constant is `'snap'` = 0x736E6170 |
| 0x219F10 RankQueryListDone | 868 | NONMATCHING 48 | 5 | body agrees, 6 missing rows are the status switch: the game compares 'time','iper','strt','ulst' in a tree (je/jg/je/je/jne) with the `-7` default as its own block after the `-8` arm; ours merges ulst/default into the `-7` block. Tried: merged/separate default, `goto notify` default, case 0 inside the switch. `iIndex -= 6` in place (not a second variable) and `pEvent->pData` re-read each call (macro `pRec`) were needed |
| 0x2190E0 ProtoHttpUpdate | 1168 | NONMATCHING 266 | 1 | states 1-4 agree; header parse / body loop differ in register homes and order |
| 0x219570 ProtoHttpRequest | 957 | NONMATCHING 404 | 2 | parse of `[scheme://]host/path`; the game inlines strlen/strcpy/strcat/strcmp as loops and `rep movs`, unrolls the host copy 4x; `char aScheme[0x40] = ""` is the memset form (464 -> 404) |
| 0x221630 ProtoAriesUpdate | 1292 | NONMATCHING 417 | 2 | structure complete (accept / connect / send flush / two-stage receive); game keeps bl=0xFF, cl=0xFE, esi=4/0xC in registers across three inline packet-reset blocks (441 insns vs ours 374) |

## New facts
- RankQueryRequest: record fields CHAN (slot+6), CI/II/VI (keys), SEQN, COLS=1, then FIND (one name, `$` for empty) or BUDDIES (comma list, -9 if it does not fit) or RANGE/START; the pending id is stored in pPending; state 2.
- RankQueryListDone reply record: CHAN, SEQN (must equal slot->iState), RANGE (uSeq), DESC (slot+4, 0x20), CC (uCount), FC (uMax), COLNAMEn/COLDESCn/COLPARAMn/COLWIDTHn (RankColT, 0x84 bytes each). Status written to RankQueryT.iStatus: -7 failure, -8 'time'.
- ProtoHttpT: aHost[0x100] at +4, iSecure +0x104, iReqCount +0x13C (keep-alive header from the second request); header edited (protohttp.h, own track). Request `ProtoHttpRequest(pHttp, pUrl, iMode)` (mode 1 = HEAD) returns -1 bad url, -2 buffer too small.
- ProtoAries state numbers: 1 accepting (SslAccept), 2 connecting (timeout 30000 ticks), 3 ready, 4 pending (a send buffer exists); receive buffer `pRecv` starts as a 13-byte block with a 12-byte header (0xFF x4 / 0xFE x4 or 0xFF x8, size 12); header is stream-decrypted (0x226380), size is a BE u32 at +8 (12..0x8000), packet is checked by EaSecCheck (0x2263B0) and the size state advanced by 0x226430.

## New matching rules
- A `for (i = N; i > 0;)` loop that the game compiles to `dec; test; ja` needs an unsigned counter.
- A statement `x -= 6;` followed by an unsigned bound check keeps one register (`sub edi, 6`); a second variable gives `lea`.

## Merge items
- include/eaonline/protohttp.h: ProtoHttpT aUnk04 -> aHost[0x100] + iSecure, aUnk138 -> iUnk138 + iReqCount; ProtoHttpRequest added. rankquery.h: RankQueryListDone, RankQueryRequest added. No game-side header touched.
- Stand-ins: cryptmd5 (CryptMd5Transform removed), protoaries (ProtoAriesUpdate removed, 10 Ssl/EaSec stand-ins added), protohttp (ProtoHttpUpdate stand-in replaced by Ssl*, strstr, sprintf), rankquery (+5 TagField/LobbyApiOpenList).
- Stale comments in include/eaonline/cryptmd5.h and protoaries.h still say "not done" for 0x224CA0 / 0x221630.

## Proposed symbols.csv rows
0x00219F10,RankQueryListDone,func,cdecl,likely,ea16a,"(api, event, query): reply of the 'snap' request, fills the slot"
0x00219570,ProtoHttpRequest,func,cdecl,likely,ea16a,"(http, url, mode 1=HEAD): parse the url, reuse or reopen the connection, queue the request"
0x00226380,EaSecEncrypt,func,cdecl,likely,ea7a,already present
(0x2190E0 ProtoHttpUpdate, 0x21A8B0 RankQueryRequest, 0x224CA0 and 0x221630 already named; 0x224400 SslUpdate, 0x226430 EaSecFn226430 have no row)
0x00224400,SslUpdate,func,cdecl,likely,ea16a,"(ssl): per-frame update of the ProtoSSL connection"
0x00226430,EaSecFn226430,func,cdecl,likely,ea16a,"(crypt, size): next packet size state after a received packet"

## Tooling notes
- No ctxpack for the EA TUs (still); built the call conventions from convprobe + disassembly by hand.
- Next candidates: the ProtoHttpUpdate / ProtoAriesUpdate diffs are register-home problems (try ebx=2 / ebp=3 constants as named locals, or a hand-inlined reset block); RankQueryListDone needs the switch form (maybe an `if` chain on `iArg` ordered time, iper, strt, ulst).

# ea5b: EA online SDK protoaries, eaonline_221e80, cryptarc4, cryptmd5 (2026-11-28)

Nothing committed. `progress.py eaonline`: EA online SDK 192 matched / 233 attempted / 433 (before this batch ~159 / 189).
Totals for the batch: 31 MATCH of 37 written, 6 NONMATCHING. No ctxpack existed; work used xbedis / convprobe directly.

| va | size | status | note |
|---|---|---|---|
| 0x221320 | 256 | NONMATCHING 1 | ProtoAriesBufReserve, `static` (ref in EBX, need/extra on the stack): one `lea esi,[edi+eax]` operand order |
| 0x221420 | 66 | MATCH | ProtoAriesCreate (malloc 0x2F0, zero, one-time init 0x1D2238 kept at 0x41CFF4) |
| 0x221470 | 63 | MATCH | ProtoAriesDestroy |
| 0x2214B0 | 180 | MATCH | ProtoAriesStatus: if-chain over 4cc selectors 'port' 'addr' 'ladr' 'lprt' 'obuf' 'ibuf' 'stat' 'secu' 'cryp' |
| 0x221570 | 59 | MATCH | ProtoAriesDisconnect (frees SSL ref + send buffer, state 4) |
| 0x2215B0 | 24 | MATCH | ProtoAriesControl (secure flag = sel == 1) |
| 0x2215D0 | 83 | MATCH | ProtoAriesSetCert (0x54-byte blob, copy or clear) |
| 0x221B40 | 288 | MATCH | ProtoAriesSend (5 stack args, builds the packet header, two crypt passes) |
| 0x221C60 | 187 | MATCH | ProtoAriesPeek (after `pRecv == 0 \|\| got != total` merged return; pMsg not cached across) |
| 0x221D20 | 98 | MATCH | ProtoAriesRecv |
| 0x221D90 | 238 | MATCH | ProtoAriesConnect |
| 0x221E80 | 60 | MATCH | EaTableDestroy |
| 0x221EC0 | 85 | MATCH | EaTableGrow (free list links through node +0) |
| 0x221F20 | 83 | NONMATCHING 33 | EaTablePop: EDI/ESI roles swapped, game reloads apBucket inside the skip loop |
| 0x221F80 | 58 | MATCH | EaTableSlot, `static` (key in EDX, table on the stack), hash 0x83*h + (c & 0x5F), signed `% iBuckets` |
| 0x221FC0 | 65 | MATCH | EaStrCmpI (address stored in the table, so not static) |
| 0x222010 / 0x222080 / 0x2220D0 | 109/66/93 | MATCH | EaTableInsert / Find / Remove (string keys) |
| 0x222130 / 0x2221A0 / 0x2221E0 | 110/52/78 | MATCH | EaTableInsertInt / FindInt / RemoveInt (`pFree = node` before `iCount--`) |
| 0x222230 / 0x222240 | 13/99 | MATCH | EaTableIterReset / IterNext |
| 0x2222B0 | 143 | MATCH | EaTableCreate |
| 0x222340 | 70 | NONMATCHING 47 | EaCacheOldest, `static` (cache in ECX); game spills the clock byte to a stack slot |
| 0x222390 / 0x222410 | 126/60 | MATCH | EaCacheCreate / EaCacheDestroy (ref counted singleton 0x41CFF8/0x41CFFC) |
| 0x222710 | 211 | NONMATCHING 94 | EaCacheTouch: block layout (found block between pick and fill) |
| 0x2227F0 | 46 | MATCH | EaCacheStart (two stores, tail jmp 0x2268A0) |
| 0x222820 | 249 | MATCH | CryptArc4Init (recursive one-time self test on the state at 0x41D000, "hello world") |
| 0x222920 | 146 | MATCH | CryptArc4Apply |
| 0x2229C0 | 276 | NONMATCHING 71 | CryptArc4Text (printable text from the keystream, "ru paranoid?") |
| 0x222E60 | 65 | MATCH | CryptStrCmpI (signed-char index into a map at 0x370A78) |
| 0x225550 | 39 | MATCH | CryptMd5Init |
| 0x225580 | 85 | MATCH | CryptMd5Update (`pSrc` copy of the pointer; `uCount++` after `pSrc++`) |
| 0x2255E0 | 220 | NONMATCHING 46 | CryptMd5Final (hex string for len >= 33, raw bytes otherwise) |

Not done (as told): 0x221630 (1292), 0x222450 (704), 0x222AE0 (886), 0x224CA0 (2210).
The hash table is not part of "protoaries"/"allocators"; it is the SDK's string/int hash table + a refcounted address cache.
0x222AE0 may be the qsort with context that lobbylist.cpp mentions.

## ProtoAries wire format (include/eaonline/protoaries.h, game-architecture.md "EA online SDK" should get this)

Packet = `u32 BE kind` (4cc) | `u32 BE type` | `u32 BE total size (header included, passed through 0x226460)` | payload.
Send (0x221B40) appends packets to the ref's buffer (+0x70/+0x64/+0x68/+0x6C) after `ProtoAriesUpdate` (0x221630) and runs two cipher
passes (0x226480, 0x2264E0) over the packet at ref+0xE4. The first message after Connect is '?tic' (a 0x34-byte ticket built from the
0x54-byte certificate blob by 0x2262F0; key at ref+0xE4 via 0x226330); a '@tic' message clears the certificate flag. The receive
side holds one packet at +0x7C (+0x74 total, +0x78 received); Peek gives kind/type/payload pointer (payload NUL-terminated in place),
Recv copies and frees. Status selectors are 4cc: port/addr (network order, ntohs/ntohl), ladr/lprt, obuf/ibuf, stat, secu, cryp.

## New matching rules

- A byte-sized temporary declared `unsigned char` produces the game's `xor r,r; mov r8,[mem]` (and `mov r8` + `movzx` for the next use);
  `unsigned int` temporaries give `movzx` (0x222920 15 -> 0, 0x222820 11 -> 0).
- RC4/CRC style index `table[(crc & 0xFF) ^ byte]` with both parts < 256 compiles without the outer `& 0xFF` and loads `crc & 0xFF` first.
- A pointer into an array (`pA = &s[i]`) kept next to the index gives the game's `lea edi,[ecx+esi]` addressing (0x222920).
- ea4b's rule holds in both directions: `if (pRecv == 0 || got != total) return -1;` after a call puts the shared return at the end (0x221C60).
- Reading a member once into a local (`pMsg`) and then again as `pAries->pRecv + 12` made the second a fresh load as in the game (0x221C60 21 -> 0).
- Declaring a copy of the pointer parameter (`pSrc = pData`) before an inlined strlen loop gives the game's two registers (0x225580).
- A `static` function with the table on the stack and the key in EDX is just `static f(table, key)` (0x221F80); `static` taking the struct in ECX needs only a body that uses ECX freely (0x222340, not yet matching).

## Merge items

- include/eaonline/lobbyapi.h/.cpp (ea5b worker did not edit): lobbyapi.cpp declares the 0x221xxx-0x222xxx helpers as EaQueueCreate/Next/Destroy (0x2222B0/0x221F20/0x221E80),
  EaFn222410 (0x222410) and EaFn221470 (0x221470); this batch's names are EaTableCreate/EaTablePop/EaTableDestroy, EaCacheDestroy, ProtoAriesDestroy
  (declared in include/eaonline/eaonline_221e80.h and protoaries.h); buddyclient.cpp's EaTable* are the same functions (EaTableInsert/Find/Remove).
  `LobbyApiT::pIdle` is an EaCacheT* (0x222390 made it, 0x222410 releases it), `pProto` a ProtoAriesT*.
- New headers: include/eaonline/{protoaries,eaonline_221e80,cryptarc4,cryptmd5}.h; new harness files harness/eaonline/{protoaries,eaonline_221e80,cryptarc4,cryptmd5}.{drv,standins.nogl}.cpp.
- Data needed in the final link (not done, harness masks it): g_aEaCharMap 0x370558 and g_aCharMapSigned 0x370A78 (256-byte maps), g_auArc4Crc 0x370658 (CRC-32 table),
  g_pcMd5Hex 0x3C5ECC (pointer to "0123456789abcdef"); gentables.py could emit them.
- config/tu_split_eaonline.csv: ea15 name could be "ProtoAries (lobby/buddy packet transport)", ea16 "hash table + address cache (not allocators)", ea19 "MD5".

## Proposed symbols.csv rows

0x00221320,ProtoAriesBufReserve,func,custom,likely,ea5b,"static; ebx = ref; stack need, extra; compacts sent packets, grows the send buffer"
0x00221420,ProtoAriesCreate,func,cdecl,likely,ea5b,"malloc 0x2F0 zeroed ProtoAriesT"
0x00221470,ProtoAriesDestroy,func,cdecl,likely,ea5b,"frees ssl ref, recv packet, send buffer, ref"
0x002214B0,ProtoAriesStatus,func,cdecl,likely,ea5b,"(ref, 4cc): port addr ladr lprt obuf ibuf stat secu cryp"
0x00221570,ProtoAriesDisconnect,func,cdecl,likely,ea5b,"drops ssl + send buffer, state 4"
0x002215B0,ProtoAriesControl,func,cdecl,likely,ea5b,"(ref, sel): secure flag = sel == 1"
0x002215D0,ProtoAriesSetCert,func,cdecl,likely,ea5b,"(ref, blob, 0x54)"
0x00221B40,ProtoAriesSend,func,cdecl,likely,ea5b,"(ref, kind, type, data, size or -1 = strlen+1): 12-byte BE header packet"
0x00221C60,ProtoAriesPeek,func,cdecl,likely,ea5b,"(ref, *kind, *type, **data): payload size or -1"
0x00221D20,ProtoAriesRecv,func,cdecl,likely,ea5b,"(ref, *kind, *type, buf, size): copy payload out, drop the packet"
0x00221D90,ProtoAriesConnect,func,cdecl,likely,ea5b,"(ref, name, addr, port): sockaddr at +4, '?tic' ticket when a certificate is set"
0x00221EC0,EaTableGrow,func,cdecl,likely,ea5b,"(table, n): n+1 node block onto the free list"
0x00221F80,EaTableSlot,func,custom,likely,ea5b,"static; edx = key string, table on the stack"
0x00221FC0,EaStrCmpI,func,cdecl,likely,ea5b,"case-insensitive compare via map 0x370558; stored at table +0x20"
0x00222130,EaTableInsertInt,func,cdecl,likely,ea5b,"(table, int key, value)"
0x002221A0,EaTableFindInt,func,cdecl,likely,ea5b,"(table, int key)"
0x002221E0,EaTableRemoveInt,func,cdecl,likely,ea5b,"(table, int key)"
0x00222230,EaTableIterReset,func,cdecl,likely,ea5b,""
0x00222240,EaTableIterNext,func,cdecl,likely,ea5b,"(table, *key)"
0x00222340,EaCacheOldest,func,custom,likely,ea5b,"static; ecx = cache; index of the oldest stamp"
0x00222390,EaCacheCreate,func,cdecl,likely,ea5b,"ref counted singleton at 0x41CFF8"
0x00222410,EaCacheDestroy,func,cdecl,likely,ea5b,"drops a reference"
0x00222710,EaCacheTouch,func,cdecl,likely,ea5b,"(cache, 20-byte key, a0, a1)"
0x002227F0,EaCacheStart,func,cdecl,likely,ea5b,"(cache, arg, a14, a18): tail call 0x2268A0"
0x00222820,CryptArc4Init,func,cdecl,likely,ea5b,"(state, key, len or -1, iter; iter < 0 = mix without reset); CRC-32 table 0x370658"
0x00222920,CryptArc4Apply,func,cdecl,likely,ea5b,"(state, data, len): xor keystream"
0x002229C0,CryptArc4Text,func,cdecl,likely,ea5b,"(out, len, seedtext, key, keylen, iter): printable characters"
0x00222E60,CryptStrCmpI,func,cdecl,likely,ea5b,"signed-char map 0x370A78"
0x00225550,CryptMd5Init,func,cdecl,likely,ea5b,""
0x00225580,CryptMd5Update,func,cdecl,likely,ea5b,"(ctx, data, len or -1)"
0x002255E0,CryptMd5Final,func,cdecl,likely,ea5b,"(ctx, out, len): >= 33 = 32 hex digits + NUL"

## Context pack gaps

- No ctxpack for ea5b; names for callees at 0x226xxx / 0x1B9050 / 0x1B9070 / 0x24419D (CRT malloc) / 0x2440A5 (free) are not in symbols.csv.
- The task's "ea-w27..w33" numbering does not match waves.py (protoaries = ea-w15, 221e80 = w16/w17, cryptarc4 = w18, cryptmd5 = w21).
- Standins must define CRT `malloc`/`free`/`strncpy` themselves (unresolved otherwise); extern "C" const arrays need an explicit `extern` declaration before the definition.

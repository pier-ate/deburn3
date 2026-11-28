# ea9a: EA online SDK, tagfield / xluserxbox / dirtynetxbox / netconnxbox leftovers (2026-11-28)

Files touched: src/eaonline/{tagfield,xluserxbox,dirtynetxbox,netconnxbox}.cpp, include/eaonline/{tagfield,xluserxbox,dirtynetxbox}.h
(declarations added only), harness/eaonline/{tagfield,xluserxbox,dirtynetxbox,netconnxbox}.{drv,standins.nogl}.cpp.
tuscore --cmp per TU: 0 lost. Not attempted (budget): tagfield 0x213280 (TagFieldSetRaw, still a stand-in), 0x213ab0, 0x213b70, 0x2141d0,
0x213970, 0x213770, 0x213ec0, 0x214040, 0x2142b0; dirtynetxbox 0x214840, 0x214910; netconnxbox 0x2152a0, 0x2157e0, 0x2153b0.

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x2138E0 | 29 insns | MATCH | 1 | TagFieldSetToken: TAGFIELD_NAME macro + `while (iToken != 0) { if (iToken > 0x20ffffff) *pOut++ = (char)(iToken >> 24); iToken <<= 8; }` |
| 0x213D00 | 47 insns | MATCH | 2 | TagFieldSetText(pRecord, len, pName, pSrcRecord): Find in the 4th argument (the record), back up with `for (p = pData; p != pRec && p[-1] > ' '; --p)`, TagFieldSetRaw |
| 0x213D40 | 47 insns | NONMATCHING 19 | 2 | TagFieldSetMulti (new name): game loads iLength (ebp) before the loop, ends with `cmp byte [esi],0`; ours loads ebp inside the loop and ends `mov al,[esi]; test al,al` |
| 0x210CC0 | 59 insns | MATCH | 3 | XlUserLaunch(pRef, pArg): LAUNCH_DATA record (0xC00 bytes, memset), `if (uTag != '-upd') {..} else XOnline(4)` (the != form puts the else block last); calls XNetCleanup / XLaunchNewImageA(0x1CFF88, stdcall 8) / XONLINE 0x31AAD1 |
| 0x210D80 | 30 insns | NONMATCHING 29 | 2 | XlUserGetName(pOut, uSize): the game keeps a zero in ESI (xor esi,esi before the call, `mov eax,esi`), ours folds it |
| 0x2147A0 | 40 insns | NONMATCHING 45 | 3 | SocketLookupNew: ours holds a zero in EBP; the game stores auZero[0] right after the memset and has a dead `xor edx,edx` |
| 0x214A30 | 54 insns | NONMATCHING 73 | 2 | SocketTextToAddr: game addresses `[esi+ebp+4]` (i in ESI), ours strength-reduces to a pointer |
| 0x214AB0 | 142 insns | NONMATCHING 136 | 2 | SocketAddrToText: game divides with `mov ecx,100; cdq; idiv ecx` (remainder reused), ours multiplies by the reciprocal; `#pragma optimize("s")` = 198 |
| 0x214D40 | 40 insns | MATCH (scratch caller) | 2 | NetConnFlagTag(uFlags EAX, pRef stack): needs the multi-character constants right-to-left, see rules |
| 0x214DB0 | 26 insns | MATCH (scratch caller) | 1 | NetConnTitleId(pText ESI): "dev"/"prod" via _stricmp 0x244C51, else strtoul(,0,16) |
| 0x214E00 | 39 insns | MATCH (scratch caller) | 2 | NetConnXblQuery(pRef ESI) |
| 0x214E80 | 35 insns | MATCH (scratch caller) | 2 | NetConnXblStatus(pRef ESI): `goto signedIn` placed the copy block before the tail return |
| 0x214EF0 | 69 insns | NONMATCHING ~18 (scratch caller) | 2 | NetConnXblTag(pRef EAX): the game keeps the first `return '-svc'`, ours the last (+4 bytes) |

The five netconnxbox helpers are `static`, and their only callers (NetConnIdleProcDirty 0x214FC0 and NetConnConnect 0x2153B0) are not
decompiled, so the real TU harness says `symbol not found`. I verified them with a scratch caller: build/ea9a/ncprobe.nogl.cpp (copy of
the TU + two probe functions) with build/ea9a/ncprobe.drv.cpp, `python tools/harness.py build/ea9a/ncprobe.nogl.cpp build/ea9a/ncprobe.drv.cpp
harness/eaonline/netconnxbox.standins.nogl.cpp --show` (a `*.nogl.cpp` name outside src/ compiles without /GL). Once 0x214FC0 / 0x2153B0 are in
the TU they become reachable; the conventions seen (FlagTag: flags EAX + pRef stack; TitleId, XblQuery, XblStatus: ESI; XblTag: EAX) agree with
the game's callers.

## New facts and rules

- VC multi-character constants put the FIRST character in the HIGH byte ('-svc' == 0x2d737663). Decode a tag by printing the dword big-endian; I mis-transposed
  five of them ('-trb', '-lst', '-bsy', 'xmap', 'xdns').
- `"??-?"` as a character constant is a trigraph (`??-` = `~`) and silently changes the value: write the hex.
- A static helper whose only callers are not decompiled cannot be harnessed; use a `*.nogl.cpp` scratch copy under build/ with a probe caller and a scratch driver.
- `if (x != K) { big block } else { tail }` puts the tail block last (the game's 0x210CC0 layout); `if (x == K) {tail} else ...` puts it first.
- Placing a shared block before another with `goto label` into an `if` body (NetConnXblStatus) is how the game's copy-before-tail layout came out.
- `memset(&launch, 0, 0xC00)` -> `rep stosd` with `and esp,-8` frame (the XLaunchNewImage LAUNCH_DATA record), no special alignment needed.
- Names: 0x1CFF88 is XLaunchNewImageA (XAPI, direct stdcall call, not an import); 0x31AAD1 / 0x31ABF3 / 0x31AAC6 / 0x31AABB / 0x31AA80 / 0x31AAB0 are XONLINE;
  0x244C51 = _stricmp, 0x246111 = strtoul, 0x243880 = memcpy (called out of line with a variable size), 0x220F90 = a NetConn control call (cdecl, 4 args).

## Merge items / header changes (additions only)

- include/eaonline/tagfield.h: added TagFieldSetToken 0x2138E0, TagFieldSetMulti 0x213D40. TagFieldSetText 0x213D00's real meaning is "copy field pName of the record in the
  4th argument": the existing header names the last parameter pValue (types equal), callers in lobbysession / lobbytracker should be re-read.
- include/eaonline/xluserxbox.h: XlUserLaunch 0x210CC0 (the game's `SessionHelper_210CC0(int seq, int arg)` in src/frontend/online/C_vt_003ABE34.cpp and its driver; the first
  argument is an XlUserRefT * or 0, the second a `const unsigned *`), XlUserGetName 0x210D80.
- include/eaonline/dirtynetxbox.h: SocketLookupNew, SocketTextToAddr (now returns int), SocketAddrToText (now returns char *).
- harness/eaonline/dirtynetxbox.standins.nogl.cpp no longer stands in SocketAddrToText / SocketTextToAddr (the real bodies are in the TU).
- netconnxbox.cpp: NetConnRefT `aUnk078C[0x18]` became `int aStat[6]`.

## Proposed symbols.csv rows (not applied)

0x00213D00,TagFieldSetText,func,cdecl,likely,ea9a,copies one field (name=value) of a record into another record via TagFieldSetRaw
0x00213D40,TagFieldSetMulti,func,cdecl,likely,ea9a,adds every name=value field of a string via TagFieldSetRaw; returns the count
0x002138E0,TagFieldSetToken,func,cdecl,likely,ea9a,field = up to four characters of a big-endian packed token
0x00210CC0,XlUserLaunch,func,cdecl,likely,ea9a,XLaunchNewImage with a reason code (6/7/8) by NetConn tag; '-upd' calls XONLINE 0x31AAD1(4)
0x00210D80,XlUserGetName,func,cdecl,likely,ea9a,signed-in user's gamertag via XONLINE 0x31ABF3 + memcpy
0x002147A0,SocketLookupNew,func,cdecl,likely,ea9a,allocates the 0xC4-byte lookup object
0x00214A30,SocketTextToAddr,func,cdecl,likely,ea9a,"a.b.c.d" to four bytes; -1 when malformed
0x00214AB0,SocketAddrToText,func,cdecl,likely,ea9a,four bytes to "a.b.c.d"; returns pText
0x00214D40,NetConnFlagTag,func,register,likely,ea9a,static; link flags (EAX) + pRef (stack) to a connection tag
0x00214DB0,NetConnTitleId,func,register,likely,ea9a,static; ESI = text; "dev"/"prod"/hex
0x00214E00,NetConnXblQuery,func,register,likely,ea9a,static; ESI = pRef; XONLINE 0x31AAC6 then two NetConnControl calls
0x00214E80,NetConnXblStatus,func,register,likely,ea9a,static; ESI = pRef; sign-in state tag
0x00214EF0,NetConnXblTag,func,register,likely,ea9a,static; EAX = pRef; link/sign-in tag chain

## Context pack / tooling gaps

- No ctxpack existed for ea9a; I disassembled with tools/xbedis.py and read callers with --callers.
- harness.py reports unreachable statics as `symbol not found` without saying why; a note "static function with no referenced caller" would save the hunt.
- `// FUNCTION:` names such as `_SocketHtonl (NONMATCHING ...)` in dirtynetxbox.cpp make harness print `?SocketHtonl@@: symbol not found` (pre-existing: that function is not found in the harness DLL).

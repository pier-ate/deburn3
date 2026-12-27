# Matching notes: src/eaonline/protossl.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: ProtoSSL (ea7b), the SSL client: random byte source, hash wrappers, certificates, handshake and
the socket object (.text 0x222EB0-0x224CA0, config/tu_split_eaonline.csv). Non-/GL C compiled as C++ with C
linkage (tools/srcsets.py).

---- the module's tables, in the game's order (p4x: a native object keeps the source order) ----

(p4x) 0x41D110: 64 bytes in front of the pool that nothing in the game reads: public data nobody uses, name and type
unknown (this object's or the one before it, eaonline_222e60.cpp)

## 0x00222EB0 EaRandomBytes

FUNCTION: 0x00222EB0 EaRandomBytes
mixes the pool, then (pData != 0) keys pState from it and fills pData with the cipher's output.
Parameter order from the game (ea16e): Init(arg3, ..), Apply(arg3, arg1, arg2), the test is on arg1; the caller
0x2247CC passes (pRec->aMaster, n, state), SslReset (0, 0, &aStream). ea20e: the loop adds into the global
itself (VC keeps it in ECX); a uSum local moved the ESI/EDI pushes (29 -> MATCH)

## 0x00223070 SslRecBuild

FUNCTION: 0x00223070 SslRecBuild
builds one outgoing record in pRec->aOut: header, (MAC at aOut+4 when a cipher is set), payload, block padding.
ea19e: the if / else + iResult gives the game's stack params; ea20e: the header size is set in iEnd (EBX) and
copied to iHdr before the memcpy (the game's `lea eax,[ebx+ebp]` saved for the MAC), which moves pSsl to EAX;
iBody = iEnd - 4 before the second cipher test (229 -> 162 -> MATCH)

## 0x00223240 SslRecParse

FUNCTION: 0x00223240 SslRecParse (k1s 41 -> MATCH: `pData += (*pData > 0x7F) ? 2 : 3` through pData itself, the length as
iRdEnd - (pData - aIn), `iLen - 16` written at each use. Earlier notes: register allocation and the order of the iRdEnd load / push ebp, edi; the game computes aIn first (lea edi) then adds the 2 / 3 header (sbb idiom); tried: if/else, 3 - (a > 0x7F), ternary; best score 41)
checks and decrypts the record in pRec->aIn; returns its payload (0 on a bad MAC)

## 0x002234B0 SslOidFind

FUNCTION: 0x002234B0 SslOidFind (k1s 18 -> MATCH: the id in a result variable, `break`, one return.
Earlier notes: register allocation: game ebx = index / ebp = iLen / edx = entry, ours ebx = iLen / edx = index / eax = entry; tried: declaration order of i / pOid; ea16e: direct g_aSslOid[i] indexing in do / for / `++i` forms (18-36), a 300-s permuter run (18); ea22e: the table as a TU `static const` folds a top-tested for loop's first test (18 instead of 36) but moves no register, unsigned i, one `&&` test, break + `return tbl[i].iId` (43); best score 18)

## 0x00224400 SslUpdate

FUNCTION: 0x00224400 SslUpdate (k4s 4 -> MATCH: the SERVER-HELLO lengths are one struct, see Hello; three ints: two slots exchanged. The message buffer shares one object with the RSA state, see Work)
one step of the connection: pumps the pending record out and the next record in, then advances the state:
1 lookup, 2 connect, 3 wait for the socket, then the SSL2 handshake: 10 CLIENT-HELLO, 11 SERVER-HELLO,
12 CLIENT-MASTER-KEY, 13 SERVER-VERIFY, 14 CLIENT-FINISHED, 15 SERVER-FINISHED, 16 open (0x14 = plain socket)

## 0x00224AC0 SslSend

FUNCTION: 0x00224AC0 SslSend
ea19e: the build result goes through iResult, which keeps it in EAX and pRec hoisted in EBP (77 -> 1); ea20e: MATCH
once SslRecBuild 0x223070 takes pSsl in EAX
secure: builds a record, then sends it later; plain: straight to the socket. Returns the byte count or -1

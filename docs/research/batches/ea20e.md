# ea20e (Opus escalation): EA SDK protossl, cryptrsa, cryptarc4, eaonline_221e80, tagfield (2026-11-29)

Baselines for all eight assigned TUs: build/ea20e/<tu>.base.json. `tuscore.py --cmp`: protossl 3 gained (13/16),
cryptrsa 2 gained (14/16), cryptarc4 1 gained (4/5), eaonline_221e80 2 gained (18/20); tagfield, eaonline_21c5c0,
eaonline_21c3e0 and dirtynetxbox unchanged (no edits kept); 0 lost anywhere.

| va | size | result | attempts | note |
|---|---|---|---|---|
| 0x223070 SslRecBuild | 0x1C3 | MATCH (162) | 4 | header size in iEnd (EBX), `iHdr = iEnd` before the memcpy (pSsl ECX -> EAX, 162 -> 18), `iBody = iEnd - 4` before the second cipher test (-> 0) |
| 0x224AC0 SslSend | | MATCH (1) | 0 | follows from SslRecBuild's convention |
| 0x224400 SslUpdate | 0x6C0 | NONMATCHING 4 (7) | 10 variants | only the iCertLen / iConnIdLen slots |
| 0x222EB0 EaRandomBytes | 0x83 | MATCH (29) | 7 | `g_aEaSeed[3] += (&i)[i]` in the loop, no uSum local |
| 0x223240 SslRecParse | | NONMATCHING 41 | 31 variants + permuter 300 s | the inline two-return helper is the only sbb form (51); permuter 36 only with dead code (not landed) |
| 0x2234B0 SslOidFind | | NONMATCHING 18 | 6 | insensitive to index / pointer / loop forms |
| 0x226970 EaArc4Init | | MATCH (38) | 1 | `unsigned int i` |
| 0x226AD0 EaArc4Apply | | MATCH (67) | 5 | `aState[(ucA + ucB) & 0xFF]` |
| 0x226E70 EaSha1Final | | NONMATCHING 24 | permuter 240 s | no gain |
| 0x2229C0 CryptArc4Text | 0x114 | MATCH (71) | 8 | returns int 0; stream byte drawn into ucChar; `if ((ucChar = *pSeed++) == 0)` |
| 0x221F20 EaTablePop | 0x53 | MATCH (33) | 6 | skip loop through `int *pPop = &pTable->iPop` |
| 0x222340 EaCacheOldest | | MATCH (47) | 9 | bound local, `(clock - stamp) & 0xFF`, `unsigned int i = 0` |
| 0x2141D0 TagFieldGetHex | | NONMATCHING 42 | 4 | exit-tail sharing; single-exit forms 42-92 |
| 0x213770 TagFieldSetAddress | | NONMATCHING 73 | 12 | chained shifts 84, inline digit helper 132-141 |
| 0x21C440 NetMd5Digest | | NONMATCHING 11 | 3 | param-as-cursor gets the entry but coalesces pCur (29) |
| tagfield GetString / GetTime / GetListItem / GetStruct / SetRaw, EaNetPoll, dirtynetxbox (SocketLookupPoll looked at), EaCacheTouch / Update, Sha1Block, EaSortCtx | | not attempted | 0 | budget |

Counts: 8 new MATCH, 1 improved (SslUpdate 7 -> 4), 0 lost; 15 functions attempted.

## Rules

ltcg-matching.md "ea20e: one stepped variable plus a copy; unsigned indices; masked int sums; a member stored
through a pointer" (one line in docs/RULES.md):
- A register that holds one value then another is ONE variable stepped in place plus a copy taken before
  (SslRecBuild; also fixed its static's register parameter, which ea19e attributed to the entry block).
- `jb` / `xor edx,edx; div` on an index = unsigned loop variable; `add; and 0xff` = int sum masked, not a byte cast.
- A loop that reloads a field every pass while the rest caches it stores through a pointer to a member.
- A global accumulated in a loop: `g += x` in the loop (a local moves the lazy callee-saved pushes).
- A byte local stored after every write is address-taken (a keystream call writes into it).
- `if ((c = *p++) == 0)` keeps the else arm inline.

## Header / merge items

- include/eaonline/cryptarc4.h: `CryptArc4Text` returns `int` (0). src/eaonline/lobbyapi.cpp (ea18e's file, not
  edited) declares it locally as `void ...`; harmless (C linkage, result unused), switch to the header when convenient.
- No symbols.csv changes (all functions already named).

## Not landed

- SslRecParse permuter best (36) needs `pRec->iRdEnd++; pRec->iRdEnd--;` (dead code).
- EaTablePop's volatile probe (2) was a diagnostic only; the landed form has no volatile.

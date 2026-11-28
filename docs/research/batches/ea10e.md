# ea10e: EA online SDK near misses and merge items (2026-11-28)

Escalation batch. Nothing committed. `tools/tuscore.py --cmp` against build/ea10e/<tu>.base.json on every touched TU:
cryptrsa 3 -> 12 / 16 (9 gained), protoaries 10 -> 11 / 11, eaonline_226500 7 -> 8 / 10, tagfield 11 -> 12 / 18,
lobbyapi 27 / 30 (LobbyApiUpdate 10 -> 1), lobbysession 10 / 11, lobbytracker 8 / 10, rankquery 7 / 13 (unchanged
after the header switch). 12 gained, 0 lost. buddyapi / buddyclient not touched (ea10a).

## Results

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x221320 | 0x100 | MATCH (was 1) | 12 variants | ProtoAriesBufReserve: `memcpy(pAries->pBuf, pAries->pBuf + iOff, ..)`, the member re-read instead of the pBuf local -> `lea esi,[edi+eax]` |
| 0x217360 | 2199 insns | NONMATCHING 1 (was 10) | 35 variants | LobbyApiUpdate: '+rnk' fixed with one flat `&&` chain; the '+rom' strcpy row `[edi+ecx]` vs `[ecx+edi]` is open (list of what was tried in the annotation) |
| 0x226B40 | 0x46 | MATCH (was 2) | 1 | Sha1Extract: static parameter order (ctx, out, len) |
| 0x226DB0 | - | MATCH (was 6) | 1 | EaSha1Update: Sha1Block is (ctx, block) |
| 0x226E70 | 0xCF | NONMATCHING 24 (was 57) | 22 variants | EaSha1Final: helper orders + `ucFill = 0x80` before the add; open: both memsets keep uN in EDX (game EAX) |
| 0x226F40 | 0x44 | MATCH (was 58) | 24 orders x 2 bodies | BnAdd: `static __inline`, (out, n, a, b), `*--p` loop, uAcc cleared after the pointer set-up |
| 0x226F90 | 34 insns | MATCH (was 53) | 24 orders | BnSub: (out, n, a, b); only 3 of 24 orders match |
| 0x226FE0 | 0x171 | MATCH (was 175) | 14 variants | BnModMul: BnAdd(cur, n, cur, cur) inlined; word index `(iDigits * 16 - iBit - 1) / 16`; `(unsigned short)` mask; pCur / pAlt set before `memset(pCur, ..)`; final `memcpy(pOut, pCur, ..)` (the old source copied aBuf1: a behaviour bug whenever the buffers ended swapped) |
| 0x227160 | - | MATCH (was 23) | 1 | BnFromBytes: (out, digits, bytes, src) |
| 0x2271F0 | 350 insns | MATCH (was 29) | 2 | EaRsaModExp: (expLen, out, mod, base, modLen, exp) + a `pDst = pOut` local for the output loop |
| 0x227600 | 54 insns | MATCH (was 16) | 1 | EaRsaPad: index `i = iModLen - iLen`, `aBlock[i - 1] = 0; memcpy(&aBlock[i], ..)` |
| 0x2276C0 | 0x29 | MATCH (was 6) | 1 | EaRsaPublic: follows EaRsaModExp's order |
| 0x226500 | 67 insns | MATCH (was 6) | 7 variants | EaDnsAdd: `for (pp = &pList->pFirst; *pp != 0; pp = &(*pp)->pNext) {}` + `*pp = pNode` |
| 0x214710 | 54 insns | MATCH (was 8) | 2 | TagFieldGetDate: TagFieldGmTime is (pTm, uTime) |
| 0x2134B0 | 84 insns | NONMATCHING 2 | 8 variants | TagFieldFind: the two movzx indices stay swapped (locals for the two table bytes, for-clause orders, declaration order, unsigned char pointers: no change) |
| 0x219020 | 0x89 | NONMATCHING 9 | 6 variants | ProtoHttpCreate: pSsl / pBuf in EBX / EBP swapped; one `&&`, inverted `||`, store order (13), a size local: no change |
| 0x216D50 | 0x55 | not-attempted | 0 | LobbyApiOnce 9 (EDI popped right after the memset) |
| 0x219EB0 | | not-attempted | 0 | RankQueryNotify 8 (ECX / EDX swap of a zero and a loaded field) |
| 0x2258E0 | | not-attempted | 0 | BuddyXboxClose 18 |
| 0x210BB0, 0x2109B0, 0x2109F0 | | not-attempted | 0 | xluserxbox 7 / 8 / 8 |

Still open in cryptrsa: EaArc4Init 38, EaArc4Apply 67, Sha1Block 249, EaSha1Final 24.

## Rules

Written up in docs/research/ltcg-matching.md "ea10e: a non-/GL static's parameter order picks its registers;
base/index order; flat && chains" (+ one line in docs/RULES.md):

1. A static's parameter ORDER decides which parameter gets which register and which stays on the stack. Read the order
   off a game call site (right-to-left evaluation: the last set-up before the call is the first parameter); with a
   single push, sweep the orders. This one rule gave 7 of the 12 matches, and it applies to every EA static whose note
   says "registers swapped" or "argument set-up order".
2. `[base+index]` order follows operand identity: re-read the member (`pAries->pBuf + iOff`) instead of the local.
3. A flat `&&` chain keeps a push in its arm where nested ifs let /O2 hoist it.
4. `static __inline` under /Ob1: inlined at one site, called at another (BnModMul / BnAdd).
5. Smaller: `*--p` loops, accumulator cleared after the pointer set-up, `N - 1 - i` written out, `(unsigned short)`
   mask for `test word [m],r`, empty-body `for` tail walk, a local copy of a `*p++` parameter.

Leads for the next batch (rule 1, not tried): BuddyXboxClose 0x2258E0 (EBP / EBX swap), RankQueryNotify 0x219EB0,
EaArc4* and Sha1Block (`ctx in edi from the entry`), xluserxbox 0x2109B0 / 0x2109F0, every "(scratch caller)" static
of netconnxbox.

## Tool

build/ea10e/var.py `<tu> <va> <variants.py>`: each variant (a list of text replacements) is applied to a scratch
`*.nogl.cpp` copy of src/eaonline/<tu>.cpp under build/ea10e/v_<tu>/ and built with the TU's driver and stand-ins in
parallel (JOBS=12: 24 parameter orders in 40 s). Worth moving to tools/ as the EA counterpart of variants.py.

## Merge items

- ea10e-1 (done): lobbysession.cpp, lobbytracker.cpp and rankquery.cpp include eaonline/lobbyapi.h and no longer
  declare LobbyApi* themselves; their untyped `void *pApi` members are cast at the call sites, callbacks cast to
  LobbyApiCallbackT. rankquery's LobbyApiCancelRequest is now LobbyApiCancel 0x217010 `(api, (int)pPending)`: the
  stand-in in harness/eaonline/rankquery.standins.nogl.cpp was renamed with it. rankquery.cpp also drops its own
  LobbyListGet prototype (lobbylist.h has it). Still to do by the header owners: type LobbySessionT::pApi,
  LobbyTrackerT::pApi, RankQueryT::pApi as `LobbyApiT *` and RankQueryT::pPending as an int id.
- ea10e-2 (done): config/symbols.csv +33 rows (ea8e's 24 without TagFieldMerge, ea9a's 9 new addresses) through
  tools/symedit.py; notes corrected for 0x217360 (the pump), 0x226330 / 0x226380 / 0x2264E0 (EaArc4*), 0x213D00.
- ea10e-3 (open): three ea9a rows already exist under game-side names and were left alone: 0x210CC0
  SessionHelper_210CC0 (EA: XlUserLaunch), 0x210D80 XlUserGetLanguage (EA: XlUserGetName), 0x2147A0 Crt_2147A0 (EA:
  SocketLookupNew). They need an ea6c-style rename across include/cg1 and the game callers.
- ea10e-4 (open): 0x213D40 is TagFieldSetMulti in tagfield.cpp / symbols.csv, but lobbyapi.cpp still declares it
  locally as TagFieldMerge (ea8e-3): one name.
- ea10e-5: cryptrsa's statics changed signature (Sha1Extract, Sha1Block, BnAdd, BnSub, BnFromBytes, EaRsaModExp);
  all are TU-local, no header involved.

## Proposed symbols.csv rows

None beyond the 33 applied.

# ea22e (Opus escalation): EA SDK protossl, eaonline_21c3e0, dirtynetxbox, eaonline_221e80, eaonline_21c5c0, tagfield (2026-11-29)

Baselines: build/ea22e/<tu>.base.json (protossl, eaonline_21c3e0, cryptrsa, cryptarc4, eaonline_221e80,
eaonline_21c5c0, dirtynetxbox, tagfield, lobbyapi). Variant files and generators: build/ea22e/*.py, *_vars.txt.

`tuscore.py --cmp` at the end: dirtynetxbox 1 gained (7/10), eaonline_221e80 1 gained (19/20), eaonline_21c3e0 1
better (5/6), tagfield 2 better (21/28); protossl 13/16, cryptrsa 14/16, cryptarc4 4/5, eaonline_21c5c0 8/9,
lobbyapi 30/30 unchanged; 0 lost anywhere.

| va | size | result | attempts | note |
|---|---|---|---|---|
| 0x214910 SocketLookupPoll | 0x11B | MATCH (10) | 9 variants | XNKID is the XDK's `{ unsigned char ab[8]; }`; its 8-byte struct copy gives the direct first store and the `[edi+4]` second store (`memcpy(&out, &in, 8)` also matches) |
| 0x222710 EaCacheTouch | 0xD3 | MATCH (94) | 6 variants | `if (iFound != -1) { found } else { add }`; an inline find helper matches only with the same swap |
| 0x21C440 NetMd5Digest | 0x100 | NONMATCHING 9 (11) | 15 variants + permuter 300 s | `if (uStart == 0) break; if (uEnd == 0) break;` (the game's `je` goes past the loop test); the ESI/EBP swap of pText and its copy is left |
| 0x214040 TagFieldGetString | 0x18C | NONMATCHING 88 (123) | 9 getter forms + permuter 300 s | out-parameter quote getter `p = _TagField_QuoteSkip(p, &cQuote)`; permuter 81 only with `pItem += 3` on the `%%` path (changed behaviour) and dead code: not landed |
| 0x213EC0 TagFieldGetListItem | 0x180 | NONMATCHING 150 (154) | 9 | the same getter |
| 0x224400 SslUpdate | 0x6C0 | NONMATCHING 4 | 9 variants + permuter 300 s | iCertLen / iConnIdLen slots: block scope, mixed scopes, the field as the memcpy count, a pCipher local: all 4 |
| 0x2234B0 SslOidFind | 0x44 | NONMATCHING 18 | 9 | the table as a TU `static const` makes a top-tested `for` fold its first test (18, not 36), but no form moves the registers |
| 0x2147A0 SocketLookupNew | 0x75 | NONMATCHING 45 | 7 | `__int64` zero, XNKID zero, `= {0}` initialisers: 45-52 |
| 0x21C750 EaNetPoll | 0xDC | NONMATCHING 43 | 6 | inline try-lock helper, lock pointer, `++` forms: all 43 |
| 0x223240 SslRecParse, 0x226E70 EaSha1Final, 0x2141D0 TagFieldGetHex | | NONMATCHING 41 / 24 / 42 | 0 (read the diffs) | ea20e's variants cover the obvious forms; no new lead |
| 0x213770 SetAddress, GetTime, GetStruct, SetRaw, 0x222450 EaCacheUpdate, cryptrsa Sha1Block, EaSortCtx, 0x223500 cert loader | | not attempted | 0 | budget |

Counts: 2 new MATCH, 3 improved, 0 lost; 12 functions attempted.

## Rules

ltcg-matching.md "ea22e: XDK byte-array structs; the found arm first; out-parameter getters; break where the game
skips the loop test" (one line in docs/RULES.md):
- Declare XDK structs with the XDK's member types: a struct of 8 bytes is copied through the destination pointer,
  a pair of ints is copied with both stores folded to `[base+disp]` (SocketLookupPoll).
- A search loop whose break lands on `cmp eax,-1` next to the found block: write the found arm first,
  `if (iFound != -1)` (EaCacheTouch).
- An out-parameter getter that returns the advanced pointer instead of `c = Get(&p)` (TagFieldGetString count loop).
- A zero test the game sends past the loop's own test is a `break` (NetMd5Digest).
- A const table defined in the TU folds a top-tested loop's first test (SslOidFind, diagnostic).

## Merge items

- Done: src/eaonline/lobbyapi.cpp takes CryptArc4Text from include/eaonline/cryptarc4.h (returns int); the local
  `void` declaration is gone, the call passes `(const unsigned char *)pApi->aKey`; lobbyapi 30/30, 0 changed.
- src/eaonline/dirtynetxbox.cpp: XnKidT is now `{ unsigned char ab[8]; }` (the XDK's XNKID). `g_auXnLast` is still
  `unsigned int[2]`, written with `*(XnKidT *)g_auXnLast = *pKid;`. Making it an XnKidT would need SocketLookupNew's
  zeroing rewritten; I didn't try that.
- tagfield.cpp: `_TagField_QuoteChar` has been replaced by `_TagField_QuoteSkip` (its two users are GetString and
  GetListItem).
- No symbols.csv changes: all functions were already named.

## Not landed

- TagFieldGetString permuter best (81, build/permuter/eaonline__tagfield__0x214040/best.cpp): it changes the `%%`
  path's step from 2 to 3 and leaves dead code after the return.

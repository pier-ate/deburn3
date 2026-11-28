# ea16e (Opus escalation): EA SDK NONMATCHING leftovers (2026-11-28)

TUs: tagfield, protossl, dirtynetxbox, cryptrsa, cryptarc4, eaonline_221e80, eaonline_226500, eaonline_21c3e0,
eaonline_21c5c0. Baselines: build/ea16e/<tu>.base.json.

| va | size | result | attempts | note |
|---|---|---|---|---|
| 0x2134B0 TagFieldFind | 0xC8 | MATCH (2 -> 0) | 7 variants | pTag initialised / stepped first, compare `aUpper[*pRec] != aUpper[*pTag]` |
| 0x213630 TagFieldSetNumber | 0xB0 | MATCH (27 -> 0) | 3 | name copy as `static __inline TagFieldPutName` returning the cursor |
| 0x2136E0 TagFieldSetFlags | | MATCH (25 -> 0) | 1 | same helper |
| 0x213C50 TagFieldSetDate | | MATCH (56 -> 0) | 1 | same helper (the sprintf "argument order" note was this) |
| 0x213970 TagFieldSetString | 0x13D | MATCH (179 -> 0) | 4 | helper + `pChar = pValue` at the declaration + one `return -1` after the loop (`break`) |
| 0x213D40 TagFieldSetMulti | 0x59 | MATCH (19 -> 0) | 7 + permuter | the cursor is a local copy of the parameter |
| 0x213230 TagFieldDecode7 | 0x44 | MATCH (new: caller GetHex written) | 12 (6 orders x 2 bodies) | local copy of pSrc; all six parameter orders match once it is there |
| 0x213770 TagFieldSetAddress | 0x16A | NONMATCHING 180 -> 73 | 4 | byte extraction by chained shifts left |
| 0x2141D0 TagFieldGetHex | 0xD7 | NONMATCHING 57 -> 42 | 3 + permuter 300 s (41) | pData stepped directly; left: tail sharing / loop padding |
| 0x2267E0 EaDnsCreate | 0x20 | MATCH (15 -> 0) | 1 | memset of the fresh list |
| 0x2265E0 EaDnsStepUser | | MATCH (28 -> 0) | 5 | the xuid compare in an `int bSame` local |
| 0x214BF0 SocketHtonl | 0x27 | MATCH (25 -> 0) | 6 | byte array, like SocketNtohl |
| 0x2234B0 SslOidFind | 0x44 | NONMATCHING 18 | 6 + permuter 300 s (18) | pure register homes (index EBX / iLen EBP / entry EDX) |
| 0x223070 SslRecBuild | 0x1C3 | NONMATCHING 229 | 2 | convention EAX + 2 stack; see below |
| 0x21C440 NetMd5Digest | | NONMATCHING 11 | 10 | ESI/EBP homes of the text and its copy; all forms copy-propagate to the same code |
| 0x222EB0 EaRandomBytes | 0x83 | NONMATCHING 31 -> 29 | 1 | real parameter order (pData, iLen, pState): header, SslReset call and driver fixed |
| 0x214910 SocketLookupPoll | | NONMATCHING 10 | permuter 300 s (7 with dead labels, not landed) | `[edi+4]` second kid store |
| 0x221F20 EaTablePop | 0x33 | NONMATCHING 33 | permuter 240 s (0 only with a dead `pTable++; pTable--;`, not landed) | the loop must kill the apBucket CSE: look for an inlined helper |
| 0x223240, 0x224AC0, tagfield GetTime / GetListItem / GetString / SetRaw / GetStruct, cryptrsa, cryptarc4, the rest of 221e80 / 21c5c0 / dirtynetxbox | | not attempted | 0 | budget (GetString moved 176 -> 123 with the Decode7 fix) |

Counts: 10 new MATCH (TagFieldFind, SetNumber, SetFlags, SetDate, SetString, SetMulti, Decode7, EaDnsCreate,
EaDnsStepUser, SocketHtonl), 0 lost (tuscore --cmp on all touched TUs). EA TUs: tagfield 21/28, eaonline_226500
10/10, dirtynetxbox 6/10, protossl 10/15.

## Rules

ltcg-matching.md "ea16e: non-/GL cursors are local copies; a shared name copy is an inline function; a test in a
flag local" (one line in docs/RULES.md):
- stepped pointer as a local copy vs the parameter itself (0x213D40, 0x213230 copy; 0x2141D0 the parameter);
- the "NAME=" copy shared by setters is `static __inline char *TagFieldPutName(..)` returning the cursor;
- an equal arm placed last is an `int bSame = a && b;` flag (0x2265E0);
- byte swaps through a byte array (0x214BF0); 8-byte memset (0x2267E0);
- for-loop initialisation / step order picks a movzx register pair (0x2134B0);
- read a parameter order off the body when callers are unwritten (0x222EB0).

## SslRecBuild 0x223070 (the brief's question)

It is a static (no address taken; callers 0x224400 x3 and SslSend 0x224B10, both protossl). The game passes pSsl in
EAX and pData / iLen on the stack, ours all three in registers (ECX / EDX / EAX), in all six orders. A scratch caller
with three 0x224400-style sites did not move it, so being the single written caller is not shown to be the cause.
Open; the next step is writing 0x224400 (0x6C0 bytes) and re-checking.

## Header / merge items

- include/eaonline/protossl.h: EaRandomBytes is now `(unsigned char *pData, int iLen, EaArc4T *pState)`; only
  protossl.cpp and its driver use it.
- tagfield.cpp: `_TagField_Decode7` renamed TagFieldDecode7 and annotated.

## Proposed config/symbols.csv rows

0x00213230,TagFieldDecode7,func,custom(eax=pSrc;ebx=pDst;stack iCount),high,ea16e,EA online SDK (non-/GL) static; 7-bit packed '^' value decoder; callers TagFieldGetListItem 0x213EC0 / TagFieldGetHex 0x2141D0

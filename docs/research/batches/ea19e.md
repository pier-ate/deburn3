# ea19e (Opus escalation): EA SDK protossl (2026-11-28)

TU: src/eaonline/protossl.cpp (+ include/eaonline/protossl.h, harness/eaonline/protossl.drv.cpp,
protossl.standins.nogl.cpp). Baselines for all seven assigned TUs: build/ea19e/<tu>.base.json; only protossl was
edited. `tuscore.py --cmp`: protossl 3 changed, 0 gained, 0 lost (10/16 matched; SslUpdate is newly scored).

| va | size | result | attempts | note |
|---|---|---|---|---|
| 0x224400 SslUpdate | 0x6C0 | NONMATCHING 7 (new) | 6 | written from the disassembly: send / receive pump, lookup / connect / socket wait, SSL2 states 10-16 (CLIENT-HELLO, SERVER-HELLO, CLIENT-MASTER-KEY, SERVER-VERIFY, CLIENT-FINISHED, SERVER-FINISHED). 242 -> 144 (cert/cipher order) -> 97 (buffer escapes with the RSA state) -> 74 -> 69 (memset/store order) -> 7 (SslRecBuild's stack params). Left: SslRecBuild's pSsl register at the 3 calls (3) and the iCertLen / iConnIdLen frame slots (4) |
| 0x224AC0 SslSend | | NONMATCHING 1 (77) | 3 variants | `iResult = SslRecBuild(..); if (iResult >= 0) iResult = iLen;`; left: `mov ecx, edi` for the game's `mov eax, edi` (SslRecBuild's pSsl register) |
| 0x223070 SslRecBuild | 0x1C3 | NONMATCHING 162 (229) | 12 + permuter 300 s | the convention follows the body: if / else + iResult gives the game's two stack params; pSsl still ECX (game EAX) |
| 0x223240 SslRecParse | | NONMATCHING 41 | 4 variants (60-89) | the game's `mov cl,0x7f; cmp cl,al; sbb edx,edx; add edx,3` header size: ternaries on `> 0x7F`, `& 0x80`, `< 0x80` and an iHdr local all give branches; `add ebp,-0x10` vs our `sub ebp,0x10` (iLen -= 16 / += -16) |
| 0x2234B0 SslOidFind | | NONMATCHING 18 | 0 | not attempted (ea16e: register homes) |
| 0x222EB0 EaRandomBytes | | NONMATCHING 29 | 0 | not attempted |
| tagfield GetTime / GetListItem / GetStruct / SetRaw / GetHex / SetAddress / GetString | | not attempted | 0 | budget |
| cryptrsa, cryptarc4, eaonline_21c5c0 (EaNetPoll), eaonline_21c3e0 (NetMd5Digest), dirtynetxbox | | not attempted | 0 | budget |

Counts: 0 new MATCH, 1 function newly written and scored (SslUpdate 7), 2 improved (SslSend 77 -> 1, SslRecBuild
229 -> 162), 0 lost.

## Rules

ltcg-matching.md "ea19e: a non-/GL static's register parameters follow its own body; an escaping message buffer
reloads fields" (one line in docs/RULES.md):
- **The static's body picks its register parameters** (answers ea16e's question). SslRecBuild's early `return -1`s
  (any form: two ifs, `||`, goto fail, nested ifs then `return -1`) gave pSsl ECX / pData EDX; an if / else that sets
  iResult (-1 in the if, 0 at the end of the else) gives the game's pData / iLen on the stack. Writing the real
  caller 0x224400 changed nothing. Fix the static, not its callers.
- **Stores into a local buffer reload `p->field` only when the buffer escapes**: the buffer and the RSA state share one
  struct local (`Work`), whose address goes to the extern RSA calls (144 -> 97); a `pMsg = aMsg` copy does not help.
- **A returned call result goes through the result local** (SslSend 77 -> 1).
- CLIENT-HELLO: memset, explicit bytes, then the cipher memcpy.

## Next steps (for whoever takes protossl next)

1. SslRecBuild's pSsl in EAX: the game keeps iHdr in EBX from the start and the first iLen copy in ECX (the memcpy
   count, saved in EAX for the `and ecx,3`, then reloaded from the slot); ours keeps iHdr in a stack slot and iLen in
   EAX/EBX. Once pSsl moves to EAX, SslSend should MATCH and SslUpdate drop to 4.
2. SslUpdate's iCertLen / iConnIdLen slots (w6a: a reference-count / last-use difference in the source).
3. SslRecParse's sbb header size.

## Header / merge items

- include/eaonline/protossl.h: SslObjT = { pad0, uAddr +4, pfnDone +8, pfnRelease +0xC } (the BuddyLookup object;
  only protossl uses the type); new SslCertT (0x4C8 bytes: iModLen +0x3B8, aMod, iExpLen +0x440, aExp);
  SslRecT: aPad1 -> aCipher[4] (+0x8020), iRdState -> iKeyLen (+0x8024), aPad2 -> aMaster[0x80] (+0x8028),
  aId[0x504] -> aId[0x10] + aPad3[8] + iConnIdLen (+0x81D0) + aConnId[0x20] (+0x81D4) + Cert (+0x81F4); offsets
  and size (0x88C0) unchanged; SslUpdate and SslCertVerify (0x223500) prototypes added.
- protohttp.cpp / protoaries.cpp (ea18e's files, not edited) declare `void SslUpdate(void *pSsl)` locally; the header
  now has `void SslUpdate(SslT *pSsl)`. Same C name; switch them to the header when convenient.
- harness/eaonline/protossl.standins.nogl.cpp: BuddySockConnect, SslCertVerify, EaRsaSetKey / EaRsaPad /
  EaRsaPublic stand-ins added; the driver calls SslUpdate.

## config/symbols.csv rows (appended with tools/symedit.py)

0x00224400,SslUpdate,func,cdecl,high,ea19e,EA online SDK (non-/GL) ProtoSSL: socket pump + SSL2 client handshake state machine (states 1-3 connect, 10-16 handshake); callers ProtoHttpUpdate 0x2190F4 / ProtoAries 0x221800 0x2218DD
0x00223500,SslCertVerify,func,cdecl,likely,ea19e,EA online SDK ProtoSSL: parses / verifies the SERVER-HELLO certificate into SslRecT::Cert (+0x81F4); (pSsl, pCert, pData, iLen) < 0 = rejected; not written
0x00370C68,s_aSslCipher,data,,high,ea19e,"EA online SDK ProtoSSL: the CLIENT-HELLO cipher spec {01 00 80} (SSL_CK_RC4_128_WITH_MD5), 3 bytes"

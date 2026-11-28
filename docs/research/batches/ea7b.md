# ea7b: EA online SDK, cryptrsa + protossl (2026-11-28)

New TUs (harness-checked with the harness itself): src/eaonline/cryptrsa.cpp, src/eaonline/protossl.cpp
+ include/eaonline/cryptrsa.h, protossl.h + harness/eaonline/{cryptrsa,protossl}.{drv,standins.nogl}.cpp.
No existing EA file touched. Permuter runs (180 s each, 4 workers) on 0x226B40 (no gain), 0x226DB0 started and left running when the budget ended.

"cryptrsa" is not only RSA: 0x226970/0x226AD0 = the iterated-key stream cipher (RC4 with an iteration count),
0x226B40-0x226E70 = SHA-1, 0x226F40-0x227160 = 16-bit-digit big numbers, 0x2271F0-0x2276C0 = RSA public operation (PKCS#1 type 2 padding).

## Results

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x226970 | 347 | NONMATCHING 38 | 1 | `EaArc4Init(state, key, keylen, iter)`: iter clamped to 1, S[i]=i, hand-unrolled 4x key schedule `j += key[(i+k)%len] + S[i+k]` |
| 0x226AD0 | 104 | NONMATCHING 67 | 1 | `EaArc4Apply` standard RC4 PRGA over `EaArc4T {x, y, S[256]}` |
| 0x226B40 | 70 | NONMATCHING 2 | 2 + permuter | static `Sha1Extract(len EAX, out EDI, ctx stack)`; ctx/out registers swapped |
| 0x226B90 | 475 | NONMATCHING 249 | 2 | static `Sha1Block(block EAX, ctx stack)`; `i != N` loop conditions stop VC unrolling (849 -> 249) |
| 0x226D70 | 53 | MATCH | 1 | `EaSha1Init` |
| 0x226DB0 | 178 | NONMATCHING 6 | 2 | `EaSha1Update` |
| 0x226E70 | 207 | NONMATCHING 57 | 1 | `EaSha1Final(ctx, out, len)` |
| 0x226F40 | 68 | NONMATCHING 58 | 2 | static `BnAdd(n EAX, a ECX, b EDX, out)`: 16-bit digits, most significant first, returns the carry |
| 0x226F90 | 72 | NONMATCHING 53 | 2 | static `BnSub(b EAX, n ECX, a EDX, out)` = a - b, returns the borrow |
| 0x226FE0 | 369 | NONMATCHING 175 | 3 | `BnModMul(out, n, a, b, mod)`: shift-and-add modular multiply over the bits of a (frame 2 x 0x200 bytes) |
| 0x227160 | 143 | NONMATCHING 23 | 4 | static `BnFromBytes(len EAX, ndigits ECX, out EDX, src)` -> digit count |
| 0x2271F0 | 936 | NONMATCHING 29 | 2 | static `EaRsaModExp(mod EAX, explen ECX, out, base, modlen, exp)`: e = 3 / 0x11 / 0x10001 unrolled, else square-and-multiply |
| 0x2275A0 | 81 | MATCH | 1 | `EaRsaSetKey(rsa, mod, modlen, exp, explen)` |
| 0x227600 | 155 | NONMATCHING 16 | 2 | `EaRsaPad(rsa, data, len)`: PKCS#1 type 2, random bytes from `EaRand` (0x243210) + LCG `(r+1)*0x10DCD` |
| 0x2276A0 | 31 | MATCH | 1 | `EaMemCopy(dst, src, n)` (inline memcpy, no return) |
| 0x2276C0 | 41 | NONMATCHING 6 | 1 | `EaRsaPublic(rsa)`: calls the static mod-exp with the block as input and output |
| 0x2271F0.. | | | | (0x2271F0 attempted, see above) |
| 0x222EB0 | 131 | NONMATCHING 31 | 1 | protossl: `EaRandomBytes(len, state, out)`: entropy pool at 0x41D150 (rand, rand sum, call count, stack-garbage sum), keys the cipher from it |
| 0x222F40 | 290 | MATCH | 1 | `SslReset(ssl, keepRec)` |
| 0x223350 | 54 | MATCH | 1 | `EaMd5Hash(data, len, out)` |
| 0x223390 | 54 | MATCH | 1 | `EaSha1Hash(data, len, out)` |
| 0x224160 | 38 | MATCH | 1 | `SslNew` (0x124 zeroed) |
| 0x224190 | 24 | MATCH | 1 | `SslDestroy` |
| 0x2241B0 | 133 | MATCH | 2 | `SslAccept(listen, flags, addr, pLen)`: success path first, the close-on-failure block last |
| 0x223070 / 0x223240 / 0x223440 / 0x2233D0 / 0x224240 / 0x2243E0 / 0x224AC0 / 0x224B40 / 0x224C50 | | not attempted | 0 | budget; 0x223440 (ASN.1 tag/length reader, regs esi/ecx/eax/edi) and 0x2233D0 (RSA encrypt wrapper, EAX = key struct {+0x18 mod ptr, +0x1C mod len, +0x20 exp}, ECX = out len, EDX = in len, stack in/out) are statics called only from 0x223500: they need that function in the TU |
| 0x223500 / 0x224400 | | skipped as told | | |

Counts: 6 MATCH in protossl + 3 in cryptrsa = 9 MATCH / 22 attempted / 27 assigned.

## New facts and rules

- Without `/GL`, VC unrolls small constant-trip loops 4x with `i < 16`; `i != 16` (as in the game) keeps them rolled (SHA-1 block 849 -> 249).
- Result order of `harness.py --show`: the heading `0x... differs` is printed AFTER its diff.
- A stand-in with an identical body to another is folded by the linker (`addresses map inconsistently`): add a distinct constant to each (protossl.standins.nogl.cpp, 2 -> MATCH on four functions).
- A zero-fill `while (n > pad) { *p++ = 0; n--; }` becomes `rep stosd / adc / rep stosw` without a guard when n > pad is already known; `for (i = 0; i < n; i++) p[i] = 0` keeps a `jle` guard.
- Static helper register choice follows the helper body (ea3e): BnAdd (EAX, ECX, EDX = n, a, b) / BnSub (EAX, ECX, EDX = b, n, a) reproduce with parameter order (n, a, b, out) / (b, n, a, out).
- `(&i)[i]` over a local reproduces the pool's stack read (`add ecx,[esp+eax*4+4]`).

## Split corrections

- config/tu_split_eaonline.csv: the module called cryptrsa (0x226970-0x2276FF) is the stream cipher + SHA-1 + bignum + RSA; the cipher pair 0x226970 / 0x226AD0 is what eaonline_2262e0.cpp calls `EaCipherInit` / `EaCipherApply` (its stand-ins should be named like `EaArc4Init` / `EaArc4Apply`; EaCipherT = my `EaArc4T`, 0x102 bytes).
- protossl contains the entropy source 0x222EB0 (called by 0x222F40 and the connect code).

## Callees declared locally (switch to headers when ea6c lands)

0x243210 `EaRand` (CRT seed), 0x1B9070 `DirtyMemAlloc` (netconnxbox.h), 0x1FEDC0 `OnlineFree` (netconnxbox.h), 0x2209B0 `BuddySockClose`,
0x220AD0 `BuddySockAccept` (buddyclient.cpp), 0x225550/0x225580/0x2255E0 `CryptMd5*` (cryptmd5.h, used via the header).
Merge: eaonline_2262e0 stand-ins `EaCipherInit/Apply` = my `EaArc4Init/Apply` (include/eaonline/cryptrsa.h).

## Proposed symbols.csv rows

0x00226970,EaArc4Init,func,cdecl,likely,ea7b,"(EaArc4T *, key, keylen, iter): iterated RC4 key schedule; = EaCipherInit"
0x00226AD0,EaArc4Apply,func,cdecl,likely,ea7b,"(EaArc4T *, data, len): RC4 keystream xor; = EaCipherApply"
0x00226B40,Sha1Extract,func,custom,likely,ea7b,"static; eax = len (<= 20), edi = out, stack ctx: state words as big-endian bytes"
0x00226B90,Sha1Block,func,custom,likely,ea7b,"static; eax = 64 byte block, stack ctx"
0x00226D70,EaSha1Init,func,cdecl,likely,ea7b,"(EaSha1T *, 0x5C bytes)"
0x00226DB0,EaSha1Update,func,cdecl,likely,ea7b,"(ctx, data, len)"
0x00226E70,EaSha1Final,func,cdecl,likely,ea7b,"(ctx, out, len <= 20)"
0x00226F40,BnAdd,func,custom,likely,ea7b,"static; eax = digits, ecx = a, edx = b, stack out; 16-bit digits msd first; returns carry"
0x00226F90,BnSub,func,custom,likely,ea7b,"static; eax = b, ecx = digits, edx = a, stack out; a - b; returns borrow"
0x00226FE0,BnModMul,func,cdecl,likely,ea7b,"(out, digits, a, b, mod): shift-and-add modular multiply"
0x00227160,BnFromBytes,func,custom,likely,ea7b,"static; eax = bytes, ecx = digits (-1 = fit), edx = out, stack src; returns digits"
0x002271F0,EaRsaModExp,func,custom,likely,ea7b,"static; eax = modulus bytes, ecx = exponent length, stack out, base, modlen, exp"
0x002275A0,EaRsaSetKey,func,cdecl,likely,ea7b,"(EaRsaT *, mod, modlen, exp, explen)"
0x00227600,EaRsaPad,func,cdecl,likely,ea7b,"(EaRsaT *, data, len): PKCS#1 type 2 padding into the block"
0x002276A0,EaMemCopy,func,cdecl,likely,ea7b,"(dst, src, n)"
0x002276C0,EaRsaPublic,func,cdecl,likely,ea7b,"(EaRsaT *): block = block ^ exp mod modulus"
0x00243210,EaRand,func,cdecl,likely,ea7b,"CRT rand-like seed generator (tail jump)"
0x00222EB0,EaRandomBytes,func,cdecl,likely,ea7b,"(len, EaArc4T *, out): entropy pool 0x41D150 -> keyed stream cipher -> bytes"
0x00222F40,SslReset,func,cdecl,likely,ea7b,"(SslT *, keepRec): close socket, release object, free / (re)create the 0x88C0 record state"
0x00223350,EaMd5Hash,func,cdecl,likely,ea7b,"(data, len, out16)"
0x00223390,EaSha1Hash,func,cdecl,likely,ea7b,"(data, len, out20)"
0x00224160,SslNew,func,cdecl,likely,ea7b,"allocates a zeroed 0x124 byte SslT"
0x00224190,SslDestroy,func,cdecl,likely,ea7b,"SslReset(ssl, 0) + free"
0x002241B0,SslAccept,func,cdecl,likely,ea7b,"(listen, flags (must be 0), addr, pAddrLen): new SslT around the accepted socket, type 0x14"
0x0041D150,g_aEaSeed,data,,likely,ea7b,"4 dwords: first rand, rand sum, call count, stack sum (entropy pool, also the cipher key)"

## Context pack gaps

No ctxpack for these TUs; waves.py VA lists and convprobe `--callers` were used. waves.py/tu_split name "cryptrsa" but the module is a crypto bundle (see above).

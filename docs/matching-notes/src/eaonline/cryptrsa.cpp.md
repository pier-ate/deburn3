# Matching notes: src/eaonline/cryptrsa.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: crypto helpers (ea7b): RC4-style stream cipher with an iterated key schedule, SHA-1, big-number
helpers on 16-bit digits (most significant digit first) and the RSA public-key operation with PKCS#1 type 2
padding (.text 0x226970-0x227700, config/tu_split_eaonline.csv). Non-/GL C compiled as C++ with C linkage
(tools/srcsets.py). The static helpers take register arguments, so they live in this TU (ea3e).

## 0x00226970 EaArc4Init

FUNCTION: 0x00226970 EaArc4Init
ea20e: i is unsigned (the game's `jb` loop tests and `xor edx,edx; div` key index: `i % iKeyLen` in unsigned
arithmetic), 38 -> MATCH

## 0x00226AD0 EaArc4Apply

FUNCTION: 0x00226AD0 EaArc4Apply
ea20e: the output index is the int sum masked, `(ucA + ucB) & 0xFF` (the game's `add eax,ecx; and eax,0xff`);
a `(unsigned char)` cast of the sum moved the registers (67 -> MATCH)

## 0x00226B40 Sha1Extract

FUNCTION: 0x00226B40 Sha1Extract
static; eax = byte count (clamped to 20), edi = out, stack = context: the state words as big-endian bytes.
The parameter order (ctx, out, len) decides which of out / ctx gets the register (ea10e: with (len, out, ctx)
they were swapped) and the caller's evaluation order.

## 0x00226B90 Sha1Block

FUNCTION: 0x00226B90 Sha1Block (k1s 249 -> MATCH: every round loop has its own block temporary and sets its own start (one function-wide
temporary: 168), the words read as pBlock[i * 4 + k])
static; eax = 64 byte block, stack = context

## 0x00226E70 EaSha1Final

FUNCTION: 0x00226E70 EaSha1Final (k1s 24 -> MATCH: the padding is a plain zeroing loop, which VC turns into the rep stosd. Earlier notes: both memsets keep uN in edx and form `lea edi` before `mov edx,ecx`, the game has uN in eax and the lea after `shr ecx,2`; tried (ea10e): uN without a local, `aBuf + uN`, a pad local, signed uN, a uCount local, declaration order; ea10e fixed the helper parameter order (ctx first) and the fill set before the add; best score 24)

`ucFill = 0x80;`
before the add: `add [esi],eax` instead of load / add / late store (ea10e)

## 0x00226F40 BnAdd

FUNCTION: 0x00226F40 BnAdd
static; eax = digit count, ecx = a, edx = b, stack = out: out = a + b, returns the carry.
ea10e: pOut declared before iDigits puts pOut on the stack and the count in EAX (the other way round the count is
the stack parameter); `*--p` keeps the `[p-2]` loads; uAcc is cleared after the pointer set-up.

## 0x00226F90 BnSub

FUNCTION: 0x00226F90 BnSub
static; eax = b, ecx = digit count, edx = a, stack = out: out = a - b, returns the borrow.
ea10e: of the 24 parameter orders only (a,o,n,b), (o,n,a,b) and (o,a,n,b) give these registers.

## 0x00226FE0 BnModMul

FUNCTION: 0x00226FE0 BnModMul
ea10e: BnAdd is `static __inline` (the doubling call is inlined, the conditional one is a call); the word index is
`(iDigits * 16 - iBit - 1) / 16` (no second counter); the mask is an unsigned short (`test word [m],di`);
pCur / pAlt are set before the memset, which clears pCur.
out = a * b mod m on iDigits 16-bit digits (up to 256): shift-and-add over the bits of a, most significant first

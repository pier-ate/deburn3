# Matching notes: src/eaonline/cryptarc4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(p4x) with an initialiser the zero data stand in definition order, as in the game; without one VC sorts them its own way

## 0x002229C0 CryptArc4Text

FUNCTION: 0x002229C0 _CryptArc4Text (iLen - 1 printable characters, a seed text shifts the keystream, then a NUL;
returns 0: the game's `xor eax,eax`). ea20e: two byte locals, the test-stream byte drawn into ucChar itself (one
slot, stored after every write because its address is taken), `if ((ucChar = *pSeed++) == 0)` (71 -> 63 -> MATCH)

the assignment inside the test keeps this arm right after the stream arm (ea20e)

## 0x00222AE0 EaSortCtx

FUNCTION: 0x00222AE0 _EaSortCtx (k1s 366 -> MATCH, rewritten from the disassembly; the two pointer arrays are one [2][0x200], the end
zeros stored through a stepped pointer): a natural merge sort over a pointer array (runs of already ordered elements, merged pairwise between two pointer arrays), then the elements are moved into place along the permutation cycles)
qsort with a context pointer: the comparator gets pCtx first; at most 512 elements and 1 KB per element are
sorted on the stack, more through DirtyMemAlloc

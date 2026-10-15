p606_close: 1 matched of 22 assigned (about 14 attempted; the rest were already heavily tried and left)

Whole-tree count: 2628 -> 2630 matched (progress.py radialblur / corona / vehicleaudio; no TU dropped; +1 may be another agent's).

va | size | status | note
0x119C00 | 0x90 | NONMATCHING | not retried: 13 forms already ruled out (esc46_sib SIB base/index)
0x137D90 | 0x8e | NONMATCHING | 2 more forms (bool local; one if/else with a shared store arm) were worse (extra/missing rows); reverted to the 1-row version
0x310F0 | 0x235 | NONMATCHING | score 1 -> still 1 row group: the blob store/load swap is FIXED by two explicit blocks for blob[0] and blob[1]; what remains is the esc46_sib SIB pair in the list16c0 loop ([edx+eax+8] vs [eax+edx+8]); tried i*12+list, int[3] row index, shared function-level i
0x13FA60 | 0xc7 | NONMATCHING | not retried (replay branch listener EDX vs ECX)
0x168D60 | | NONMATCHING | tried: local slot copy before the b80 store: no change (EAX vs EDX for the m_racer reload)
0x17DBE0 | | NONMATCHING | tried: float consts as locals, arms 3-2-1: no change (constant hoist order: game xmm1=5000, xmm2=10000, xmm3=20000)
0x1C9C80 | | NONMATCHING | not retried (xor ecx / xor edi order)
0x12D310 | | NONMATCHING | not retried
0x135DC0 | | NONMATCHING | not retried (p602 note)
0x187C70 | | MATCH (3 -> 0) | cause: bit 7 test must be `p[0x58] & 0x80` (test al,al / jns), not `(signed char) < 0` (jge). The old NONMATCHING note (xmm reload) was about a different diff; the real diff was the jns/jge row
0x1B6D40 | | NONMATCHING | tried: single `(unsigned short)(now-last) > 10` in return and if forms: the compiler narrows to sub ax,cx or worse (mov cx,0xa / sbb / neg); reverted
0x1EDB0 | | NONMATCHING | not retried
0x2D530 | | NONMATCHING | analysis: SeriesAbort is called with ecx=this by the game (callee ignores ECX); needs a this-taking declaration of 0x2D300 used only from CSeries::Slot6; not done
0x1309F0 | | NONMATCHING | not retried (stand-in 0x130700 register clobbers)
0x1629A0 | | NONMATCHING | not retried
0x169490, 0x173E40, 0x184AD0, 0x1C9DE0, 0x197260, 0x1E5F0, 0x134F80, 0x1B3CA0, 0x11B10 | | NONMATCHING | 0x197260: tried direct `g_frameTime * g_comboBoostRate` and the reverse product: unchanged (game loads g_frameTime into XMM0 then mulss [rate]); 0x184AD0 analysed: game uses one temp slot 0x40 for both VelocityAt returns and vel2; others not retried

Before/after TU counts: radialblur, corona, vehicleaudio: whole-tree 2628 -> 2630; no regression.

Files changed:
src/render/radialblur.cpp
src/physics/corona.cpp

(src/audio/vehicleaudio.cpp, src/fx/C_vt_003B122C.cpp, src/ai/C_vt_003A964C.cpp, src/cg1/online/online_001.cpp, src/score/score.cpp were edited and reverted to the original text.)

New rule: a (signed char)x < 0 test emits jge; `x & 0x80` on an unsigned char emits test al,al / jns (0x187C70).
Merge items: none.
Context pack gaps: none that cost searching; tryfn prints a function's diff above its status line (the diff after a line belongs to the previous status), which is easy to misread.

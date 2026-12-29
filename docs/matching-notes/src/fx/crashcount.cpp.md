# Matching notes: src/fx/crashcount.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`const float krBonusStep1    = 5000.0f;`
0x003A3408 (q37x: the copy all code reads, like the next; internal linkage: see cg1/input/pad.cpp)

## 0x0017DB20 BreakerSlotShare

FUNCTION: 0x0017db20 ?BreakerSlotShare@@YGHPAUCBreakerState@@H@Z (w2c MATCH 25 -> 0 (permuter, 7 s): no `k` local, the compare written `(g_k3A69C4 > times) == 0` instead of `!(k > times)`, which puts the slot==0 sete before the comiss; history: NONMATCHING structure/stack slot and loop match; differs in total/pointer register roles (ebx/ebp swapped), (slot==0) lowered via neg/sbb vs xor/cmp-mem/sete, 0.1 constant load order; tried: 2D vs flat index, pointer vs index walk, local for slot==0, volatile slot, decl order. esc331: a plain `for (i < m_numCars)` loop indexing m_cars[i] (the pointer walk is the compiler's): the game's `jbe` entry test and the EBP push after it (EBP only lives in the loop) now match, 41 -> 25. Left: the time's address lands in ECX (game EDX) and the game computes slot==0 (xor/cmp/sete) before the 0.1 comiss where ours sinks it after the ja; tried: m_times[slot][i] at every use vs a pointer (same), k inline, ternary frac, a reused flat index variable (25 each), _mm_comigt_ss (86: and-esp frame). Class: register/sink tie)

## 0x0017DBE0 CBreakerState::AwardTotal

FUNCTION: 0x0017dbe0 ?AwardTotal@CBreakerState@@QAEHH@Z
The scores are the named .rdata const objects 0x3A3408/0x3A340C/0x3A35E4 (outside the LTCG float pool), not
literals: with literals the hoisted loads took XMM1/XMM3 the other way round (sv63_03).
Whole-program link (w51p, score 3): LTCG folds g_k3A3408 into the pool literal 5000.0f that trafficsystem.obj also
holds while g_k3A340C / g_k3A35E4 stay objects, so the hoisted loads come out xmm1=10000 xmm2=20000 xmm3=5000 and
the case blocks lay out [2,1,3] (game [3,2,1]). Literals in the source give 2 in the link and the harness; opaque
non-/GL consts 21; case order 3,2,1 gives 2 in the harness.
f38ab: the cause is outside this file. LTCG keeps one symbol per float value for the whole program, chosen by the
first function compiled that uses it (highest address first). In our link that is CB3TrafficSystem::UpdateLoad
0x1A13F0 through CVehicleSprings::SetDefaults' literal 5000.0f, so `__real@459c4000` represents 5000 and this
function's g_k3A3408 read is re-routed to it; in the game all 12 users of 5000 read the named object 0x3A3408.
f39d: SetDefaults reads g_k3A3408 now (include/physics/vehiclestats.h); relink f39d_k1: this function matches in
the link, 0 lost. Literals
5000.0f / 10000.0f here with g_k3A35E4 kept: 2 (loads 20000, 10000, 5000). docs/research/batches/f38ab.md.

## 0x0017E0C0 BreakerRefresh

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
(dp1) The vectors of the two debug models are in the files that read them, crashpickups.cpp and crashramps.cpp: by their addresses in rows 477 and 479.
==== end of data ====

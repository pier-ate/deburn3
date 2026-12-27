# Matching notes: src/fx/crashtags.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0017E150 BreakerAddHit

FUNCTION: 0x0017e150 ?BreakerAddHit@@YAXPAVC_vt_003B122C@@PAD@Z
esc150: matched by reading each cap into a local once (`g += n; int cap = ...; if (g > cap) g = cap;`);
the cap re-read in the condition and the store swapped the total/cap registers.

## 0x0017E2F0 CRacerTags::Draw

FUNCTION: 0x0017e2f0 ?Draw@CRacerTags@@QAE_NXZ
esc353: ents is sized 0x42 (the game's frame); the ring slot is read twice (test, then car) so the
strength-reduced pointer is based at m_recentCars, and distance is stored before car so the entry
pointer is based at +0 (LTCG bases an induction pointer on the SECOND reference in source order).

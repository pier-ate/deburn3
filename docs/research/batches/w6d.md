w6d report: see docs/research/batches/w6d.md

va | size | status | attempts | note
0x15C130 | 3256 | NONMATCHING | ~25 | V04 838 -> 228 (harness): Turn saved copy, if/else arm order, strafe/turn before fwd test, dst pointer
0x1935F0 | 3014 | NONMATCHING | ~6 | ScoreUpdate 721 -> 391: CVec4 zero/Length/Dot, air arm order, bool kind

no MATCH lost (players 3 -> 3, score 61 -> 61)
merge items: include/core/matrix.h CMatrix::Rotation (0x11900) clobbers XMM6, the game only XMM0-5
proposed symbols.csv rows: none

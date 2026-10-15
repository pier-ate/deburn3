p607_close report (20 functions assigned, 1 matched)

va | score before -> after | status | note
0xD0060 | 3 -> 0 | MATCH | SetText: limit test written as `< limit` (flag true: store+return; else Func_CFDE0; continue), the limit-exit and the flag-true arm are separate store+return arms, equal case breaks to the shared store; `volatile` on flag removed (not needed). Whole-tree 2628 -> 2629.
0x61370 | 2 | NONMATCHING | mode word still in EDX not ECX; tried also mode shared with t1 local, t1/t0/t2 declaration order
0x6AE80 | 2 | NONMATCHING | not retried (vcall vtable reg EDX vs EAX)
0x84E20 | 2 | NONMATCHING | header word stores order still +6 before +4; tried m_list.pos/count view
0x8B180 | 2 | NONMATCHING | tried storing this+0x24 via p8 (worse, reverted)
0x84B10 | 4 | NONMATCHING | not retried
0xC3620 | 4 | NONMATCHING | tried freeList in a local (no change)
0x97AF0 | 5 | NONMATCHING | cause is PollPrompt/PollDone convention (this in EBX vs ESI), not Slot0 itself
0x70B40, 0x7E660, 0x8DA30, 0x92E70, 0x9EE60, 0xF2010, 0xCFDE0, 0x70ED0, 0x7E660 | 6-8 | NONMATCHING | pure scheduling/regalloc rows, not changed (7E660 and 92E70 share one pattern: orig `mov ecx/ebx; xor al/cl; push 0` vs ours `push 0; xor; mov`; the Func_CDDD0 / Func_D0890 args are (bool, int, ...); a swapped-order or stand-in cause is untested)
0xA7FF0 | 6 | NONMATCHING | tried m_items[2]/[3] via m_items then items local: worse, reverted
0xC12A0 | 6, 0xD6250 | 6, 0xE4270 | 6, 0xCFDE0 | 7 | NONMATCHING | not changed (operand order / load order already had many tries in notes)

TU counts (progress.py): loadscreen 36/44 -> 36/44; C_vt_003AC04C 0/2 -> 0/2; C_vt_003AB5A8 14/30 -> 15/30; C_vt_003AB518 4/9 -> 4/9; others untouched.
Tree: 2628 -> 2629 matched.

Files changed:
src/frontend/widgets/C_vt_003AB5A8.cpp
src/frontend/loadscreen.cpp
src/frontend/screens/C_vt_003AC04C.cpp
src/frontend/widgets/C_vt_003AB518.cpp

New rule: a stack-passed bool param read in a loop test and stored after: write each exit as its own `store; return` arm (and the equal case as the break) rather than volatile; produces the orig reload-at-one-exit shape.
Merge items: none. Symbols: none. Pack gaps: none.

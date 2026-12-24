k3p (Opus): vehicles and physics
STATUS: in progress

va | status | before -> now | builds | note
0x10FCE0 | NONMATCHING | 89 | 15 | shared clamp variables, n reused, w holding d2 first: all 211 (with `*s - *r`)
0x10AC20 | NONMATCHING | 36 | 45 | see leads
0x118410 | NONMATCHING | 116 | 43 | see leads
0x11A810 | NONMATCHING | 18 | 5 | volatile parameter copied into a local per arm: 17, not kept
0x1084E0 | NONMATCHING | 56 | 43 | store order of the box axes solved in a scratch form (57), which row keeps its register is left
0x105BD0 | NONMATCHING | 51 | 13 |
0x110AF0 | MATCH | 14 -> 0 | 38 | locals racer, spin, kind, fx + DebrisKind's cases 1 and 3 in one arm (src/vehicle/surfaces.cpp)
0x11ECF0 | NONMATCHING | 39 | 32 | `float gap` first: fewer wrong instructions, but 0.0 / 1.0 move from XMM4/5 to XMM5/6: 79
0x110420 | NONMATCHING | 39 | 9 | `int n` gives movsx / test edi, score 44
0x112E70 | NONMATCHING | 119 | 15 | second read of slotB->model, slotA local: same code

RULE k3p-1: every arm of a switch takes a scratch register for its result even when the arms are merged afterwards; two case
labels sharing one arm (`case 1: case 3: return 0;`) instead of an arm each turn EAX/ECX/EDX back by one (0x110AF0 23 -> 0).

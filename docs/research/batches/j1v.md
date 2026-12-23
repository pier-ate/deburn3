j1v (Opus): traffic, world, game modes, assets, app, profile
STATUS: complete

2 MATCH (0x18A170, 0x121B50), 2 improved (0x1A4710, 0x1A2B20), 17 functions built, 0 lost in the harness and in the link.
Relink build/relink/j1v_a (snapshot build/ltcgfull_i8, three TUs replaced, --score): gained 2 (0x18A170, 0x121B50), lost 0.

va | insns | status | attempts (builds) | note
0x18A170 | 496 | MATCH (87 -> 0) | ~125 | rules 1 and 2; score 0 in the link too
0x121B50 | 29 | MATCH (27 -> 0) | ~150 | CGearbox::Select; rules 3 and 4; score 0 in the link too; callers 0x105AA0 still 0 there
0x1A4710 | 913 | NONMATCHING 152 -> 149 | ~130 (over the 60 budget) | flow copy loop writes the lod first; link 410 in the snapshot, 163 now
0x1A2B20 | 395 | NONMATCHING 29 -> 27 | 24 | trailer m_0C sum with m_138 as the outer term (link 29 -> 27); only the first model search is left
0x122500 | 74 | NONMATCHING 11 | 6,000 micro forms | nothing below 11
0x1B58E0 | 162 | NONMATCHING 47 | 11 | volatile m_pending / m_accum forms 139-200
0x2C640 | - | NONMATCHING 4 | 70 | helpers, caller-owned scale floats, order in all arms
0x1C340 | - | NONMATCHING 189 | ~162 (over the 60 budget) | level position, v / ev declarations, level / flags by reference
0x126520 | 483 | NONMATCHING 54 | 80 | all stack slots; hinge split into point / axis 127, point in v 119, g 157, mid 149; wrap / swap / order helpers 54
0x125E20 | 358 | NONMATCHING 141 | ~200 | length / Dot / scale helpers, axes as a struct, commuted operands: 141 at best
0x1ADD60 | 361 | NONMATCHING 110 | ~85 | index placement, stream copy, nesting, helper parameter types: 110 at best
0x19B890 | - | NONMATCHING 15 | 183 of 288 listed | compare forms: 15 at best
0x1A6A30 | 89 | NONMATCHING 6 | 52 of 139 listed | 13 ways to form the event pointer, 9 for the second read
0x122830 | 226 | NONMATCHING 12 | 53 | wheel record / slot forms x 5 forms of the +0x1CC store
0x1F450 | 162 | NONMATCHING 51 | ~225 | CopyName (12), row and table helpers, declaration scopes: 51 at best; order of the locals moves it (103-254)
0x1A7910 | - | NONMATCHING 43 | 59 | commuted float operands only (plus pinorder on Follow)
0x134D0 | 331 | NONMATCHING 56 | 41 | commuted float operands only
0x19F560 | 531 | NONMATCHING 320 | 42 | commuted float operands only; the 336 form of i9v not applied (its link gain needs 0x1A20F0 to match first)
0x1A20F0 49 (33), 0x107950 65 (14), 0x1A3470 52 (12), 0x1AB820 211 (9), 0x156AB0 45 (9), 0x1C8F70 8 (1), 0x167150 27 (1): commuted
  float operands only, nothing better.
Read, nothing built: 0x1A3AE0, 0x23DE0, 0x25CC0, 0x2B690, 0x21790, 0x26C20, 0x166C90, 0x1EFE0, 0x2A720, 0x13D10, 0x1A13F0, 0x1AE340.
  Their notes already list 20-1,600 forms each. 0x19FFA0, 0x19D400: pinorder only.

pinorder.py (parameter orders of the callees): Follow (1 order, no other), QueryB 6 of 6, TmSplineBasis 23 of 720 (120 s limit), SplineBasis (all
tried orders lose 0x19EBA0), ClipPolyAxis (65-94), CB3TrafficVehicle::Update: no order is better than the present one.
branchmap.py --slack 0 on my folders: 7 functions listed (0x1AB820, 0x1F450, 0x107950, 0x1A3AE0, 0x19F560, 0x1A6A30, 0x1A20F0). Each read in
the disassembly: all are alignment (a differing instruction or pad at the target); no wrong branch, no behaviour bug.
Checks on 0x18A170 and 0x121B50: switchcheck, constset, argroles, storec --matches, annbind: no rows.

RULES
1. The vector that receives an inlined helper's by-value result can be ONE variable of the caller, handed by reference to every
   expansion. With a local per expansion the two loops of 0x18A170 gave the vector and its copy each other's slots: 87 -> 8. One of
   the two calls alone changes nothing (87), both together do.
2. Two XMM registers exchanged between a value tested twice and a value live across the loop: read the memory again into a local
   declared INSIDE the inner test (VC merges the loads): 0x18A170 8 -> 0. The same local above the outer test: 27.
3. In a chain of one commutative float operator, the place of the LAST factor / term decides which of the first two is loaded first.
   `a[i] * f * k` loads f first (`movss x,[f]; mulss x,[a]`), `k * (a[i] * f)` loads a[i] first: same value, same rounding
   (0x121B50 6 -> 0; also `t = a[i]; t *= f; v = t * k`). The same for a sum: `c + (a + b)` for `a + b + c` in 0x1A2B20 (29 -> 27).
   Write the last operand outermost before trying other operand orders.
4. A float parameter that the game keeps on the stack, uses as a memory operand (`divss x,[esp+4]`) and loads again in a later arm:
   declare it MATCH_VOLATILE and read it ONCE through a plain pointer (`*(const float *)&y`) where the game has the memory operand;
   the plain read folds, the volatile read of the later arm stays (0x121B50 27 -> 6). The volatile read alone loads it first.
5. Automatic operand commuting must leave out class operands: `steer * spinA` for `spinA * steer` in 0x1A4710 scores 144 against
   149 but turns the wheel wrongly. The game multiplies spinA (this, [esp+0xE0]) by steer ([esp+0x140]) at 0x1A519C-0x1A51C2, so the
   source stays as it is. A lower score from a slot tie is no evidence for the operand order.

BEHAVIOUR BUGS: none found.
UNSAFE FORMS: MATCH_VOLATILE on Select's parameter y was there before; the volatile count read was removed; the plain read of y through a
  cast is new (valid in the port, where the macro is not volatile). Nothing under _MSC_VER guards.
MERGE ITEMS: include/traffic/carview.h: Select's first two parameters (a, b) are unused (noted earlier by f38r, not tested here).
SYMBOLS: none new. 0x00121B50 in config/symbols.csv still says NONMATCHING in its notes column.

FILES
src/world/world_001.cpp
src/world/trafficmodels.cpp
src/traffic/traffic_001.cpp
Scratch: build/agent_j1v/ (comm.py + commall.py: commute the float + and * chains of one function, one variant per build)

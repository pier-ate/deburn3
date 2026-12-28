# f2c (finishing round f2, near misses)

2 MATCH of 4 assigned, 0 lost (tuscore --save/--cmp per TU, forced rebuilds at the end).

| va | size | before -> after | status | note |
|---|---|---|---|---|
| 0x17450 | 745 | 6 -> 0 | MATCH | CRaceStage::Start: car/colour arrays read as the set-up's own members (`this`-based), not through `Data()` |
| 0x109190 | 213 | 2 -> 0 | MATCH | diagonal rows written by three `SetRow3(CVec4 &, x, y, z)` helper calls |
| 0x109560 | 1610 | 6 -> 6 | NONMATCHING | one `push ecx` / `lea edx` order at the first Mat3Mul; source tidied (same score) |
| 0x11A8F0 | 693 | 6 -> 6 | NONMATCHING | the `mov ecx,eax` copy before the +0x1440 store; 7 new forms, none better |

(0x10A490 in the same TU, not assigned: its nine diagonal stores now use SetRow3 too; score unchanged, 133.)

## What worked

### 0x17450 CRaceStage::Start (src/game/gameobj.cpp), 6 -> MATCH
The only difference was the first loop's pointer-increment order (`add edx,8` / `add eax,0x27E0`); about 40
loop / helper forms had been tried (esc187, esc323, esc660). Experiments, 5 s per build:
- loop 1 with `cars[2 + i]` (wrong offsets on purpose): the increment order becomes the game's. So the order
  follows the address expression of the car array, not the loop or helper shape.
- `cars[first + i]` with `first = 0` through a forceinline team helper: 6 (the 0 folds away).
- a `(char *)data + 8` base with `[1 + i]` (net +0x18): game order; the same with the right net offset
  (`((SCarId *)&data->track)[1 + i]`): 6 again.
- `setup->m_cars[i]` / `setup->m_colours[i]` (CRaceSetup members, `this`-based): MATCH.
Cause: `data = this + 8` (CRaceSetup::Data()), so `data->cars[i]` is `(this + 8) + 8 + i*8` where the game
has `this + 0x10 + i*8`. Both fold to the same operands, but the strength reducer creates the loop's
induction pointers in another order (nested base + zero index constant: slot pointer advanced before the car
pointer). Loops 2 and 3 (`2 + i`, `7 + i`) match in either form; all three now use the members.

### 0x109190 (src/vehicle/C_vt_003B1108.cpp), 2 -> MATCH
The matrix diagonal as three `SetRow3(v->m_local.row[n], x, y, z)` calls (a `static __forceinline` helper
taking `CVec4 &row`) instead of nine member stores plus the permuter's pointer copies (`c0`, `tmp1`, `tmp3`).
Plain member stores scored 24: the m_basis load was hoisted above the stores and `lea edi,[esi+0x10]` moved to
the top. Stores through the row reference keep the load below them, keep `[esi+disp]` operands for every
store, and leave the lea where the game has it. The junk pointer locals are gone.

## What did not (recorded in the FUNCTION notes)

### 0x109560
Game: `lea ecx,[tmp]; lea edx,[ebx+0x10]; push ecx`; ours pushes before the lea. Kept: the transpose as the
existing `Mat3Transposed(r)` by-value helper (same 6, replaces the hand-built `rt` + `CMat3(rt)`).
Tried: an out-pointer helper `*Mat3TransposeTo(&rt, r)` as the argument: 170 (whole allocation changes: this
in EDI, a zero register in EBX). Caution: a duplicate-definition compile error left the old DLL in place and
tuscore reported the stale 6; grep the progress log for `built in` / errors after each build.

### 0x11A8F0
The three fields (+0x1390, +0x1430, +0x1440) are floats (0x11B5C0's uses). New forms:
- the +0x1440 store in its natural place after +0x143C: hoisted next to the +0x1430 store (19); VC groups the
  stores of one value, so the game's value is a different temporary at the optimizer level;
- both copies float-typed: one movss value, two adjacent stores (24); the same with the store inside the
  memset's destination argument (24);
- float copy, then an int re-read of +0x1430: a real reload, hoisted (45);
- the four +0x1528 bytes as a loop (int index, unsigned char index, counted pointer walk): all become one
  dword store that is a real barrier; the store stays late but reloads +0x1430 (44).
So the game's value is forwarded (no reload) and still a second int-class temporary defined late. Baseline
form restored (6).

## Rules (proposed, for docs/RULES.md / ltcg-matching.md)

- (f2c) A loop whose strength-reduced pointers advance in another order than the game's, where every loop /
  helper form gives the same score: check the BASE of each array's address. A member reached through a
  sub-object pointer (`data = this + 8; data->cars[i]`) and the same member reached from `this`
  (`setup->m_cars[i]`) fold to one operand but give different induction-pointer orders when the index has no
  constant term (0x17450 CRaceStage::Start 6 -> MATCH; diagnostic: a deliberately wrong index constant
  `cars[2 + i]` gave the game's order).
- (f2c) A run of scalar stores that fills a vector / matrix row by row, where plain member stores let VC
  hoist a later load above them or the permuter's pointer copies were needed: one
  `static __forceinline SetRow3(CVec4 &row, x, y, z)` call per row (0x109190 2 -> MATCH; plain stores 24).
  Candidate: the twin 0x121EB0 CInertiaView::Init (src/traffic/C_vt_003B1188.cpp), which MATCHes with the
  same permuter pointer copies (`c0 = c1 = m_local.row`, `row`, `row2`).
- (f2c, process) After a variant build, check the progress log for a compile error before reading tuscore: a
  failed compile leaves the previous DLL and the old score.

## Merge items

- include/game/eventrequest.h: `CRaceSetup::m_cars` / `m_colours` are declared `[kMaxEventCars]` (8) but the
  set-up holds 12 (SRaceSetupData `cars[12]` / `colours[12]`; CRaceStage::Start reads `m_cars[7 + i]`). Make
  them `[12]` and shrink `pad50` / `pad98`; the header's own TODO says m_08..padB0 are SRaceSetupData.
- src/traffic/C_vt_003B1188.cpp 0x121EB0: try the SetRow3 form to replace the pointer-copy body (keep only if
  it still MATCHes).
- No symbols.csv rows.

## Files changed

- src/game/gameobj.cpp (0x17450 body + note)
- src/vehicle/C_vt_003B1108.cpp (SetRow3 helper; 0x109190 body + note; 0x10A490 diagonal through SetRow3;
  0x109560 uses Mat3Transposed + note)
- src/vehicle/playercarrumble.cpp (0x11A8F0 note only; body as before)

## Follow-ups

- 0x109560: find what makes the game compute the lhs address between `lea ecx,[tmp]` and `push ecx`; only
  this site of 14 Mat3Mul sites has a copy-temporary rhs.
- 0x11A8F0: a source form that gives a forwarded second temporary (`mov ecx,eax`) defined after the +0x152B
  store.
- Other functions using `->Data()` (0x5FB20, 0x5FD30, 0x5FF80 and the Start overrides): where a loop's
  increment order is the only difference, try the `this`-based members.

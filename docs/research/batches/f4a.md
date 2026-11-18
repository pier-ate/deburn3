# f4a (finishing round f4, Fable)

4 MATCH of 5 assigned (4 attempted), 0 lost. +7,206 bytes matched (4525 + 1350 + 1191 + 1140 - the 0x18DA00
791 not attempted for budget).

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x132D10 RegisterTuning | 4525 | 14 -> 0 | MATCH | ~30 probe builds | `TuneFloat` as a macro instead of a `__forceinline` function: 32+ inline expansions move the record parameter EAX -> ECX |
| 0x10D490 Func_10D490 | 1350 | 15 -> 0 | MATCH | 43 builds | `d = FlowPredict(target, 1.0f); d -= m->row[3]` (one-expression helper: 15 -> 8), last arm `f = rng->Float(); f = f * 0.25f;` as two statements (8 -> 0) |
| 0x10CD10 Func_10CD10 | 1191 | 8 -> 0 | MATCH | 13 builds | second, late-folded test of `dp`: `if (!(0.0f > dp) && !(dp < 0.0f)) kind = 2;` |
| 0x117F90 CVehicle::Func_117F90 | 1140 | 14 -> 0 | MATCH | 2 labs + 10 builds | packs: uchar local tested twice before the add (14 -> 8); draft test through one `prog` pointer with two uses (8 -> 0) |
| 0x18DA00 Func_18DA00 | 791 | 19 -> 19 | not-attempted | 0 (diff read only) | budget; see follow-ups |

Per-TU tuscore --cmp against build/agent_f4a/before_*.json: vehiclephysics 1 gained / 0 lost (4/4),
crashprops 2 gained / 0 lost (19/21), playercarrumble 1 gained / 0 lost (38/56), vehicle_001 (includes
vehiclephysics.cpp through harness/vehicle/unregister_standin.inc) 0 changed (15/19). vehiclemodel untouched.
No full progress.py run (the four TUs + vehicle_001 only); no ltcgfull (per the brief).

## What worked (rules)

### 1. 32 inline expansions flip a scratch parameter's register (0x132D10)

The record parameter arrived in ECX (game: EAX) and the racer load was scheduled above the `mov esi,ecx` copy.
Probes (scratch copies of the TU keeping a subset of the 64 `TuneFloat` lines, build/agent_f4a/cut.py):

- a store through the record as the first statement gives the game's instruction order but still ECX;
- (car, record) parameter order: still ECX; no trim loop / no CgsIDToString / no first sprintf: still ECX;
- keeping only N registrations: N <= 31 gives exactly the game's prologue (EAX), N >= 32 gives ECX. The flip
  is at 32 whichever lines are kept (0-30 and 1-31 EAX; 32-63 and 30-63 ECX) and stays at 32 with the
  helper's sprintf removed (one call per helper) or the record use removed from the helper. So it counts
  neither calls nor uses of the parameter: it counts inline expansions of the helper.
- `TuneFloat` as a function-like macro using one `char key[0x80]` of the caller: MATCH (statement macro and
  comma-expression macro both).

Rule: a function that repeats one helper 32 or more times and has only its entry registers wrong: write the
helper as a macro (the original most likely was one). Look-alikes to re-check: other ValueDB registration
functions with long `__forceinline` runs (audio_014's RegisterTuningInline TUNE_F/TUNE_I users, crashprops'
RegisterFloatInl has only 7).

### 2. A second use that folds late keeps a definition where the source has it (0x10CD10, 0x117F90)

VC forward-substitutes a single-use definition into its use. Three faces of that, all fixed by giving the value
a second use that VC only folds AFTER the forwarding decision (an always-true relational pair):

- 0x10CD10: `dp = Dot(); kind = 1; if (!(0 > dp)) kind = 2;` -> the call is forwarded into the compare and
  `mov [kind],1` lands above the call. `if (!(0.0f > dp) && !(dp < 0.0f)) kind = 2;` gives the game's
  `call; xorps; comiss; mov [kind],1; ja; mov [kind],2` (the second test leaves no code; same for NaN).
- 0x117F90 packs: `b + (uchar)(x * 31.0f)` with one use is rewritten `b - (uchar)(x * -31.0f)` (esc262; the
  siblings Pack/PackFull 0x18FE20/0x18FE80 do have that form). `unsigned char thr = (unsigned char)(x * 31.0f);
  if (!(thr < 1) || !(thr >= 1)) pk[0] = (pk[0] & 0xE0) + thr;` keeps `fmul [+31.0]; call _ftol2; and; add`
  (lab build/agent_f4a/neg3.cpp: NuA/NuB/NuH add, an `int` local goes to cvttss2si, `t >= 0` on unsigned folds
  early = sub, `t <= 255` leaves a cmp).
- 0x117F90 draft test: a pointer with two uses of which one folds into an addressing mode
  (`prog = &racer->progress`, then `VIEW(prog)->m_followed` and `prog->TimeSinceMarkC()`): the load uses the
  folded `[racer+0x1198]` and the `add eax,0x10d0` stays at the definition, above the compares.

These always-true tests are not what the programmer wrote (most likely a compiled-out assert or range check on
the value); they are the only forms found that reproduce the code, and they are behaviour-neutral.

### 3. One-expression vector helper (0x10D490)

`row3 + vel * t` written as ONE `_mm_add_ps(row3, _mm_mul_ps(vel, load1(&t)))` expression in a
`__forceinline` helper (`FlowPredict(car, 1.0f)`: the game's odd `* 1.0f` is a parameter) loads the position
row after the product and lets the caller's `d -= m->row[3]` operand load early, as the game does. Header
operators / Vec4Add / Vec4Sub in 9 arrangements stayed 15-29; the helper with a `CVec4 r(row3)` copy first 172.

### 4. x87 result scaled in its own statement (0x10D490)

`float f = rng->Float(); f = f * 0.25f; if (steer > 0.0f) ...` puts the `fmul` after the following
`movss/comiss` (game); `float f = rng->Float() * 0.25f;` multiplies at once. (`/ 4.0f`, `*=`, a steer local: no
change; if/else arms 45-59.)

## Helper-call changes (for the full-link check)

- src/physics/vehiclephysics.cpp: the TU-local `static __forceinline TuneFloat` function is gone (now a macro);
  it never had an out-of-line copy. No change to which game functions are called.
- src/vehicle/crashprops.cpp: new TU-local `static __forceinline FlowPredict` (intrinsics only, calls nothing)
  used once in 0x10D490, replacing header `CVec4::operator*(float)` + `operator+=` expansions there; the
  `operator-=` use stays. No out-of-line helper gains or loses a call site (all were inline expansions).
- src/vehicle/playercarrumble.cpp: none.

## Merge items

- docs/RULES.md, one line (f4): "32+ expansions of one `__forceinline` helper in a function move a scratch
  parameter EAX -> ECX: make the helper a macro (0x132D10 14 -> MATCH). A single-use value VC forwards into its
  use (call into a compare: store hoisted above the call, 0x10CD10; `b + (uchar)(x*K)` -> `b - (uchar)(x*-K)`,
  0x117F90; `add reg,off` sunk to the call, 0x117F90) keeps its place with a second use that folds late:
  `if (!(0 > dp) && !(dp < 0))`, `if (!(t < 1) || !(t >= 1))`, one pointer used for a field and a call.
  `a + b * t` as one intrinsic expression in a helper orders the loads (0x10D490); an x87 call result scaled
  in its own statement puts the fmul after the next compare (0x10D490)."
- docs/research/ltcg-matching.md: new section "f4a" from "What worked" above.
- config/symbols.csv: no new addresses. 0x00132D10 is listed as `CVehicleTuning::Register,this=eax car=ebx`;
  the source name is the free function RegisterTuning(record, car) (either is consistent with the code).
- PROGRESS.md: f4a 4 MATCH (0x132D10, 0x10D490, 0x10CD10, 0x117F90), 0 lost.

## Files changed

- src/physics/vehiclephysics.cpp
- src/vehicle/crashprops.cpp
- src/vehicle/playercarrumble.cpp
- docs/research/batches/f4a.md
- (include/vehicle/vehiclesim.h was edited for a probe and restored to its original text.)

Scratch kept in build/agent_f4a/ (before_*.json, cut.py, kx.sh, kd.sh, neg2.cpp, neg3.cpp + logs).
Process note: one read-only `git status --short` was run by mistake at the end (no other git command).

## Follow-ups

- 0x18DA00 (19, not attempted): the diff is the esc585 picture (first block's scratch picks rotated by one;
  the second block's `mov eax,edx` pointer copy missing, and ours loads `[eax+0x158c]` before the 1.0 constant).
  Both blocks apply the same window test as 0x117F90's draft test (`0 > f->m_158c`, `f->m_10dc > f->m_158c +
  K`), so try rule 2 there: a second, late-folded use of `f` (or of the m_50 pointer in the first block) rather
  than another copy local, which VC forwards.
- Rule 2 candidates elsewhere: NONMATCHING functions whose only rows are a store hoisted above a call, an
  `add`/`sub` flip after `_ftol2`, or an `add reg,imm` / `lea` placed at the use instead of the definition
  (tools/storescan.py --mode moved, tools/ptrcopy.py rows).
- Rule 1 candidates: functions with >= 32 expansions of one forceinline helper and a wrong entry register
  (tools/mixconv.py / conv verdict rows in registration-style functions).

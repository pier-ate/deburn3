# f2a: audio finishers (0x137F50, 0x1434E0, 0x149DB0, 0x149510)

Result: 0 MATCH of 3 attacked (4 assigned; 0x149DB0 only re-read), 0 lost. `tools/tuscore.py --cmp` against the
baselines taken at the start: audio_014 40/53 score 0, vehicleaudio 20/25 score 0, 0 changed in both. Source and
harness differ from the start only in four NONMATCHING annotations. About 95 tool calls, about 150 builds
(tools/variants.py + three driver probes + one escprune run).

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x137F50 CVehicleAudioSet::Init | 13073 | 6 -> 6 | NONMATCHING | escprune (every driver escape entry alone) | no entry moves the db load behind the mulss |
| 0x1434E0 CAudioGame1A90::Init | 10772 | 6 -> 6 | NONMATCHING | 13 semantic probes + 2 driver probes | db load is anchored to the lea/spill stream; non-/GL definition of g_valueDB = unescaped |
| 0x149DB0 EngineListenerResponse | 554 | 6 -> 6 | NONMATCHING | 0 (read only) | f1a's lists stand |
| 0x149510 CVehicleSoundBank::Play | 529 | 2 -> 2 | NONMATCHING | 121 variants (5 batches) | residue reduced to one register choice (1.0 in XMM1), mechanism below |

## What is new (measured)

### 1. 0x149510: the whole residue is the register of one constant
Game tail: `xmm1 = 1.0` at the top of the block, ..., `bc = 0.35 (xmm0)`, `xmm0 = 0.9`, `a0 = xmm1`,
`xmm1 = 0.1`, the two int stores, `b4 = xmm0`, `xorps xmm0`, `b8`, `bc = xmm1`. Ours: `xmm1 = 0.1` at the top,
`xmm0 = 1.0`, `a0 = xmm0`, `xmm0 = 0.9`, ints, `b4`, ...
Both are the same rule applied to another register assignment:
- stores keep their source order (a0, ints, b4, b8, bc in both);
- every constant load sits at the earliest row where its register is free (ours: 0.1 in XMM1 goes to the block
  top, 1.0 in XMM0 right after the 0.35 store, 0.9 after the a0 store; game: 1.0 in XMM1 at the top, 0.9 in
  XMM0 right after the 0.35 store, 0.1 in XMM1 right after the a0 store).
So the only difference is that the game's 1.0 has XMM1. Ours gives a constant XMM1 only when its live range
overlaps another live XMM0 value at allocation time (0.1 overlaps the zero that stays live for f08..f20).
Confirmed by probe: `fa0 = 1.0f` written after `fb8 = 0.0f` (zero live) loads 1.0 into XMM1 at the block top,
exactly the game's row, but then the store is late (16). A store through a pointer set before the select
(`float *one = &r->fa0; float sel = ...; *one = 1.0f; r->fa8 = sel;`) also gives XMM1 at the top, with the
store early (10). The game has the store in the natural place and XMM1, i.e. at allocation time its 1.0
overlapped the 0.35 or the 0.9 in XMM0. No source form found that makes a literal's range overlap its
neighbour's: literals have no evaluation point of their own (named float locals, helper parameters and a
`float sel` local all forward into the store).

Tried, all 2 unless noted: one `Tun *` struct pointer for the whole first group, for the t[]/fa0/int part, or
with the overrides through a second cast, each with fa0 at 5 positions (15 builds: 2 / 5 / 8 / 17 by fa0's
position only, the pointer form never matters); `SetEnv(p, 0.9f, 0.0f, 0.1f)` as a forceinline or plain inline
helper holding fa0 + ints + the three overrides, parameters in two orders, with 1.0 as a first or last
parameter; the same with plain int stores 14; a defaults helper for the whole first group + plain overrides 29;
named float locals for 0.9 / 0.1 declared before fa0; `float sel` before fa0 with the fa8 store after;
`sel` stored late 18; if-form select 5; a dead plain `fa0 = 1.0f` at 5 positions x final store plain / `t[-5]`
x ints through `ic` / plain (20 builds: 2 after the select, 144-153 before it because `this` moves to EBP);
fa0 at every position of the tail x the int pair at every position, `ic` and plain (70 builds, none below 2).

### 2. 0x1434E0: the db load does not follow the stores
Semantic probes (they change the code; scratch only): an extra int store before the Small group, after
crashSmall[5] or after the horn ints leaves `mov edi,[g_valueDB]` right after `mov [esp+0x40],eax` in all three
(score 82 = the extra instruction); 0.8 moved from crashSmall[5] to crashSmall[4] makes the XMM4 store land in
front of the GROUP load (`mov ecx,[group]`) instead of in front of the db load (16); crashLarge[0] = 0.8
renumbers the XMM registers and still leaves the load before the 0x8C store (18). So the two loads (group, db)
sit at fixed rows of the lea/spill stream (after the 3rd and 4th pair) and the XMM4 store is the instruction
with two places, as f1a said; what decides between "store, load" (game) and "load, store" (ours) is not the
number or order of the instructions in front.

Driver probes:
- g_valueDB defined in an object compiled without /GL (harness .nogl.cpp, removed again): the same code as the
  unescaped /GL definition (6, 0 changed in the TU). A native definition is not an escape.
- g_valueDB escaped in the driver: 135, and no other function of audio_014 changes (40/53 either way).
- vehicleaudio's driver escapes g_valueDB and needs it: without the entry 0x13B480 CEngineLayers::Clear
  (10 KB) loses its MATCH and 0x137F50 goes 6 -> 21. In audio_014 the first two registration blocks need the
  global unescaped. One escape status for g_valueDB does not fit both TUs, although both functions are the same
  kind of code; this contradiction is the best lead left (see Follow-ups).

### 3. 0x137F50: no escape entry is the lever
`tools/escprune.py audio/vehicleaudio.cpp` (fresh run, build/agent_f2a/escprune_va.tsv): dropping g_valueDB 21
(loses 0x13B480), g_soundMiscCfg 44, g_soundMiscGroup 44, g_soundSurfaceCfg 25, g_vehicleSoundMasterScale 8;
all other entries neutral for this function. Nothing puts the db load behind the mulss.

### 4. Common shape of 0x137F50 and 0x1434E0
In both, the game has an SSE instruction (`mulss xmm0,[vol]` / `movss [esi+0x8c],xmm4`) first and the integer
load of g_valueDB second; ours has the load first. Both stay in the esc579 skip class.

## Rules (coordinator's call)
- (f2a) In a straight-line run of constant float stores the stores keep source order and every constant load is
  emitted at the earliest row where its XMM register is free; the visible "which constant is hoisted" residue
  is therefore a register-assignment difference, not a scheduling one. A constant gets XMM1 only if its range
  overlaps another live XMM0 value when registers are assigned (0x149510: the zero kept for later stores gives
  0.1 XMM1; the game's 1.0 has XMM1 with no overlap our source can express). Position sweeps cannot fix such a
  residue (121 variants).
- (f2a) A harness global defined in a .nogl.cpp object behaves like an unescaped /GL global for load scheduling
  (0x1434E0); it is not a substitute for a driver escape.

## Merge items / split corrections / symbols
None.

## Files changed
- src/audio/audio_014.cpp: NONMATCHING annotations of 0x1434E0, 0x149DB0, 0x149510 (notes only).
- src/audio/vehicleaudio.cpp: NONMATCHING annotation of 0x137F50 (note only).
- docs/research/batches/f2a.md (this file).
- harness/audio/audio_014.drv.cpp was edited for two probes and restored to its original text; the probe file
  harness/audio/audio_014.vdb.nogl.cpp was deleted.
- Scratch under build/agent_f2a/: generators genplay*.py / geninit.py, show.py (mismatch rows of one function
  from a variants .out file; the diff precedes its header line), near.py (image dwords in an address range,
  classed immediate / memory operand), variant logs, escprune_va.tsv.

## Follow-ups
- The g_valueDB contradiction: vehicleaudio needs the escape, audio_014's blocks 1 and 2 need none, block 3
  matches f1a's escaped probe. Worth one focused experiment on what else distinguishes the TUs' views of the
  global (vehicleaudio's is initialised `= &g_valueDBObj`, audio_014's is uninitialised; vehicleaudio's cfg /
  group pointers are escaped too, audio_014's are not): build audio_014 with vehicleaudio's exact set-up
  (initialised g_valueDB + escaped g_trafficCfgPath/g_trafficGroup/g_boostCfgPath/g_boostGroup) and the plain
  source without the AssignRef on m_0c/m_08. Not run here (budget).
- 0x149510: the remaining question is what makes the game's 1.0 overlap an XMM0 value. Not tried: the tuning
  block as a member function of a sub-object class compiled out of line in another TU and inlined by LTCG
  (different IL order of the stores), and the select written with the 1.0 as one arm's operand.
- Do not repeat for 0x149510: pointer / struct-view forms, helper shapes, constants as parameters or locals,
  dead stores, position sweeps of fa0 and the int pair.

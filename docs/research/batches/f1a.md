# f1a: audio_014 finisher (0x1434E0 Init, 0x149DB0 EngineListenerResponse)

Result: 0 MATCH of 2 attempted (2 assigned), 0 lost (`tools/tuscore.py --cmp` against the baseline taken at the
start: 40/53 score 0, 0 changed, 0 gained, 0 lost). Both functions stay at 6. `src/audio/audio_014.cpp` differs
from the start only in the two NONMATCHING annotations. About 95 tool calls, about 150 builds (95 variants
through tools/variants.py, the rest scratch probes).

| va | size | status | before -> after | attempts | note |
|---|---|---|---|---|---|
| 0x1434E0 CAudioGame1A90::Init | 10772 | NONMATCHING | 6 -> 6 | 66 variants + 9 probes | one harness-only probe reproduces the block (not kept, see below) |
| 0x149DB0 EngineListenerResponse | 554 | NONMATCHING | 6 -> 6 | 39 variants + 7 probes | every copy form compiles to the same code |

## What is new (mechanism findings, all measured)

### 1. Both residues are deterministic per function: no context lever
- Object order in the harness link (src first, driver first, stand-ins first, stand-ins in the middle): both
  functions unchanged (12 with vel x,y,z / 6).
- Position of the function in the TU (EngineListenerResponse moved to the end, Init moved to the end, both):
  unchanged.
- `/G5` and `/GB` instead of `/G6`: the same code for both functions. `/G7`: 14 and 2209 (not the game's tuning).
So the difference is in what the back end sees of the function itself, not in the harness context.

### 2. 0x1434E0: the load is fixed, the 0x8C store is what moves
In every variant the first horn registration's `mov edi,[g_valueDB]` sits right after `mov [esp+0x40],eax`
(the spill of `&crashSmall[3]`). The game has `movss [esi+0x8c],xmm4` between those two; ours has it one row
later (natural store) or four rows earlier (store through a pointer / AssignRef / a pointer-returning helper:
score 8). The earlier reports described this as "the load is one row early"; the store is the instruction
with two reachable positions, and the game's is between them.

### 3. 0x1434E0: an alias pin reproduces the game's block exactly, but it is not the game's mechanism
Probe (scratch copies of the TU and the driver, nothing kept):
- `void *volatile harness_escape_vdb[] = {&g_valueDB};` in the driver (g_valueDB address-taken): the load can
  no longer cross stores through `this`. With the unchanged source it lands after the last default store
  (score 135).
- The same plus the first horn registration reading `CValueDB *dbh = g_valueDB;` right after
  `v->crashSmall[5] = 0.8f;`: the crash/horn block is the game's, instruction for instruction
  (`movss [esi+0x8c],xmm4; mov edi,[g_valueDB]; lea eax,[esi+0x88]`). Without the escape the same local changes
  nothing (6), as w8a found: an unescaped global's load has no position of its own.
- But the first two registration blocks (Sound/Traffic at +0x74, Sound/Boost at +0xB38) then break: the game
  loads cfg, group and db ABOVE the default stores there (`mov eax,[cfg]; mov ecx,[group]; mov edi,[db]`,
  then the stores), which an address-taken g_valueDB only allows if the source read it before the stores.
  With pinned reads in all three blocks the score is 15 (the three loads come out edi, eax, ecx instead of
  eax, ecx, edi); with cfg/group escaped and read first as well 123.
- The game never takes g_valueDB's address: 992 memory operands on 0x4A1E94 in the image, no `push imm` /
  `mov reg,imm` and no data pointer (build/agent_f1a/addrtaken.py). It is also not a g_game member (g_game is
  0x4A71A0; the "= g_game+0x83E0" comment in include/core/valuedb.h is wrong).
Conclusion: the pin emulates the result in one block, contradicts the other two, and is not backed by the
binary. Not kept. It is still the only construct found in three escalations that produces the game's rows, so
the game's back end had some ordering constraint "0x8C store before the db load" that ours lacks.

### 4. 0x1434E0: what does not reach the tie (all 6 unless noted)
- The inlined helper's parameter order: 24 orders of (name, group, var, cfg) and 8 positions of tag/type. Only
  cfg-before-group changes code (412: cfg and group swap EAX/ECX). The position of name, var, tag and type is
  invisible, so the argument temps of constants and of `&v->field` are not instructions at that point.
- The registry pointer as a parameter (`&g_valueDB->m_registry` first; last or in the middle 222: registers
  change), db as a parameter, `&g_valueDB->m_registry` as one expression, two helper levels as the real
  RegisterFloat -> Register (6; with the registry re-read in the outer level 837).
- crashSmall[5] store forms: value-returning helper 6, pointer-returning helper 8, pointer local 8,
  `(&v->crashSmall[4])[1]` 6, chained `[4] = [3] = 0.6f` 6 (`[3] = [4] = 0.6f` 12), [5] first 36, reversed 52,
  `float *cs = v->crashSmall` 1679.
- Order of the default groups: the four int stores (all or 1-3 of them) before or after the Small group 12-14
  (the int stores move, the load does not), horn floats first 182, after Small 137, Large first 71.

### 5. 0x149DB0: the copy form is irrelevant, the rest of the block decides
With vel written x,y,z (the game's output order) all of these give the same 12 (the pos and dir copies load
`movss xmm0,[esp+0x10]` one int load early): memcpy into the temp, declare-then-assign, one scoped temp per
vector, CVec4s declared first (either order), a by-reference helper with an inner temp, a by-value getter, a
derived CVec4 with a CVec3f ctor (by value and by reference), a three-float ctor, `Set3(o, x, y, z)`, an
int-typed temp, `float t[3]`, `CVec4 d(_mm_sub_ps(..))`, d declared first, the source position or listenerPos
read into a local first. Worse: Set3 storing z,y,x 59 / x,z,y 38 / y,x,z 33, a by-value CVec4-returning
helper 118, per-field int loads 69, pointer locals for the listener vectors 35-113, d computed after the pos
or dir copy 62/53, `d -= listenerPos` 127, m_speed read first 41.
Probes that show what the schedule depends on (scratch only, they change the code):
- a call right after the vel copy (block ends there): the pos copy takes the game's order (y and z loaded
  before the first movss), the rest differs;
- no vel copy, no dir copy, swapped subtract operands, no Length: each re-orders the pos copy.
So the tie between `movss xmm0,[esp+0x10]` and the next int load in the pos/dir copies is decided by the
length of the dependency chains down to the NormaliseFast call (register reuse of EAX/ECX/EDX links the three
copies into one chain; writing vel x,z,y or y,x,z lengthens the int side by one float pair, which is why those
two orders fix pos and dir). The game's code has the same instructions and therefore the same chains, yet
picks the other side of the tie; nothing in the source of the copies changes that.

### 6. Shared pattern
In both functions ours emits the instruction that comes LATER in source order first (the db load before the
0x8C store; the float reload before the remaining int loads of the struct copy), and the game keeps source
order at that point. No source form, helper boundary, argument order, object order or tuning flag moves it.

## Rules (for RULES.md / ltcg-matching.md, coordinator's call)
- (f1a) A load of a global whose address is never taken has no position of its own in a call-free block: a
  local read placed anywhere compiles to the same code. Taking the global's address in the driver pins the
  load at its source position between stores through pointers (0x1434E0: 135 pinned after the last store,
  exact block with the read after crashSmall[5]). Use it only when the game's image shows the address taken
  (`build/agent_f1a/addrtaken.py 0x<va>`: immediates or data pointers); here it does not.
- (f1a) Parameter order of a forceinline helper only matters between parameters whose arguments are loads
  (cfg/group: 412 when swapped); constants and `&obj->field` arguments can sit anywhere (32 orders, 0x1434E0).
- (f1a) A CVec3f -> CVec4 copy compiles to the same code through 14 source forms (0x149DB0); do not spend
  variants on the form.

## Split corrections / symbols
None. Header note (merge item): include/core/valuedb.h line 101 says `0x004A1E94 (= g_game+0x83E0)`; g_game is
at 0x4A71A0, so g_valueDB is a standalone global. Comment only.

## Files changed
- src/audio/audio_014.cpp: the NONMATCHING annotations of 0x1434E0 and 0x149DB0 (tried lists). No code change.
- docs/research/batches/f1a.md (this file).
- Scratch kept under build/agent_f1a/: generators (genel.py, geninit*.py), probes (probe.py, probe2.py =
  the alias-pin probe, probe3.py), addrtaken.py, h2.sh/h3.sh, variant logs. Scratch TU copies, their
  build/harness directories and this batch's build/variants outputs were deleted.

## Follow-ups
- Both residues look like one back-end property (source order kept on a tie) that our build does not show for
  these two blocks. A decisive experiment needs the scheduler's rule, not more variants: a 30-line toy with
  the EngineListenerResponse copy block (three 12-byte copies sharing one temp slot, then a float tail)
  reproduces the tie and compiles in a second; fit which chain lengths flip it.
- 0x137F50 CVehicleAudioSet::Init (vehicleaudio, 13073 bytes, score 6, esc579 skip class) is the same kind
  of registration function; check whether its residue is also a store one row from a hoisted global load. If
  so the three share one cause and a fix for one is worth 24 KB.
- Do not repeat: component orders, AssignRef grids, store-position sweeps, helper shapes, parameter orders,
  group orders, permuter runs (about 1,350 variants in total over w7b, w8a and f1a).

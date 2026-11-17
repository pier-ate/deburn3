# w1c: audio/vehicleaudio, audio/audio_014, world/trafficmodels (wave 1, Opus escalation)

Result: no new MATCH. No source change kept (every experiment reverted; `tuscore --cmp` after each revert: 0 changed,
0 lost for audio_014 and vehicleaudio; world/trafficmodels.cpp was never edited). The session found one
measured fact about 0x1434E0 and ruled out several levers. Stopped at the turn limit (the tool environment
backgrounded every call after 1 s, so each build cost about three calls).

## Functions

| va | size | score before -> after | status | note |
|---|---|---|---|---|
| 0x137F50 CVehicleAudioSet::Init | 13073 | 6 -> 6 | NONMATCHING, skipped | esc579 SKIP CLASS (RULES.md); not retried |
| 0x1434E0 CAudioGame1A90::Init | 10772 | 3480 -> 3480 | NONMATCHING | `this` EAX in the game, stack in ours; see below |
| 0x13B480 CEngineLayers::Clear | 10037 | 931 -> 931 | NONMATCHING | zero-register/memset shape, see below |
| 0x1A13F0 CB3TrafficSystem::UpdateLoad | 2547 | 716 -> 716 in src (permuter 650, not applied) | NONMATCHING | list-loop register homes |
| 0x1A3470 StepLaneSpan | 1151 | 170 | looked at, not edited | convention now agrees (span in EAX); left is stack-slot/frame layout of point/nextPoint/pos/hi |
| everything else listed in scores.tsv for the three TUs | | unchanged | not attempted | all have long earlier-attempt notes |

## Findings

### 0x1434E0 Init: when `this` arrives on the stack (measured)
Gated the inlined registrations with `if (__COUNTER__ < N)` inside the TUNE_F/TUNE_I macros (scratch edit):
- N = 0..2: `this` arrives in EAX and is copied (`mov esi,eax`), as in the game.
- N = 3: stack. N >= 5 up to the real 44: stack. At N = 3 the zero constant is not yet hoisted into EBX (byte stores are
  `mov byte ptr [esi+0x1d],0`, slot search has no `cmovge`), so the flip is not "zero takes the fourth register".
- Not the cause (each left the stack arrival and the score unchanged): the 16-slot loop (outlined into a noinline
  helper), the cfg temp (every use of `g_trafficCfgPath` read volatile; `IsFileEnabled(cfg)` vs the global), the five
  TUNE_OUT RegisterFloat calls (removed), the chained `a = b = c = d = 1.0f` stores (written as eight separate
  ascending statements: code identical, the compiler keeps its descending order and the shared `this+0x10` temp).
- Observation: in the game the first registration's `lea eax,[esi+0x10]` is recomputed late; ours keeps `this+0x10` in
  a register (EBP/EBX) from the 1.0f stores through the first expansions. Separate statements did not change that.
Lead for the next attempt: a per-expansion count threshold (2 -> 3 inline registrations) points at a pre-allocation
convention heuristic that counts calls the parameter is live across; try reducing the calls `this` is live across
(e.g. registrations through a helper that takes `v` only for the var address) rather than register pressure tweaks.

### 0x13B480 Clear: zeroing
The game zeroes with three distinct zero registers: `xor ecx,ecx` + six direct `[eax+0xc..0x20]` stores (voices), then
`xor edx,edx; mov ecx,eax; [ecx],[ecx+4],[ecx+8]` (sounds), then EBX for `m_bank`. Ours (memset x2) shares ECX and emits
`lea edx,[eax+0xc]` for the voices. Tried this session: voices as an index loop + sounds memset (948: zero merged with
EBX, voices direct but sounds copy gone), voices index loop + sounds pointer loop `for (CSound **s = m_sounds; s < m_sounds + 3; s++)`
(994: not unrolled, a real loop). Original memsets (931) restored. Not tried: both as separate explicit statements, or one
of them through a struct-zero assignment.

### 0x1A13F0 UpdateLoad
Per-list loops (eight copies): the game has i=ECX, count=EDX then EDI, temp index EDI; ours i=EDI, count=ECX. Per-function
permuter (8 workers, 300 s before I stopped it at the coordinator's request): 716 -> 650 (best `swap_adjacent+merge_locals`,
earlier `dp`: 658/652). Its best.cpp is under build/permuter/world__trafficmodels__0x1a13f0/best.cpp; not applied (a
lower NONMATCHING score does not gain a MATCH; run `tools/permuter.py world/trafficmodels 0x1A13F0 --apply` if wanted).

## Merge items
- None for headers. Suggested RULES.md line (evidence above): (w1c) `this` of CAudioGame1A90::Init 0x1434E0 flips from
  EAX to stack between 2 and 3 inlined registrations in the same body; none of loop shape, cfg temp, TUNE_OUT calls or
  chained stores changes it.
- No symbols.csv rows.

## Files changed
- docs/research/batches/w1c.md only. src/audio/audio_014.cpp, src/audio/vehicleaudio.cpp were edited and fully reverted
  (their text equals the start state; verified by score comparison). Scratch (build/agent_w1c, build/harness/harness__world__trafficmodels.drv)
  deleted. The harness.py call on a bare driver file (harness/world/trafficmodels.drv.cpp) fails to link: use progress.py.

## Follow-ups
- 0x1434E0: bisect the convention flip at N = 3 with a smaller probe (a copy of the function in a scratch TU), then look
  at what in the third expansion adds a call `this` is live across.
- 0x13B480: try explicit per-element statements and a struct-zero assignment for the voices.

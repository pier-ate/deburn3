# Matching notes: src/audio/vehicleaudio.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Explicit zeros in the game's order. g_numVehicleCfgs is defined here, not in another file: with the definition elsewhere the
whole-program link schedules the entry of Clear 0x13B480 differently (9 -> 0).

The surface byte of a wheel record (+0xB0) as the game declares it: an 8-bit bitfield (esc557; w19c: the switch in
0x13DE10 reads it the same way, `movzx; and 0xff`).

## 0x00136C50 CVehicleAudio::UpdateGearSound

(q31x) The initialised globals 0x3EC07C-0x3EC228 stand in the game's order from here on: the compiler lays them out as defined.

## 0x00137600 VehicleAudioFunc137600

`float t = level * 3.3333332008785725;`
esc62: the game's double (0x3B1D60), not 10/3

## 0x00137D90 CVehicleAudio::UpdateVoiceC

The game calls the audio engine's plain constructor out of line here (CgsSoundParams, 0x1CD180,
this=EAX) and expands the inline CSoundParams() in UpdateVoiceD below (esc39).
FUNCTION: 0x00137d90
Moves the voice of the loop with the car, or stops it once it has finished (this=ECX, racer=EAX).
esc78: three guard clauses with the SetParams path falling off the end; the null exit shares that
fall-off epilogue (the nested if/else form sent it to the `m_voiceC = 0` epilogue instead).

## 0x00137F50 CVehicleAudioSet::Init

FUNCTION: 0x00137f50 (i3a 6 -> 0 without a source change: g_valueDB is a native definition in the harness and no longer escaped,
like g_soundMiscCfg and the other never-written strings. Before that, f2a 6 (docs/research/batches/f2a.md): fresh escprune of the driver, each entry dropped alone: g_valueDB 21 (and 0x13B480 loses its MATCH), g_soundMiscCfg 44, g_soundMiscGroup 44, g_soundSurfaceCfg 25, g_vehicleSoundMasterScale 8, every other entry neutral; no entry moves the db load behind the mulss. Same class as 0x1434E0 (an integer global load one row early against an SSE instruction); w21b: twin 0x13B480 (CEngineLayers::Clear, MATCH) uses the same RegisterFloatInline form but has no product between registrations, so it does not show the master-gain tie (one row moved: `mov ebp,[g_valueDB]` before/after the mulss); esc579 SKIP CLASS (scheduler latency fill, RULES.md esc579): the product inside a TU-local helper copy before/after its db load (12 / 600+ rows), as a comma expression in the next registration's cfg/group/var argument (6 each), permuter 900 s: 6; 2 diff lines of 4200: the g_valueDB load (mov ebp,[0x4A1E94]) sits after the mulss of the master-gain scale in the game but before it here; tried: volatile master scale, volatile cfg volume (flips the mulss operand), volatile g_valueDB load in the helper (58 lines), sv44_03: `*=`, a gain local, no db local in the helper (all neutral, score 6); sv68_06: hash before the db load in the helper (624), unescaping g_vehicleSoundMasterScale in the driver (8), scale copy local (6); suspect: scheduler tie-break, maybe the escape/alias status of g_vehicleSoundMasterScale in the harness; esc370: a `float *gain` pointer for the register and the product (6), a block-scoped copy of the volume before the product (6), the next registration's group/cfg read into locals before the product (worse); possible lead: g_valueDB is the g_game+0x83E0 member in the game but a separate pointer global here; best score 6; fixed: CEngineDecel pointer local for the player loop (IV base), CVoice ** local for the AI zero stores, unescaped mark globals (cmp hoists), type-before-var entry stores, while-form free-slot search)
Clears the player and AI voice sets, fills in the default surface curves and registers every tuning
value of the vehicle sounds with the ValueDB (Sound/Misc.cfg, Sound/Surface.cfg). this=EDI.

## 0x0013B270 UpdateRacerSounds

FUNCTION: 0x0013b270
h1h 36 -> MATCH: the clamp writes its own variable (three arms, `t = speed` last) instead of clamping t in place, which
had crossed XMM0/XMM1 through the whole function; store order load / layer / volume.
esc671 / esc395: the range test is `!(Abs(hi - lo) <= K)` (`comiss K,[abs]; jae`; `K < Abs()` differs for a NaN
range); the boost factor is split at `* 0.5f`; Set's racer argument is re-read from g_raceState.racers[i].
Updates every racer's engine voice, then drives its sound slot with a volume, the engine load and a layer scale
derived from the car's speed between 60% and 85% of its top speed. set = &g_vehicleAudioMgr.m_set.

`if (!(Abs(hi - lo) <= g_k384208)) {`
esc671: the game's `comiss K,[abs]; jae` (a NaN range enters)

## 0x0013B480 CEngineLayers::Clear

FUNCTION: 0x0013b480 (w5a MATCH 931 -> 0: the voices and sounds are cleared by two counted pointer-increment loops
(n = 6, n = 3; fully unrolled, each with its own zero register, as CEngineLayers::Load clears m_state), not memset
or index loops; the registrations are the shared RegisterFloatInline form (a cached entry-array local was wrong))
Empties the engine layers (voices, sounds, bank), restarts the sample-start generator and, the first time, registers
the skid-layer tuning (Sound/Skids.cfg) with the ValueDB. The first 27 registrations are expanded inline.

## 0x0013DBC0 CEngineLayers::Load

FUNCTION: 0x0013dbc0 (esc302 MATCH: the sound loop increments cfg then sound as separate statements
(fixes the ESI/EDI swap), and the state is cleared by two pointer-increment loops of 4 and 6 (fully
unrolled: ebp-direct stores, then a lea'd base with its own zero); memset forms gave 20-29)
Loads the generic bank, takes six voices and looks up the three layer sounds (this on the stack).

## 0x0013DCA0 CEngineLayers::Update

FUNCTION: 0x0013dca0
h1h 199 -> MATCH: assigned `pos[2]` elements instead of two initialised CVec4 locals; both side products taken into
their own CVec4 first (their scale temps are stored early and keep distinct stack slots); an initialised
`wheels[2][2]` indexed by the swap byte; `grounded` is UpdateLayerGroup's last parameter (evaluated first).
Positions the two wheel-pair groups of the car at +-3 across and updates the layer voices of each
(this=EBX, racer=EDI).

Lookup of a one-segment piecewise-linear curve (x0, y0, x1, y1) at `level`.
esc464: the game indexes the curve table (base in EBP) by curve and point, [ebp + (k*2 + j)*8],
instead of folding a curve pointer: the curve index is a parameter, not a pre-added pointer.

`struct SLayerCfgSides { CgsID id; SLayerSide side[2]; };`
forward, backward (m30s an array). m21s: CEngineLayerCfg with its curves typed (TODO(header): merge)

## 0x0013DE10 UpdateLayerGroup

FUNCTION: 0x0013de10 (MATCH m30s 50 -> 0: m21s's scratch form (1) and a never-run copy of BOTH curve helpers in front of the arms (rule 185),
which turns the last `lea`. History: m21s 56 -> 50: IsPlaying asked in each arm (0x13E3A4), typed config record; m5s 66 -> 56: the row byte goes through a short (`movsx ax,[m]; movsx ecx,ax`, the game's
`mov al,[m]; movsx ecx,al`: same length, so the later alignment agrees). Volatile byte reads in four types 66, equal arms on the byte
66-117, the 2^-16 constant in a local or in equal arms before the call 66. i7a 76 -> 66: the sample rate is added to the pitch in each arm (rate's slot). The row byte:
45 forms (char / bit-field / struct / full path / reference parameters) all 66; the 2^-16 constant before the call only with a
volatile read, which moves the level's reload after SetParams (same count), so not used; an index-based table 363. i5a 545 -> 76, all registers now the game's: the harness links the real IsPlaying (a leaf
that keeps XMM), the result of each inlined curve helper goes through its own local, the slip scale is a helper with two
returns, the generator steps in an inlined helper, and the side pointer itself walks the table. Left: the row byte is
`mov al,[m]; movsx ecx,al` (ours one movsx; 24 forms; `(short)(signed char)` gives two loads, 66, but not the game's), the
2^-16 constant is loaded before the IsPlaying call, the rate's stack slot, one store order. Older notes:
i2a 552 -> 545: `level` before the sign; about 500 forms in a micro harness
(build/agent_i2a/m13de.py) moved it by 2% only, so its loop structure is what is wrong. h11a 569 -> 552, and the MATCH_VOLATILE on noKind is gone: the clamps, the slip limit and the
position copy as inlined helpers, the priority as if / else, the row index in an int, a pointer to the layer's voice; w60d (no change, 569; tried: the config table as an overlay `struct { CgsID id; SLayerCurve c[4]; }` walked with `cfg++` and `p = cfg->c` (the IV base stays at p + 0x28, ours EBX; code identical to the m_cfg char-array form); the game's EBP base is exactly &cfg[i].m_cfg with unbiased [ebp + k*8] offsets, EBX = layers loaded in the prologue); w52h (no change, 569; tried: `v *= K; v *= sign` (identical code), the +0xB3 test through a bool member of CEngineWheelSurface (ours still `mov bl,[ecx+0xb3]; test bl,bl` where the game has `cmp byte ptr [ecx+0xb3],0`: the game's EBX is taken by `layers`, ours has it free), `params.m_pos = *(const CVec3f *)pos` (576); the game's EBX = layers / EBP = p / ESI = voices / pos in memory is the web-weight order, see w49e); w49e (no change, 569): regwebs.py shows the game's p web (EBP, the config pointer) at w=672 = 42 refs against ours 336 = 28 (the row-indexed curves: the game addresses `[edx+ebp+0x10]` / `[ebp+esi*8+0x18]` with the row index kept, ours folds `lea ecx,[ebx+edx*8-0x18]` into a pointer) and layers' web (EBX, w=57, loaded at entry) loses the 4th callee-saved register to `pos` in ours; the game never enregisters pos (one `mov eax,[esp+0xa0]` per iteration), the loop counter is [esp+0x28]=3 and `side + i` a memory induction ([esp+0x1c]++). Tried: index-based `p = (char *)g_engineLayerCfg + i * 0x48 + 8` 623; CurveAt over a flat point array (`pt[k + j]`, k = 2 * row) 581; both reverted. Also: RwSoundSetCallback's stand-in conv line is DIFF(stack?) (game reads two stack args, ours one): not the cause of the register homes; the game keeps layers in EBX and the config pointer in EBP with the zero constant in XMM4, ours has layers in memory, cfg in EBX and zero in XMM2, so every XMM/GPR home differs; tried: separate turn/radian products, volatile noKind (reloads it in the loop like the game))
w19c 587 -> 569: the pitch curves are CurveAt(p + 1, row) / CurveAt(p + 3, row) (the game folds the +1/+3 curve into the
displacement, `[edx+ebp+0x10]`; `1 + row` indexed gave `inc; shl` first: 587 -> 579), the switch reads the byte through
CEngineWheelSurface::kind (8-bit bitfield, `movzx; and 0xff` as in 0x136610: -> 570), `noKind ? 5 : 7` (569; the game's
`sete; lea [edx*2+5]` is not reproduced, ours narrows to neg/sbb/inc on AL). Left: the register homes (game layers EBX w=57
1+7L, p EBP w=672, voices walker EDI, pos NOT enregistered; ours p EBX biased by +0x28 w=336, walker EBP, pos EDI, layers in
memory). tried w19c: layers copied to a local (no change), index-based `g_engineLayerCfg[i].m_cfg` (630), `& 0xFF`, `!noKind`, an
int local for the priority (590).
esc464 848 -> 587: CurveAt indexes the table by (curve, point) [ebp+(k*2+j)*8] with unsigned j, d != 0 arm first and
y0 in a local; level >= 0 arm first; `v * scale * sign` one expression; pos copied per float component; stop arm
(`k >= av`) first. Left: register homes only (game ebx=layers ebp=cfg edi=voices; ours ebx=cfg ebp=voices edi=pos).
tried esc464: volatile pos (590, frees EDI but layers still not homed), u inline in each arm (647), `(int)!noKind*2+5` (same).
Updates the voices of one wheel pair: the wheels' smoothed slip makes a level, three layers turn it
into volume and pitch curves and start, retune or stop their voice (wheels=EAX, grounded=ECX).

`const SLayerCfgSides *cfg = (const SLayerCfgSides *)g_engineLayerCfg;`
m21s: typed record

m30s: the walking pointer stands on side[1] and is set last, as in the game (&cfg->side[0] first: 85).

m30s: never runs. VC numbers the operands of an inlined helper at its first expansion; the game's code is that of later
ones. Both helpers have to stand here (SideVolume alone: 1, the lea at 0x13E197).

`float v = SideVolume(fwd, level);`
i5a: the helper's result in its own local, then the variable

m30s: the byte local with the border behind it gives the game's `mov al,[m]` and the later `movsx ecx,al`; each of
the two borders is needed for the match.

`pitch = f + rate;`
i7a: added in each arm (once after the if: 76, rate's stack slot)

m21s: asked in each arm (56 -> 50); the compiler hoists the call behind the load of the limit, as in the game

## 0x0013E4F0 CEngineLayers::Stop

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
address order; .bss in predicted name-hash order (docs/research/bss-order.md).

`const char *g_soundTurboCfg = "../export/ValueDB/Sound/Turbo.cfg";`
0x003EC224 (q27x: nothing reads these two)

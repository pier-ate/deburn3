# w5a: audio/vehicleaudio (CEngineLayers::Clear 0x13B480, backup UpdateRacerSounds 0x13B270)

Harness: `src/audio/vehicleaudio.cpp` + `harness/audio/vehicleaudio.drv.cpp` + the other `harness/audio/vehicleaudio.*.cpp`.
tools/tuscore before/after: `GAIN 0x13B480 931 -> 0`, 1 changed, 1 gained, 0 lost (20/25 in the TU, was 19/25).

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x13B480 CEngineLayers::Clear | 10037 | MATCH (harness) | 931 -> 0 | two source changes, below |
| 0x13B270 UpdateRacerSounds | 526 | NONMATCHING | 36 -> 36 | not edited (see follow-ups) |

## What the 931 really was

The draft's structure was right from the start (3318 vs 3330 insns); the diff was two local causes, each of which
shifted every later row of the aligned diff (hence 260 operand + 221 moved + 91 regalloc rows):

1. **The free-slot search form (931 -> 243).** The earlier draft cached the entry array in a local
   (`CValueEntry *ents = r->m_entries; ... while (ents[slot].type != VALUE_FREE)`), under the note "fixed the loop's EAX
   reload". That form was wrong for 26 of the 27 inline registrations. The plain form the other matching inline
   (CVehicleAudioSet::Init 0x137F50, `RegisterFloatInline`) uses, `while (r->m_entries[slot].type != VALUE_FREE)`, gives the
   game's shape: entry array loaded into a free register *before* the hash spill store, index in a second one, byte test
   in the third, and the compiler itself keeps or reloads the array for the loop depending on a free register
   (the game's `mov eax,edx` copy in blocks 2+ is that CSE; block 1 differs only through the zeroing in front of it).
   `RegisterFloatInlineB` was deleted; `SKID_INL` now uses `RegisterFloatInline` (the same body).
   The game's out-of-line CValueRegistry::FindFreeSlot (0x1AED70) has the same shape (array reloaded in the preheader).
2. **The prologue zeroing (243 -> 0).** The game has three distinct zero registers: ECX for six direct `[eax+0xc..0x20]`
   stores, EDX with `mov ecx,eax` for `[ecx..ecx+8]`, EBX for the rest of the function. `memset` (shared ECX, `lea edx,[eax+0xc]`),
   one `memset` over 0x24 bytes (`mov edx,eax`, nine stores through EDX), index loops (all zero merged into EBX, 260) and
   `s < m_sounds+3` pointer walks (not unrolled) all differ. The form that matches is the one esc302 found for
   CEngineLayers::Load clearing `m_state`: **counted pointer-increment loops with `n != 0`**, fully unrolled by the
   compiler, each with its own zero register:
   ```
   CSfxVoice **voice = m_voices;  for (int n = 6; n != 0; n--) *voice++ = 0;
   CSound **sound = m_sounds;     for (int n = 3; n != 0; n--) *sound++ = 0;
   m_bank = 0;
   ```
   The first loop's base is EAX (this + 0xC, direct stores), the second's base is a copy of `this` in ECX (offset 0).
   That also fixed the first registration block (the game's `mov edx,esi; store hash; mov eax,[edi+0xc]` shape followed
   once ECX/EDX were no longer pre-allocated as the memset's zero and pointer).

## Block map (Clear)

| game offset | block | source |
|---|---|---|
| +0x00..+0x2f | zero voices (ECX), zero sounds (EDX, ECX = this), `sub esp,0x18; push ebx; xor ebx,ebx`, m_bank = 0 (EBX), m_randB/m_randA immediates | the two loops + three stores |
| +0x37..+0x43 | `cmp byte [g_skidTuned],bl; jne exit` | `if (g_skidTuned) return;` |
| +0x43.. | 27 inline registrations, 0xD1 bytes each (key call, slot search loop, sprintf, entry fill, Apply vcall, IsFileEnabled vcall, Notify or undo) | `SKID_INL` x 27 |
| then | 22 out-of-line `RegisterFloat` calls (0x1AEE20, ret 0x18) | `SKID_OUT` x 22 |
| +0x2730 | `g_skidTuned = 1; pop edi/esi/ebp/ebx; add esp,0x18; ret` | `g_skidTuned = true;` |

## 0x13B270 (backup): not changed

Diff is 19 regalloc + 7 operand + 2 moved: the game's `p.load = 0.0f` zero lives in XMM0 and is stored first, then the
layer's `1.0f` copy reuses XMM0, and the copied `voice->m_f18` goes to XMM1; ours puts the layer copy in XMM1 and the f18
value in XMM0 (esc671 recorded the same swap and ten lost variants). I did not repeat any of those. Untried: nothing
cheap; the source-order forms are exhausted, so the next step is a permuter run restricted to the p.* initialisers.

## Behaviour fixes
None (the zeroing and the registrations are semantically the same as before).

## New matching rules (for the rules owners)
- (w5a, 0x13B480) Zeroing an array member next to others in a function that keeps a function-wide zero in EBX:
  `memset` shares one zero register and addresses through `lea`, an index loop merges its zero into EBX, a `p < end`
  pointer loop stays a loop. Counted pointer-increment loops (`for (n = N; n != 0; n--) *p++ = 0;`) unroll fully
  with their own zero register and, for the second array at offset 0, a `mov ecx,eax` pointer copy. This is the game's
  form; it is the same recipe as CEngineLayers::Load (esc302 0x13DBC0). Try it first when a game prologue shows several
  `xor reg,reg` for consecutive dword stores.
- (w5a, 0x13B480) An inlined `CValueRegistry::RegisterFloat`/`Register` free-slot search is the *uncached* form
  `while (r->m_entries[slot].type != VALUE_FREE)`; a `CValueEntry *ents = r->m_entries` local changes the register
  assignment of the first test (and made blocks 2..27 differ). The compiler decides on its own whether the preheader
  reloads the array (0x137F50, one spare register short) or copies it (0x13B480).
- (w5a, process) A single block's regalloc difference repeated 27 times produced a score of 931 although only the
  first block's register state differed: when a diff is one block repeated, fix what precedes block 1 (here the
  zeroing) before touching the block.

Suggested RULES.md line: `(w5a) consecutive dword zero stores with their own xor regs = counted pointer loops for (n=N; n!=0; n--) *p++ = 0 (0x13B480, 0x13DBC0); inline RegisterFloat slot search = uncached r->m_entries[slot] (not an ents local)`.

## Merge items
- None for headers or symbols (0x13B480 is already CEngineLayers::Clear in symbols.csv; its confidence/notes
  field says "not decompiled", stale: could read "ValueDB skid registration, MATCH w5a").
- The other inline-registration functions that cache an entry-array local in their `Register*Inline` helper (if any) may
  carry the same wrong form: grep `r->m_entries` locals in audio_014.cpp (0x1434E0), aituning.cpp, rumbletuning.cpp,
  carstats.cpp, trafficmodels.cpp. Not checked here (other TUs).

## Files changed
- src/audio/vehicleaudio.cpp (CEngineLayers::Clear body, removed RegisterFloatInlineB, SKID_INL, annotation).
- docs/research/batches/w5a.md.
Scratch: build/agent_w5a/ (disposable).

## Follow-ups
- 0x13B270: permuter run on the p.load/p.layer/p.volume initialisers (36).
- Apply the pointer-loop zeroing recipe to other NONMATCHING functions whose game prologue has several `xor` zero
  registers (search the game for `xor ecx,ecx` + 6 stores / `xor edx,edx; mov ecx,eax` pairs).

# f9c: finishing round, audio / assets / render2d near misses (scores 26-60)

Result: 0 new MATCH, 5 of 8 improved, 0 lost (per-TU `tuscore.py --save` / `--cmp` before and after; every TU
rebuilt with `progress.py <tu>`). ltcgfull was not run (brief). No change adds or removes a call to a helper:
all five source changes are expression or addressing forms inside the function.

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x1CA9A0 | 867 | 44 -> 10 | NONMATCHING | 22 variants | PlaceVoice (cg1/audio/audioengine.cpp). The gain product written out in both arms. Left: 10 stack-slot rows, one swap. |
| 0x155FD0 | 804 | 58 -> 34 | NONMATCHING | 30 variants | CProximityAudio::Update (audio/audio_022.cpp). `_mm_load_ps` for the seg[0] copy, `CWorldStream *ws` local. Left: load scheduling, entry order. |
| 0x152400 | 657 | 28 -> 23 | NONMATCHING | 15 variants | CLayeredLoop::UpdateLayer (audio/audio_018.cpp). `(m_volume * gain) * LifeScale()`. Left: life * 0.04 computed before the sample-rate branch. |
| 0x156F20 | 623 | 29 -> 29 | NONMATCHING | 13 variants | DrawMeshNormals (assets/assets_005.cpp). Note only: the slot swap is {ToMatrix return slot + line} against view. |
| 0x135900 | 311 | 40 -> 40 | NONMATCHING | 13 variants | CVehicleAudioAI::Update (audio/vehicleaudioai.cpp). Note only: pure ECX/EDX tie, insensitive to loop and tail forms. |
| 0x1CBE00 | 248 | 36 -> 36 | NONMATCHING | 7 variants | CVoicePool::Init (cg1/audio/audioengine.cpp). Not edited (the note already lists the forms; the 7 new ones are below). |
| 0x1C0430 | 237 | 44 -> 25 | NONMATCHING | 13 variants | BuildUiStrip (cg1/render2d/render2d_004.cpp). corners indexed, uvs walked. Left: uvs bias +4 and the advance order. |
| 0x157B40 | 218 | 37 -> 37 | NONMATCHING | 0 built | GetCourseStatus (assets/assets_010.cpp). Note only; variants.py cannot build this TU (see follow-ups). |

## What worked

1. **A conditional scale written as two full products (0x1CA9A0, 44 -> 10).** `float v = ch->gain; if (!ch->noScale)
   v *= g_audio4A1EF0; v *= groupVol;` loads the global into a new register and copies it back (`movss xmm2,[g];
   mulss xmm2,xmm0; movaps xmm0,xmm2`). `if (!noScale) v = gain * g * groupVol; else v = gain * groupVol;` gives the
   game's `mulss xmm0,[g]` with the shared tail merged, as the frequency a few lines above already had. esc388's
   "arm form (59)" was the product without `* groupVol` in the arms. Same shape left in StartVoice 0x1CC910 (34) and
   worth one try there.
2. **An intrinsic load is not value-numbered with a plain `->v` read (0x155FD0, 58 -> 37).** The game loads `*pos`
   twice: once for the seg[0] copy and once (shared) for the two ray adds. With every read written `pos->v` (or
   through operator=) VC keeps one load and sinks the seg[0] store. `seg[0].v = _mm_load_ps(&pos->x)` keeps two; the
   reverse split (operator= for seg[0], `_mm_load_ps` in both adds) scores the same 37, and two `_mm_load_ps` reads
   are still merged with each other. So the lever is "the two groups are different IL operations", which says the
   original copied the position through a different CVec4 path than the one its add used.
3. **A pointer local declared before the racer pointer (0x155FD0, 37 -> 34).** `CWorldStream *ws = &g_worldStreams[i];`
   as the first statement of the loop body moves the loop-end stream advance to EDX as in the game. Declared after rv
   or at its first use: no change.
4. **Parentheses around the first product (0x152400, 28 -> 23).** `m_volume * gain * LifeScale()` built
   `(float)m_life * m_volume` first; `(m_volume * gain) * LifeScale()` gives `m_volume * gain` then the life factor.
   The inlined helper's `(float)m_life * 0.04f` is still re-associated (ours multiplies by the 0.04 literal last).
5. **Mixed addressing in one loop (0x1C0430, 44 -> 25).** `corners[i * 2]` / `corners[i * 2 + 1]` with `uvs[0]` /
   `uvs[1]` and `uvs += 2` gives the single corners advance by 0x10, the [ecx+8] / [ecx+0xc] stores and the game's
   `movaps xmm0,xmm1; addss xmm0,[x]` sum. Indexing uvs as well is 74.

## What did not move (all recorded in the FUNCTION notes)

- 0x1CA9A0 slots: the game keeps `gainSet` in place's dead argument slot and the fild temp / `a` in a local; ours the
  reverse, with gainSet in a new lowest local (frame 0x2C against 0x28). Neutral: int / float named locals for the
  conversion, a/b at function scope, a nested volume test, the flag written through a `bool *` or through inline
  helpers taking `&gainSet` (pointer and reference). Worse: every form that changes where the flag is tested or
  initialised (46-84).
- 0x155FD0: the game loads `*pos` after the dirA * 20 product and dirB after the 0.1 scale; ours hoists both above the
  scalar temp stores. A reference-parameter `Vec4Sum(a, b)` helper and named products are neutral.
- 0x152400: a named `float life = LifeScale()` at any of three positions is worse (35-47): it changes the register
  homes this=ESI / layer=EDX that now agree.
- 0x156F20: in the game `line` shares the upper half of the ToMatrix return slot and view sits below both; ours has
  the shared slot lowest. Seven forms that change how often line or view is referenced are neutral, including line at
  function scope; reference forms for the returned matrix are 80-99.
- 0x135900: seven loop forms and six tail forms; nothing moves the zero register from EDX to ECX.
- 0x1CBE00: the game stores m_count, then shifts EDI in place for the alloc size; ours computes `lea eax,[edi*8]`
  before the store, and the extra temp rotates ECX/EDX in the release tail (both differences are one cause). New
  forms, all 36: an inline helper taking the count by value (two bodies), `(unsigned)count << 3`,
  `count * sizeof(__int64)`, the alloc result in a local with m_count re-read, `count *= 8`; through an
  `int *n = &v->m_count` pointer 46.
- 0x157B40: the conv line says SAME (regs[ebx]) but EBX carries profile in the game and region in ours; convverdict
  compares register sets, not which parameter sits in the register.

## Rules worth keeping (merge items for docs/RULES.md and ltcg-matching.md)

- (f9c) A factor applied under a condition (`v = a; if (c) v *= g; v *= k;`) where the game has `mulss x,[g]` and ours
  loads g and copies back: write both arms as full products (`if (c) v = a * g * k; else v = a * k;`); VC merges the
  tail. 0x1CA9A0 44 -> 10. A partial arm form (`v = a * g` / else) does not do it (59).
- (f9c) Two loads of one vector the game keeps apart (one feeds a copy, one feeds arithmetic) while ours has one
  load and a sunk store: read one of them with `_mm_load_ps(&p->x)`; an intrinsic load is not merged with `p->v`
  reads. 0x155FD0 58 -> 37.
- (f9c) Strip builders: index the array whose pointer the game advances once per iteration and walk the one it
  addresses from a moving base; all-index and all-walk forms are both worse. 0x1C0430 44 -> 25.
- (f9c) `a * b * Helper()` with an inlined helper that ends in a constant multiply: VC may start the product with
  the helper's operand; `(a * b) * Helper()` keeps `a * b` first. 0x152400 28 -> 23.

## Merge items / tool notes

- tools/convverdict.py (the `conv` lines of harness.py --show): reports SAME when both sides use the same register
  set even if a different parameter sits in the register (0x157B40: EBX = profile in the game, region in ours). A
  check of which stack offsets remain would catch it only when the stack sets differ; here they are equal too, so
  it needs the first use of the register in each body.
- tools/variants.py: a TU with a relative include (`#include "vehicleids.inc"` in src/assets/assets_010.cpp) does not
  compile from the scratch copy under build/variants/ (C1083). Adding the TU's own directory to the include path
  would fix it.
- tools/variants.py: a block that puts a helper above the function needs its own `// FUNCTION: 0x<va>` line before
  the function, otherwise the result is "symbol not found"; worth a line in the usage text.
- No shared header was changed. No symbols.csv rows.

## Files changed

- src/cg1/audio/audioengine.cpp: PlaceVoice 0x1CA9A0 (both gain blocks in arm form, note).
- src/audio/audio_022.cpp: CProximityAudio::Update 0x155FD0 (`_mm_load_ps` seg[0] copy, `ws` local, note).
- src/audio/audio_018.cpp: CLayeredLoop::UpdateLayer 0x152400 (parenthesised product, note).
- src/cg1/render2d/render2d_004.cpp: BuildUiStrip 0x1C0430 (corners indexed, note).
- Notes only: src/assets/assets_005.cpp (0x156F20), src/audio/vehicleaudioai.cpp (0x135900),
  src/assets/assets_010.cpp (0x157B40).
- No harness file changed.

## Follow-ups

- StartVoice 0x1CC910 (34) and CStreamVoice's volume code in the same TU have the conditional-scale shape of rule 1;
  not in this batch's list, not tried.
- 0x155FD0: find the CVec4 copy path that is a different operation from `->v` in real source (a `Set(const float *)`
  or a constructor from a float pointer); the `_mm_load_ps` call in the function body is a stand-in for it.
- 0x157B40: needs variants.py's include fix or hand builds; first thing to try is the completed byte read as an
  `int` used twice (the game's movsx) together with a form that weights profile above region.
- 0x1CA9A0: the remaining swap is an argument-slot reuse question (which object takes a dead parameter's home slot);
  w6a's rules cover the local area only. A toy probe of dead-argument-slot reuse would settle it for this function
  and for the fild / fstp temps of other audio functions.

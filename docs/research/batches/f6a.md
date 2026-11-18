# f6a (finishing round f6, Fable)

1 MATCH of 3 assigned (3 attempted), 0 lost. +791 bytes matched.

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x18DA00 Func_18DA00 | 791 | 19 -> 0 | MATCH | 20 variants | both window tests are CRaceProgress's mark test (TimeSinceMarkA's body) expanded on `&racer->progress` |
| 0x12FEE0 CPartEffects::Func_12FEE0 | 2077 | 6 -> 6 | NONMATCHING | 17 variants | the partBase copy statement is not the lever: every form gives the same code |
| 0x183BD0 FxHitContact | 726 | 12 -> 12 | NONMATCHING | 6 builds | the callee is ruled out (real 0x150480 body with this=EAX: same 12) |

## What worked

### 0x18DA00: an inlined member of ANOTHER class, found through its matched out-of-line sibling

The two window tests (`0 > f->m_1598`, `f->m_10dc > f->m_1598 + kShakeDur`; the same on +0x158C) are the body of
CRaceProgress::TimeSinceMarkA / TimeSinceMarkC (0x198190 / 0x198210, src/score/score.cpp, both MATCH). Those
members read the racer through the progress object at every use (`RacerOf(this)` = progress +0xC8), and
0x198210's own code has the same `mov ecx,[eax+0xc8]; comiss; ja; mov eax,ecx` pointer copy that 0x18DA00's
second block shows (`mov edx,[esi+0x1198]; ..; mov eax,edx`). progress +0xC8 is racer +0x1198, so the model's
"m_1198" is `racer->progress`'s followed-racer pointer and the test is that member expanded inline.

Source now: a TU-local `ShakeMarkWithin(CRaceProgress *q, int markOff, float margin)` (TimeSinceMarkA's two-`if`
body, the followed racer read through `q` three times via a one-line `ShakeFollowed(q)`), called as
`ShakeMarkWithin(&((CRacer *)m)->progress, 0x1598, kShakeDur)` and `(.., 0x158C, kShakeDurB)`.
Both blocks must use it (second block only: 11). Forms that match: `__forceinline` or `inline`, the two-`if`
body, the `(a || b) ? false : true` body, with or without a `prog` local. Forms that do not: the same test with
`m->m_1198` re-read by hand at each use (24), an `f` local (19), helpers taking the followed racer `f`
(static / member, 19; `return !(..)` member 41).

Why it works: the load goes through a pointer value (`racer + 0x10D0`) that has three uses folding into
addressing modes. VC CSEs the three loads into one register and makes the copy for the window test; with one
named `f` there is nothing to copy, and with `m->m_1198` written directly the reads are plain member loads of
`m` and are CSEd earlier (different scratch order). This is f4a's rule 2 seen from the other side: there the
`prog` pointer kept an `add eax,0x10d0` in place, here it produces the pointer copy and the scratch-register
rotation of the first block (game ECX/EDX/EAX/ECX).

Helper calls added: `ShakeMarkWithin` / `ShakeFollowed` (new, TU-local `static __forceinline`, two expansions
in 0x18DA00, no out-of-line copy expected). No call to an existing helper was added or removed.

## Not solved

- **0x12FEE0 (6):** 17 more forms of the third loop's partBase copy (list in the FUNCTION note), all with the
  same code: VC canonicalises the address before strength reduction, so neither the index form, nor the base
  (bodyRest[6 + i], cast base, unsigned arithmetic), nor inline copy helpers in five parameter orders change the
  sum. The game adds (model + delta) + dst, ours (delta + dst) + model; in the second loop the game has ours'
  order ((delta + dst) + model, unrolled x4), and there the model is loaded right before the test, while in the
  third loop the model register comes from the loop condition's `def->model->numParts` load of the previous
  iteration. So the remaining lead is how the model value reaches the copy (the loop-carried load), not the copy.
  `if (def->model->partBase)` as the test: 30. Row copies through a base pointer read before the test: 123.
- **0x183BD0 (12):** two results.
  1. f4c's "the real 0x150480 body takes this in ESI" is explained: the game's body ends with
     `mov esi,0x40B844; lea edi,[params]; call 0x1CD8D0` (Play: player=ESI, params=EDI), so it writes ESI and
     `this` arrives in EAX and is copied (R3f). With the real body plus a Play stand-in of that convention
     (harness/audio/soundcore.standins.h's PlayImpl form) the corona harness gets the game's entry
     (this=EAX, pos=EDX, t=XMM0, ret 4; 0x1A1 bytes against 0x19F).
  2. With that faithful callee FxHitContact still scores 12 with the same two rows, so the push-before-add is
     not a callee effect. The stand-in was restored (same scores, less to keep in step); the scratch file was
     deleted.
  Also the same code: the stand-in without CONV_STACK(flag); HitCarSound with a `bool flag` or `char flag`
  parameter handed to both calls. The audio object as a `CTrackAudio *` helper parameter: 110.
  Observation for whoever comes next: FxUpdate 0x1839E0 passes 1 to both 0x150480 and 0x14E780, FxHitContact 0
  to both, and 0x14E960 (CTrackAudio's own member) 0 to both: the three sites are one inline helper of the
  original (car, t, flag). All three corona sites push before the add in our build; the matching site in
  0x14E960 differs only in having no `mov eax,imm` for `this` after the push. A CTrackAudio inline member in
  the shared header (so `this` is the member's own) is the form not tried here (it needs the header).

## New rule (for RULES.md / ltcg-matching.md)

- (f6a) A window / range test inside a function that reads another object's fields may be an INLINED MEMBER of
  that object's class: look for an out-of-line sibling with the same compare shape (same field offsets, same
  `comiss; ja; mov r2,r1` copy) among the MATCHed functions and expand its exact body on the same `this`
  expression (`&racer->progress`), keeping its re-reads through `this`. 0x18DA00 19 -> MATCH with
  TimeSinceMarkA's body (0x198190) on `&racer->progress`; reading the same field directly off the racer (24)
  or through a named local (19) does not.
- (f6a) A real callee body pasted into a harness takes a register param DIRECTLY in a callee-saved register
  when one of ITS callees lacks the convention that makes the game's body write that register: give that inner
  callee its stand-in first (0x150480: Play 0x1CD8D0 player=ESI/params=EDI -> this arrives in EAX and is
  copied, R3f).

## Merge items

- docs/RULES.md: the two (f6a) lines above.
- include/game/racers.h: CRaceProgress +0xC8 (the racer whose marks TimeSinceMarkA/B/C test, `RacerOf` in
  score.cpp) could get a named member and an inline `MarkWithin(off, margin)`; vehiclemodel.cpp's
  ShakeMarkWithin and score.cpp's MarkWithin (0x1445) are the same test. Not done (shared header).
- vehicle/vehiclemodel.cpp: CModelShakeView is a view of CRacer (m_1198 = progress +0xC8, m_10dc the race time,
  m_1598 / m_158c the marks); the function could take `CRacer *` once the header names those fields.
- Full link: 0x18DA00 uses two new `static __forceinline` helpers (ShakeMarkWithin, ShakeFollowed): check it in
  ltcgfull.

## Files changed

- src/vehicle/vehiclemodel.cpp (0x18DA00 body, two helpers above its annotation, note)
- src/physics/physics_002.cpp (0x12FEE0 note only)
- src/physics/corona.cpp (0x183BD0 note only)
- harness/physics/corona.p407.cpp (comment on the 0x150480 stand-in only)

## Follow-ups

- 0x183BD0 / 0x1839E0: try the car-cue helper as an inline member of CTrackAudio in audio/trackaudio.h
  (`void CarCue(CCueCar *car, float t, char flag)`), used by 0x14E960 as well; check 0x14E960 keeps its MATCH.
- 0x12FEE0: forms of the loop condition / model load, not of the copy.
- Scratch in build/agent_f6a/ (gen.py makes a tryfn variants file from substitution lists, `@@helper` puts a
  helper above the annotation; s*.txt the lists; before_*.json the tuscore baselines).

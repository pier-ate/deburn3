# Why harness matches are lost in the whole-program link (esc12)

`tools/progress.py` matches each function in its own harness, with stand-in callers and callees.
`tools/ltcgfull.py` compiles all of `src/` with `/GL` and links it in one `/LTCG` DLL, with `/FORCE:UNRESOLVED`
for everything not decompiled yet. Before esc12 the whole-program link kept 769 of the 1,707 harness matches
(45%; progress.json at 2026-10-04 12:08). This page classifies the 938 lost functions by cause.

Scratch scripts and data are in `build/agent_esc12/`: `lost.py`, `analyze.py`, `classify.py`, `namemis.py`,
`rows.json`, `classes.json`.

## Summary

| step | whole-program matches (of 2,240 annotated) | harness matches kept (of 1,707) |
|---|---|---|
| before esc12 | 773 | 769 (45%) |
| + unresolved addresses as wildcards, own-TU symbol choice (tooling bugs) | 1018 | 1011 (59%) |
| + `/EXPORT` of decompiled vtable-slot functions | 1198 | 1185 (69%) |
| + `/EXPORT` of other address-taken functions (callbacks, handler tables) | **1234** | **1219 (71%)** |

The remaining 488 lost functions, by cause. The classifier assigns each function to the first category that
applies, in this order:

| # | cause | count | example | strategy |
|---|---|---|---|---|
| 0 | symbol lookup: not emitted (inlined everywhere) or ambiguous | 15 | `0x1A8F0` CCarMgr::GetPlayerCar (worldtime) | expected; the original kept an out-of-line copy for a caller not in src yet |
| 1 | a game callee is not in src: the call goes out with the standard convention | 316 | `0x87860` RefreshButtons → `0xD4700` (screens/posteventpage) | decompile callees first (bottom-up); hot list below |
| 1a | a callee **is** in src, but under a different name or signature | 34 (47 callees) | `0x218A0` CInput::InitDevices calls `CPadDevice::Reset`; the definition is `CXInputPad::Init` (`0x1B5000`) | header merge: one name per function (list below) |
| 2 | direct callers are not in src: LTCG sees fewer or no call sites | 78 | `0x877D0` ScreenSetMask (screens/posteventpage, callers `0x87600`/`0x87790`) | decompile callers; expected to fall with coverage |
| 4 | the callee is in src, but some of the callee's callers are not (its convention isn't final) | 21 | `0x1CA710` ResumeVoices | transitive form of 1 and 2 |
| 5 | context complete, but a caller or callee in src itself differs | 19 | gamemodes/crashmode `0x248F0`, `0x24770`, ... | fix the neighbour; the harness match was against a stand-in that the real code doesn't reproduce (b) |
| 6 | context complete and matching | 4 | `0x27D50` C_vt_003A9280::V01 (gamemodes/onlinecompcrash) | undefined data globals (d), see below |
| - | instructions equal, mapping only | 1 | `0x1B3190` | |

The bulk of the remaining gap (1 + 2 + 4 = 415, 85%) is missing context: callers or callees that aren't
decompiled yet. It falls as coverage grows. Order work so that a function's callers and callees are decompiled
together, starting with the hot callees below.

## Tooling bugs fixed in tools/ltcgfull.py

1. **Every unresolved reference shared one address** (239 false losses, the largest single cause).
   `/FORCE:UNRESOLVED` resolves every missing symbol to RVA 0, which is the image base `0x10000000`, plus any field
   offset. A function that touches two different undecompiled globals or callees therefore mapped two original
   addresses onto one new address, and `harness.compare`'s 1:1 address-mapping check failed it, even when every
   instruction was equal. The fix: `harness.compare(..., unresolved=(lo, hi))` excludes new-side addresses in the
   PE header page `[base, base+0x1000)` from the mapping check. The default is off, so harness.py is unchanged.
   Example: `0x1A830` CB3OnePlayerStage::Stop, whose stores go to 8 globals and all landed on `0x10000000`.
2. **Overloads and same-named functions in other TUs** were reported as "ambiguous". The tool now prefers the
   candidate defined in the TU's own object (the map's Lib:Object column): +4 (vec4, FormatWithText, FindEvent).
3. `--reuse` (compare the last build) and `--relink` (relink the existing objects) for quick experiments.
   A full run takes about 70 s. `build/ltcgfull/link.log` keeps the linker's unresolved-symbol list.

## Fidelity fix: export the functions the original takes the address of

In the game, a virtual function is address-taken through its vtable, and a callback through its table or `push
offset`. So LTCG keeps the standard convention: `this` in ECX, arguments on the stack. In the whole-program link
a vtable exists only once the class's constructor is decompiled, and a callback table only once its owner is.
Until then LTCG sees an uncalled function whose address is never taken, and gives it a custom register
convention.

Example: `0x168A40` OnMessage@C_vt_003A9C3C. The original is `push ecx / mov eax, [esp+8]`. Before the fix our
build had `add ecx, -2`: the first argument had moved into ECX.

**Rule (R-ltcgfull-1):** LTCG treats an externally visible (exported) function like an address-taken one. It
keeps the standard convention out of line and still inlines it at direct call sites.

ltcgfull now links twice. The second link `/EXPORT`s every decompiled function that the original takes the
address of (`ltcgfull.address_taken`):
- a slot in `config/vtable_slots.csv` (452 functions);
- a 4-aligned dword in a non-code section;
- the imm32 of a decoded `push` or `mov` in code. `add` and `lea` immediates are excluded: they are often struct
  offsets that equal a function address by chance, e.g. `add edi, 0x363C0` at `0x1A4F48` versus CTrailPool::Clear
  `0x363C0`.

This recovered 216 functions: 180 vtable slots and 36 callbacks, comparators and handlers. C names are exported
undecorated (`/EXPORT:DirtyMemAlloc`). `--no-export` turns it off.

One function was lost: `0x2A050` CModeCStated::V51, which is `jmp 0x29B40` in the original. It "matched" before
only because V51 itself had been given the custom EAX convention. Now it is thiscall and must `mov eax, ecx`,
because our `0x29B40` CModeCOnline::ResetState takes `this` in EAX where the original takes ECX. That is a real
category 5 problem that the export exposed.

## (c) One function, two names: merge items

47 decompiled functions are called from other TUs under a different mangled name: another class view, another
argument type, or `__stdcall` versus `__cdecl`. The call stays unresolved, so LTCG emits a standard call. In the
harness, a stand-in with the caller's name hid this. `tools/dupsyms.py` can't see it, because the names differ.
The definition is listed first, then the name the callers use:

- `0x1B5000` `CXInputPad::Init`, called as `CPadDevice::Reset` (discerror). Also `0x1B50C0`/`0x1B5120`:
  `CXInputPad::SetLarge/SmallMotor` versus `CPadDevice::...` (the open MERGE ITEM in `include/cg1/xinputpad.h`).
- `0x135350` `CSoundMgr::ApplyOptions(const CGameOptions*)` versus free `ApplyOptions(const SGameOptions*)`.
- `0x156F20` `DrawMeshNormals` `__cdecl` (YA) versus `__stdcall` (YG).
- `0x1AD4A0` `WorldSectionAt` returns `int` versus `char`.
- `0x120470` `CVehicle::SetVelocityRatios` versus `CPlayerCar::`; `0x1575F0` `CIdList::Find` versus
  `CTrackList::Find`; `0x19B440` `CMeshBatch::Relocate` versus `CWorldObject::`; `0x1A06F0` `CTrafficCar::Unlink`
  versus `CTrafficRoute::`; `0x1A3970`/`0x1A3A80` `CB3TrafficSystem::ReleaseCar/FreeRoute` versus `CTrafficNet::`
  (argument types differ too); `0x1C67D0` `CSpriteView::Render` versus `CHudView::`; `0x1CCDD0`
  `CVoice::IsPlaying` versus `CSound3D::`; `0x1CE1F0` `CAudioStreamPool::StopAll` versus
  `CSoundPlayer`/`CSoundStreams::StopAll`; `0x2D510` `CSeries::Slot5` versus `CSeriesNextView::Slot5`.
- The rest are in `build/agent_esc12/namemis.json`, keyed by callee VA with the calling functions. Their names
  differ completely, so the linker log has to be read by hand: `0x146E0`, `0x1F6F0`, `0x20860`, `0x22660`,
  `0x22EF0`, `0x38C00`, `0x43BF0`, `0x70BF0`, `0x722C0`, `0x76010`, `0x81090`, `0x813B0`, `0x89950`, `0x89DC0`,
  `0x8A2F0`, `0xA66A0`, `0xFD660`, `0xFE520`, `0xFE6F0`, `0x157720`, `0x179FD0`, `0x17DF50`, `0x1B02B0`,
  `0x1B2DF0`, `0x1B35F0`, `0x1B4F00`, `0x1B8960`, `0x1C15A0`, `0x1C6850`, `0x1C68C0`, `0x1C8E20`.

Three more are the inverse case: a free or static helper, or a header copy, whose own definition was inlined
away while another TU's same-named function was picked. `0x19FB0` IsNearZero(float) (worldtime) resolved to
render/skids' `IsNearZero(const CVec4&)`. Likewise `0x1356A0` CSoundMgr::StopAll (C_vt_003AD174 versus
audio/soundmgrshutdown) and `0x194400` CRaceProgress::LapProgress (score versus hud/escapedistance). These are duplicate definitions
that `/FORCE:MULTIPLE` hides, and they are worth a dupsyms check.

## (d) Undefined data globals change code

Experiment: `0x27D50` C_vt_003A9280::V01 (gamemodes/onlinecompcrash) has complete call context. It differs only in the
schedule of two global stores (`g_race2E1F0 = 2`, `g_752D80 = true`) around a push.
- A TU that defines `g_race2E1F0`, `g_752D80` and `g_playerFlows` with their real types and takes their
  addresses (`void *volatile esc[] = {&...}`) makes it MATCH. The total goes from 1234 to 1238.
- The same definitions without taking their addresses: no match (1234).
- Untyped storage with `/alternatename` plus an escape array for all 809 unresolved data symbols: +1 only. LTCG
  does not see through `/alternatename`.

**Rule (R-ltcgfull-2):** whether a global's address escapes anywhere in the program changes how LTCG schedules
and aliases stores to it. An undefined external behaves like a non-escaping global. Most game globals escape;
harness drivers model this with `harness_escape[]`. So the whole-program link needs the real, typed definitions
of the data, and a data TU per subsystem is part of the final link anyway. Even then, only globals whose address
the game really takes should be made to escape.

**Update (esc14, [`data-definitions.md`](data-definitions.md)):** ltcgfull now defines the still-unresolved data in generated stand-in TUs and `/EXPORT`s them (export = escape), except the measured `config/data_noescape.csv`: 1255 -> 1283 with no loss. A defined but non-escaping global behaves exactly like an undefined one (R-ltcgfull-3). `tools/datadefs.py` places the real definitions in their owner TUs.

There are 809 unresolved C++ data symbols in the link today. A cheap batch task would be: define each global in
its owner TU with its real type, and add the address-taking that the game has.

## (b) Harness stand-ins that the real code doesn't reproduce

- Category 5 above: 19 functions.
- The other direction: 15 functions match in the whole-program link but **not** in their harness. Their harness
  context is wrong. 9 of them are in cg1/online/lobbyclient (e.g. `0x1B9050`, `0x1B9070`, `0x1BBC40`); the
  others include audio/trafficaudio `0x146480` and C_vt_003AD174 `0x135740`.
- `0x1CA710` CSoundMgr::ResumeVoices takes `this` in ECX in the original although its only direct caller is
  `0x135710`. Ours takes EDI. Either it has another caller that the direct-call scan misses, or the original
  context is different. This is open.

## Not the cause

- (e) Global inlining budget: no case among the samples. The instruction-count differences trace back to
  convention changes at call sites.
- The comparison window and extent: the original's function ends come from the vetted start set. On the new side
  the next map symbol is used. Only one "all instructions equal" case is left (`0x1B3190`).

## Hot absent neighbours (decompile first)

These undecompiled functions are callers or callees of the most lost functions. The count is the number of lost
functions whose context each one completes or partly completes:
`0xCCC90` (27), `0xCBE40` C_vt_003AB5A0::SetPromptTexts (25), `0x63670` CFrontEnd::Reset (18), `0xD4700` (18;
screens/posteventpage's RefreshButtons callee), `0x2B690` (14), `0x27DE0` (12), `0x284E0` (12), `0x1C1B20`
CHudSprite::SetFontText (11), `0x1AE340` EntityMgr_Prepare (11), `0x1CD8D0` (10), `0xCDDD0` (10), `0x15F10`,
`0x9D580`, `0x1BCA20`, `0x6F900`, `0xD3AF0` (9 each). In total, 632 distinct absent functions border the 472
lost functions that differ.

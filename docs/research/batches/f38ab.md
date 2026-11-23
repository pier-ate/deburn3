f38ab report: final-link gap round 3 (harness MATCH, differs in the whole-program link), snapshot build/ltcgfull_f39 (3519)
Full write-up: docs/research/batches/f38ab.md

va | size | status | attempts | note
0x17DBE0 CBreakerState::AwardTotal (fx/C_vt_003B122C) | 26 insns | harness MATCH, link 3 (unchanged in the tree); cause proven, fix outside the fence | 4 relinks + 2 nulls | value 5000.0f is represented by `__real@459c4000` in our link (first-compiled user: CB3TrafficSystem::UpdateLoad 0x1A13F0 via CVehicleSprings::SetDefaults' literal) and by the named object 0x3A3408 in the game; scratch relink f38ab_k1 (SetDefaults reads g_k3A3408): +0x17DBE0, 0 lost
0x14170 DrawDebugString (app/app_002) | 20 insns | harness MATCH, link 6 (unchanged) | 2 relinks + null (f38aa: 5 more) | +4 pad for DrawFontString; the game enters DrawFontString with ESP = 0 mod 8 on this path (4 mod 8 on the direct calls), i.e. DrawDebugString is not aligned-entry there; not an object-order effect (f38ab_o1), not the call site's aligned context (f38ab_w1)
0x111750 Func_111750 (vehicle/surfaces) | 86 insns | NONMATCHING 37 (unchanged) | 3 harness variants | member-view spelling of the two table fields: no effect (37); with obj local 97; link body also has racer on the stack (ret 0xc) from trafficmodels' aligned caller 0x19F560
0x26A70 OnV21 (gamemodes_007) | 53 insns | harness MATCH, link 29 (unchanged) | not-attempted | blocked twice: 0x19F560's call sites (trafficmodels, off limits) and 0x111750's ESI/EDI
0x1C8DA0 CPackedTexture::Unfixup (movie_003) | 55 insns | link 2 | not-attempted | root: D3D::BlockOnResource 0x351B50 takes its argument in ECX in the game, EAX in our d3d8ltcg link
0x15A60 CB3Game::Init (gameobj) | 238 insns | link 7 | not-attempted | root: CGraphicsManager::Construct 0x3C8A0 (NONMATCHING 759) entry: this EAX vs stack
0x116520 / 0x1B6310 (harness-only MATCHes) | - | not-attempted | 0 | budget

Counts: 0 link MATCHes landed / 3 attempted (0x17DBE0, 0x14170, 0x111750) / 4+ assigned; 1 root cause proven with a
0-lost relink that the coordinator can land through a shared header.
Harness: no code line changed (three FUNCTION-note edits). Re-scored: vehicle/surfaces 24/37 (tuscore --cmp 0 changed,
0 gained, 0 lost), app/app_002 7/7, fx/C_vt_003B122C 19/21.

New matching rules (proposed, not written into RULES.md / ltcg-matching.md / final-link.md):
- (f38ab) LTCG keeps ONE symbol per float value for the whole program, chosen by the first function compiled that
  uses the value (reverse link order = highest address first): a named-const read makes the object the representative
  and every later literal user reads the object; a literal creates `__real@` and every later named read is re-routed
  to it. Evidence: game 0x3A3408 (12 code refs, the only referenced 5000.0), 0x3A35E4 (6 refs; the neighbouring
  20000 at 0x3A3410 has none); link build/ltcgfull_f39: `__real@459c4000` read by 11 functions incl. AwardTotal,
  g_k3A3408 by none, no `__real@461c4000` / `__real@469c4000` at all; relink f38ab_k1 flips all 11 readers to
  g_k3A3408 and gains 0x17DBE0 with 0 lost.
- (f38ab) The class of the representative changes hoisted-load order: named objects load in source order, a value
  re-routed to a pool literal loads after them (AwardTotal: 5000/10000/20000 as objects = the game; 10000, 20000,
  5000 with 5000 re-routed; 20000, 10000, 5000 with two source literals). Signature: a harness MATCH whose only link
  rows are XMM numbers of hoisted constants plus crossed case blocks.
- (f38ab) final-link.md: moving an object on the link line changes functions with no call relation to it (0x1A03F0
  lost with app_002 moved last, and with a probe object reading 44 g_k consts first): the first user of a float value
  changed. Only 2 functions of the program react to the class of 44 values (+0x17DBE0 -0x1A03F0), so fix per value,
  never in bulk.
- (f38ab) final-link.md: 0x14170's missing pad survives seven source forms and an object-order move; the game path is
  misaligned by measurement, so the game's DrawDebugString has an unaligned entry our program lacks.

Split corrections: none.

Merge items for header owners:
- include/physics/vehiclestats.h: CVehicleSprings::SetDefaults `frontSpringDamping = g_k3A3408; rearSpringDamping =
  g_k3A3408;` (+ `#include "core/rdataconst.h"`). Relink f38ab_k1: +0x17DBE0, 0 lost against its null. Before landing:
  re-score every harness TU that includes the header (drivers need `extern const float g_k3A3408 = 5000.0f;`), and
  relink with the then-current trafficmodels.cpp (another agent was editing it).
- trafficmodels 0x1A03F0 needs some value's representative to stay a literal (lost in f38ab_pn and f38ab_o1): its
  owner should diff the `__real@` lists of the maps before touching constants.
- trafficmodels 0x19F560: its two direct Func_111750 calls put racer on the stack in the whole-program link (ret
  0xc); OnV21 0x26A70 cannot match until they are wrapped (the function's own note has the cost, 505 -> 599).
- Tool lead: build/agent_f38ab/repconf.py (values with both a named g_k const and a pool literal in a link, reader
  counts, game reference counts) and refs.py (functions holding a symbol's address) as tools/.

config rows: none (no data_cppescape / data_noescape row proven).
Proposed symbols.csv rows: none.

Files changed: src/vehicle/surfaces.cpp (note), src/app/app_002.cpp (comment), src/fx/C_vt_003B122C.cpp (comment),
docs/research/batches/f38ab.md. Relink dirs build/relink/f38ab_* removed.

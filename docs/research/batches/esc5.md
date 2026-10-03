Report esc5 (Opus escalation): stack-alignment frames (and esp / dead push ecx / non-tail calls).
Harness MATCH is per-function evidence only.

va | size | status | attempts | note
0x000877D0 | 0x60 | MATCH | 6 | ScreenSetMask: pads for 0x87860, which must hold an 8-aligned object (R7b NEED, depth 1); CONV_ALIGN_NEED() in RefreshButtons (src). screens_026 now 11/11
0x0008CDB0 | 0x36 | NONMATCHING | 8 | Slot0 realigns with only two callees; open R7b case (see below). switch + deleted CVec2 + address-taken caller gives body and pads but no `and esp`
0x00085840 | 0x39 | NONMATCHING | 2 | same open case as 0x8CDB0 (two-callee Slot0 that realigns)
0x000B79A0 | 0x86 | NONMATCHING | 12 | frame reproduced (address-taken caller, field-wise zero stores + deleted CVec2, score 16) but m_layerA/B stores sink below the float zeroes; not applied to src
0x000EDA80 | 0x6e | MATCH | 2 | driver only: ALIGN_PROVIDER() in HarnessEntry (an aligned caller for the pad)
0x000722C0 | 0x187 | NONMATCHING | 3 | `and esp` frame now matches (SS_R7B opt-in stand-ins: provider of 4 W callees); left: convention (game this=ECX canRestart=AL->BL, ours this=EAX canRestart=EBX); the push ecx is a spill slot, not a pad
0x00073AE0 | 0xbe | MATCH | 4 | provider: ALIGN_NEED in the SetText/D4700/Refresh stand-ins + CONV_ALIGN_NEED() in Activate (src)
0x00165940 | 0x5b | MATCH | 6 | provider of its 4 callees: ALIGN_NEED in IsShowingReplay/165FA0 stand-ins (165FA0 reworked to this=EDI), CONV_ALIGN_NEED in UpdateReplay (src, its CVec4 is 16-class), ALIGN_UNTRUSTED_CALL in the driver, if/else order swapped
0x000279C0 | 0x97 | NONMATCHING | 1 | not alignment: a leaf (no calls) with a dead push edi/pop edi; note updated
0x0002EB50 | 0x8a | MATCH | 4 | (extra) EBP frame without `and`: named CVec2 local + provider caller helper (ALIGN_PROVIDER in RenderAligned) + escaped screen globals
0x00042AD0 | 0x2a | MATCH | 2 | (extra) ALIGN_NEED in the two pass stand-ins + noinline provider helper calling it
0x000693F0 | 0x46 | MATCH | 2 | (extra) switch with case 3 first; the pad was already reproduced by the W4A stand-ins
0x00069440 | 0x20 | MATCH | 1 | (extra) `b <= 3` (cmp 3/jg)
0x0001A6A0 | 0x181 | NONMATCHING | 2 | (extra) `and esp` frame now matches (provider: ALIGN_NEED in 3 stand-ins + CONV_ALIGN_NEED); left: mov ebx,edi reuse for UpdateBoostEffects' camera, mode in ECX
0x0001AD00 | 0xe1 | NONMATCHING | 2 | (extra) frame + pad now match (same recipe); left: mov ebx,edi as 0x1A6A0
0x00069340 | 0x8f | NONMATCHING | 1 | (extra) not changed: the game keeps `this` in its stack slot plus a pad, ours homes it in ESI (same parity)

Counts: of the 9 named validation targets, 4 MATCH (0x877D0, 0xEDA80, 0x73AE0, 0x165940); 0x722C0 frame fixed
(convention left); 0x8CDB0/0x85840 open; 0xB79A0 frame reproduced in scratch only; 0x279C0 is not an alignment
case. Extra: 4 more MATCH (0x2EB50, 0x42AD0, 0x693F0, 0x69440) and the frames of 0x1A6A0/0x1AD00 fixed.
Total new matches: 8 (attempted 15, assigned 9).

=== The rule (R7b, docs/research/ltcg-conventions.md; one line in docs/RULES.md "Alignment frames") ===
Isolated in ~60 toy programs (build/agent_esc5/x/*.cpp, run with build/agent_esc5/x/run.sh) and checked on the game
with the new tools/alignscan.py.
- Base = entry esp + 4 + incoming stack-arg bytes. An aligned function keeps esp 8-aligned before pushing the
  outgoing arguments of a call.
- W: holds an 8-aligned object: a __declspec(align(8)) (CVec2) or double local/temporary/by-value union param, EVEN
  WHEN DELETED by the optimiser (`{ double d = 0.0; (void)d; }` emits nothing and counts). Not W: __int64, structs of
  __int64, CVec4/__m128 (the 16-byte class does its own `and esp,-16` and never feeds the 8-byte rules).
- NEED = W, or *directly* calls a W function (depth 1; indirect calls, non-LTCG callees, NEED-only callees don't).
- An aligned (AE) function pads for NEED callees: dead push ecx/pop ecx, non-tail final call, a register param
  re-homed on the stack (R7a). Calls to non-NEED callees keep their parity and tail jumps.
- A callee is AE if at least one caller aligns for it.
- Providers: a function that is not AE (HarnessEntry, virtual, callback, or callers that don't align for it)
  realigns (`push ebp; mov ebp,esp; and esp,-8`, no local needed) and aligns for its callees only if it counts
  >= 4 W among itself and its distinct direct callees. Fewer: it gives its callees nothing, and a W function with a
  live aligned local just realigns for itself (0xB5770 -> 0xB79A0; toy RootQ/LeafQ).
- AE + aligned local = EBP frame or `sub esp,0xc` without `and`; a temporary CVec2 still realigns, a named one
  doesn't (0x2EB50).
- Old recipes explained: "two aligned callers + an aligned HarnessEntry" worked because they pushed a function
  over the provider count of four; p15_fe's "two ExtraCaller helpers + W4A_NEEDS_ALIGNED" is the same effect
  (ALIGN_PROVIDER() should be the direct replacement; untested on their cases).

=== Mechanical recipe (harness/common/align.h; ctxpack prints an "alignment" line; tools/alignscan.py --hint) ===
1. Original pads (alignscan pad=yes / non-tail final call): ALIGN_NEED() in the stand-ins of the callees it pads
   for (alignscan lists callees with 8-aligned frames), and call the target directly from a provider:
   ALIGN_PROVIDER() in HarnessEntry or in a noinline helper.
2. Original has an EBP frame without `and esp`: as 1, and the aligned object must be a named local.
3. Original has `and esp,-8` with no local: make it a provider (>= 4 W: ALIGN_NEED in callee stand-ins,
   CONV_ALIGN_NEED() in src for an evidently deleted own/callee temporary), and do not call it from a provider
   (ALIGN_UNTRUSTED_CALL, or keep HarnessEntry plain).
4. A src function the original's callers pad for although nothing is visible in it: CONV_ALIGN_NEED() in it.

=== Open ===
- Untrusted functions that realign in the game with fewer than four W callees and no stack data, then align for a
  single callee which becomes AE: 0xB5A40 -> 0xB7E60, 0x8CDB0, 0x85840, 0x4D800, 0x58380. Every toy of that shape
  realigns the callee instead (build/agent_esc5/x tr_*, o2_*, hv_*, cb_*). Statistics (alignscan, 4365 functions):
  of 220 dead-push-ecx pads, 143 directly call a visible 8-aligned frame; 50 realign8 functions have no visible W
  callee and no frame data, so the game holds many W functions the scanner can't see (ESP-addressed AE locals,
  deleted temporaries). The provider count of four may be weighted differently in the full program.
- A deleted CVec2 realigns only in functions with stack parameters (toys ut2/ut3 Ud, Ue, Ui, Uj vs Ua, Uf).
- __int64/CgsID: not W. The candidate source of 0x73AE0's own W is the CgsID from VehicleId(); a union with a
  double would be W, a struct of __int64 is not.

=== Tools added/changed ===
- tools/alignscan.py (new): esp simulation of every original function; per-call aligned/misaligned, realign kind,
  dead-pad detection (slot never addressed), --callers, --all --csv, --hint (cached callers index in
  build/alignscan_callers.json, ~35 s first run).
- tools/ctxpack.py: "alignment" line per function (alignscan.hint).
- tools/harness.py: files named *.nogl.cpp are compiled without /GL (stand-ins for non-LTCG code; used to show
  non-LTCG callees are not NEED).
- harness/common/align.h (new): ALIGN_NEED(), ALIGN_PROVIDER(), ALIGN_UNTRUSTED_CALL(stmt).
- include/core/conv.h: CONV_ALIGN_NEED() (no code; documents a deleted 8-aligned temporary).
- harness/frontend/screens/screen_standins.h: opt-in SS_R7B (SetText/Refresh/D4700/SetHelp stand-ins become W);
  default off, so other TUs are unchanged.

=== Files changed ===
src: screens_026.cpp (0x877D0 note, CONV_ALIGN_NEED in 0x87860), screens_006.cpp (0x73AE0), race_001.cpp
(0x165940 if/else order, CONV_ALIGN_NEED in 0x165F30), eatrax.cpp (0x2EB50 named local), water.cpp (note),
widgets_010.cpp (note), C_vt_003AC138.cpp (0x693F0 switch, 0x69440 `<= 3`), worldtime.cpp (CONV_ALIGN_NEED in
0x1A6A0/0x1AD00, notes), screens_002.cpp (note), C_vt_003ABF1C.cpp, screens_024.cpp, widgets_002.cpp,
gamemodes_007.cpp (notes only).
harness: widgets_010.drv.cpp, race_001.drv.cpp, race_001.standins.cpp, screens_006.drv.cpp, eatrax.drv.cpp,
water.drv.cpp, worldtime.standins.cpp, screens_002.drv.cpp, screen_standins.h, common/align.h.

=== Split corrections ===
none.

=== Merge items for header owners ===
- include/core/conv.h gained CONV_ALIGN_NEED(); it is a deliberate src construct standing for a deleted aligned
  temporary (like CONV_STACK). Coordinator: decide whether this is acceptable source style (it is needed for
  0x877D0, 0x73AE0, 0x165940 and the frames of 0x1A6A0/0x1AD00); the PC port can drop it.
- screen_standins.h / widget_standins.h / online_standins.h / fe_standins.h: stand-ins of originals with 8-aligned
  frames (alignscan kind ebp8/realign8) could carry ALIGN_NEED() by default; kept opt-in (SS_R7B) here because it
  changes every caller's frame. A sweep with progress.py per TU would show which TUs gain.
- 0x14ECB0 etc. (R7a) are the depth-1 NEED rule seen from the callee's side.

=== Proposed config/symbols.csv rows ===
(none: no new addresses identified)

=== Regression check (full progress.py, build/esc5_before.json vs build/esc5_after.json) ===
- Before: 1539 matched / 2049 attempted; after: 1582 / 2082 (other batches ran concurrently).
- Gained from esc5: 0x877D0, 0xEDA80, 0x73AE0, 0x165940, 0x2EB50, 0x42AD0, 0x693F0, 0x69440 (8). The other 38
  gains are concurrent batches (flow, screens, widgets, traffic).
- Lost: frontend/flow/menuflow.cpp 0x64230/0x64470/0x64480 -> no results: its harness no longer links
  ("unresolved external C_vt_003AC148::Slot1(int,int,int,int)") because include/frontend/menuflow.h was edited at
  21:23 by another agent (C_vt_003AC148 now declares Slot1; src/frontend/flow/C_vt_003AC148.cpp edited 21:23:35).
  esc5 did not touch menuflow.h / menuflow harness. Fix: define C_vt_003AC148::Slot1 in
  harness/frontend/flow/menuflow.drv.cpp (or link C_vt_003AC148.cpp). No other function lost; screens_026 (11/11),
  race_001 (9/12), worldtime (10/13), water (4/4), eatrax (3/5), widgets_010 (3/4), screens_002/006, C_vt_003AC138
  (3/4) checked with TU filters as they changed.

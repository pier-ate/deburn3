h9v: vehicles and traffic, eighth pass (decomp-escalation, Opus)
================================================================================
2 new harness MATCHes (0x111CD0, 0x10E690), both also 0 in the whole-program relink; 0x113960 now 0 in the relink too.
7 more functions closer. 0 matches lost. Behaviour bugs found: none.
Scores: harness = tuscore.py; link = relink of ltcgfull_h7 with the ten files of build/coord/h8v_tus.txt
(dllcmp --mask rules), "h8v" = build/relink/h8v. Sizes were not collected (column "-").

FILES CHANGED (all five existed; no header, harness or config file changed)
  src/vehicle/surfaces.cpp
  src/vehicle/crashprops.cpp
  src/vehicle/vehicle_004.cpp
  src/vehicle/playercarrumble.cpp
  src/traffic/C_vt_003B1188.cpp

TABLE  va | size | status, harness old -> new | attempts | note
0x111CD0 | - | MATCH 457 -> 0 (link 503 -> 0)       | ~60 builds  | no slot locals, kind tests as __forceinline helpers on the slot (rule 1); one `def` for both cars (rule 6); HandleCrashedPair's pair pinned to the stack (link 40 -> 0)
0x10E690 | - | MATCH 2 -> 0 (link 109 -> 0)         | ~40 builds  | {hi, lo} corner struct, pointer to TransformPoint's result (rules 2-4)
0x113960 | - | MATCH, link 159 -> 0                 | 1 relink    | job a: CrashKindIsLow (0x10C550) is `extern inline __declspec(noinline)`: callers treat it as clobber-all
0x126520 | - | NONMATCHING 491 -> 54                | ~1000 builds| rules 1, 6, 7. Left: stack slots only (Length()'s temporary shares the hinge slot in the game, v's slot in ours)
0x115130 | - | NONMATCHING 376 -> 329 (link 470 -> 438) | ~250    | range / force lookups with an early return, no typed car local, two product orders. Left: frame 0x10 too large, car in EBX / mgr in ESI
0x10AC20 | - | NONMATCHING 257 -> 186               | ~300 builds | no matrix pointer locals, total first and n1 a copy, `axis` reused for the contact centre in A's space. Left: frame 0x1008 vs 0xff8
0x11ECF0 | - | NONMATCHING 319 -> 292 (link 292)    | ~150 builds | the three flags are NOT volatile (one MATCH_VOLATILE exception removed from each; `slide` still needs it: 363 without)
0x112E70 | - | NONMATCHING 222 -> 215 (link 215)    | ~230 builds | crash-path racer test through SlotIsRacer
0x10DD20 | - | NONMATCHING 175 -> 168 (link 203 -> 196) | ~450    | `flags = 0.0f > dot ? 1 : 2`
0x10B500 | - | NONMATCHING 125 -> 119               | ~1580 builds| declaration order and scope only; every row left is a stack slot
0x113890 | - | NONMATCHING 33 (link 47 -> 33)       | 12 forms    | CONV_STACK(pair); six new forms with the slot pointer read twice: 33-52
0x10FCE0 | - | NONMATCHING 212                      | 75 builds   | 209 found (build/agent_h9v/i1.best), not applied: order of locals only. Facts: d2 and w share a slot; `*p + d1*sR` operand order differs between x and y
0x10A490 | - | NONMATCHING 6                        | 14 forms + sweep | no gain
No gain from the one-step sweep only (mut.py, about 60 s each, no hand forms): 0x18CBC0 2, 0x18C510 15, 0x18E2F0 18,
0x18D790 27, 0x104E20 6, 0x109560 6, 0x11A8F0 6, 0x11A810 18, 0x117520 17, 0x122500 11, 0x122830 18, 0x125100 13,
0x110AF0 14, 0x107950 65, 0x105BD0 71.
Diff read, no form built: 0x125E20 141 (`right` lives in XMM3 in the game), 0x11AEF0 189 (a zero forwarded at the top).
NOT ATTEMPTED: 0x1084E0 314, 0x118410 358, 0x117870 395, 0x1A7910 76, 0x18FFB0 64, 0x110420 45, 0x111750 37,
0x121B50 27, 0x11F890 20, 0x11C7C0 959, 0x11D460 1289, 0x123FD0 616; the harness repair of 0x116E30 (60) and 0x121560
(2), which stay 0 in the link with their source untouched. No parameter order was swept.

RULES (for ltcg-matching.md)
1. Members re-read at every use = no pointer local in the source. If the game reloads `pair->a` / its type byte per
   test, write the tests as `__forceinline` helpers that take the object, not the byte. 0x111CD0 457 -> 204 from this
   alone; 0x126520 491 -> 285 (tq, carInv, pm dropped); 0x10AC20 (prevA, prevB, row-3 pointers dropped).
2. Two box corners copied together are one 32-byte struct {CVec4 hi, lo;}: it goes in the large-object area above the
   16-byte locals (0x10E690 2 -> 0).
3. `const CVec4 *at = &TransformPoint(..)` matches where `const CVec4 &at` and `CVec4 at = ..` are 63 and `.v` is 23
   (0x10E690).
4. Copy with `.v` where the whole-program link otherwise calls CVec4::operator= out of line (0x10E690 link 109 -> 56).
5. A small callee whose callers spill everything across the call is `extern inline __declspec(noinline)` in the owning
   file (0x10C550: 0x113960 link 159 -> 0).
6. A vector transformed in place, or one variable used for two values in turn, shares one stack slot. Read the game's
   frame first and give two values one name where their slots agree: 0x126520 285 -> 123 -> 58 (g, vel, f, hinge);
   0x111CD0 14 -> 0 (def); 0x10AC20 (axis).
7. A second read of the same pointer member (`pm = X; dst = X; *dst = F(.., pm->row[3])`) stops VC from keeping
   `&row[n]` over the call (0x126520 58 -> 54).
8. Re-test old MATCH_VOLATILE locals whenever a function has moved a lot: the flags of 0x11ECF0 were volatile because
   plain once scored 944 against 939; now plain is 292 against 319. But check the link as well: wide / narrow of 0x115130
   score the same in the harness (329) with only one of them volatile, and the link got worse (438 -> 478), so both stay.
9. A link-only register parameter of a function called once from an aligned frame can be pinned with CONV_STACK in the
   source with no harness cost (0x113890, pair in EBX: link 47 -> 33 and its caller 0x111CD0 40 -> 0).
10. Renaming a variable does nothing if VC already splits it into separate webs (0x126520, v -> f).
Lead: 0x10AC20 loads all three head dwords of each CHull and stores the first to a slot it never reads. That looks like a
struct copy of the hull's head, but every copy form is 215-342, and three plain int / pointer locals are 186 at best.

TOOL BUG, worth a re-run
  The older v.py copies hide a score of 0 in `--top` mode (`x.get(VA) or 9999` puts a match at the bottom as 9999), so
  earlier passes may have built a MATCH and not seen it. Affected: build/agent_{h2f,h2h,h4e,h4h,h5p,h5v,h6a,h7a,h7v,
  h8a,h8v}/v.py. Use build/agent_h9v/v.py (fixed) as the base for new copies.

CONTEXT DIFFERENCES STILL OPEN (harness / link): 0x110420 45/121, 0x111750 37/86, 0x115130 329/438, 0x118410 358/418,
  0x11A810 18/23, 0x11A8F0 6/23, 0x117870 395/672, 0x11AEF0 189/558, 0x10DD20 168/196; MATCHes at 2-4 in the link:
  0x1068A0, 0x109270, 0x1A7210, 0x18C2C0, 0x18D0E0.
  Not checked in a link: 0x126520, 0x10AC20, 0x10B500 (their files are not among the ten).

CHECKS
  progress.py --force --no-map: crashprops 20/21, surfaces 30/37, vehicle_004 11/13, C_vt_003B1188 22/28,
  playercarrumble 47/58; no DRIFT or error. tuscore --cmp against the pre-edit snapshots: 0 lost in all five.
  Relinks used: 3 of 4 (h9v_1..3, deleted). In the last one surfaces.cpp had CarMgrCall's `wide` without MATCH_VOLATILE;
  that was put back afterwards (link score 438 is from h9v_2, which had it). The final text itself was not relinked.
  0x111CD0 0 and 0x113890 33 are from h9v_3.

MERGE ITEMS: none.  SPLIT CORRECTIONS: none.  symbols.csv rows: none.
Scratch: build/agent_h9v/ (specs a1..m3, *.best). No background job left running.

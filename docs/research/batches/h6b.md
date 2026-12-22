Batch h6b (Opus): crash effects (corona) and rendering, sixth pass
==================================================================
src/physics/corona.cpp 36/54 -> 40/54. 4 new harness MATCH, 4 closer, 0 lost. No rendering function moved.

va        size    score        status        attempts                     note
0x1871E0  -       539 -> 0     MATCH         ~390 climber + 45 forms      boost flame glow: typed structs, SFxRandRange spans, unnamed copies
0x181130  -       130 -> 0     MATCH         ~560 climber + 100 forms     FxDoVehicleGlass; its parameter is SFxGlassCar * now
0x181610  -       77 -> 0      MATCH         117 climber builds           DoVehicleSteam
0x180EE0  -       62 -> 0      MATCH         ~55 climber builds           FxSub180EE0
0x187E40  -       149 -> 54    NONMATCHING   371 climber + 91 forms       all 413 instructions are the game's; 48 stack-slot rows + 2 moved left
0x184BE0  -       210 -> 99    NONMATCHING   ~990 climber + 145 forms     frame one 16-byte slot short; 1.0f loaded before v2, game after
0x17FB10  -       110 -> 27    NONMATCHING   ~1,000 climber + 330 forms   car->def one row early; count in EAX (game ECX)
0x17F360  -       75 -> 56     NONMATCHING   ~250 climber builds          mulss factors crossed in some of the 8 unrolled copies
0x181780  -       54           NONMATCHING   341 climber builds           no change: the game keeps `bit` in BL and spills pt/mask/n (annotation not updated)
0x1834E0  -       126          NONMATCHING   278 climber builds           117 at best, not landed: start/pos homes still exchanged (build/agent_h6b/e11.best)
0x488A0   -       62           NONMATCHING   173 climber builds           no change: corner / scale / centre helper forms all 62 or worse
0x4A470   -       120          NONMATCHING   399 climber builds           tidy per-vertex helper forms reach 173 only
0x43FC0   -       49           NONMATCHING   1,153 climber builds         no change: height XMM4 (game XMM5)
not attempted: 0x17E8A0, 0x182CB0, 0x1868A0, 0x1807C0, 0x181A80, 0x3BA10, 0x32930, 0x367C0, 0x33740, 0x33130, 0x17F7E0,
  0x40B90, 0x393C0, 0x2F650, 0x31AB0, 0x2EF90, 0x4D310, 0x4AE40, 0x49AD0, 0x365D0, 0x35A80, 0x461C0, 0x3AAD0
  (I read the source and notes of 0x17E8A0, 0x181A80, 0x3BA10, 0x365D0, 0x461C0 and 0x49AD0, and built nothing for them.)
Item 4 (0x1A6070 / 0x186030): dropped on the coordinator's message (0x186030 matches in build/ltcgfull_h6).
0x17EE00: skipped on the coordinator's message (known loop-bound artefact).

New rules
---------
1. A point or direction copied before a TransformPoint / TransformDirection call is often an UNNAMED argument copy:
   `TransformPoint(m, CVec4(x.pos.v))`, not `CVec4 p; p = x.pos; TransformPoint(m, p)`.
   0x1871E0 202 -> 22, 0x181130 130 -> 47, 0x17FB10 110 -> 97 (all stack-slot rows gone), 0x180EE0.
   `CVec4(x.pos)` (memberwise) is much worse than `CVec4(x.pos.v)`. Counter-example: 0x181610 matches with the named copy.
2. Try removing a depth-0 `__forceinline` call wrapper around an inline: its result is read from the wrapper's slot, the plain
   inline's through EAX. 0x187E40: 149 -> 54 together with three small orders (B0 load, `rate * amt`, `k * k` before dir); I did
   not measure the wrappers' share on its own. The wrappers were added when the plain call expanded here (esc496); it no longer does.
3. Component loads that come before the arithmetic are named locals: `float az = e[2], ly = e[1], hy = e[5], ax = e[0];`
   and then the three component statements. The declaration order is the load order. 0x17FB10 66 -> 27.
4. Random spans are SFxRandRange structs set by an inline (r, lo, hi) helper, and the hi product is computed first (0x1871E0; same
   code as the written-out form in 0x184BE0). A product added to a base loaded after it is a declared-then-assigned local,
   `CVec4 dz; dz = scale * t; Vec4Add(base, dz)`: 0x184BE0 99, against 135 for `CVec4 dz = scale * t`.
5. A loop over a byte count runs on the byte or on `for (int i = 0; n; i++, n--)` with an indexed array (`test al,al; je; movzx`): 0x1871E0.
6. A matrix copied row by row, with `def` read partly through a local and partly through the member, fixes an EAX/ECX/EDX rotation:
   0x181130 (either form alone 68 / 99, mixed 0) and the second `def` load of 0x181610.
7. Cast a parameter in the prototype, not into a local copy (`SFxGlassCar *car` as the parameter): 0x181130 57 -> 11.

Behaviour bugs: none found in the functions worked on.
Merge items in other headers: none.
Split corrections: none.  symbols.csv rows: none.

Files changed
-------------
src/physics/corona.cpp
include/physics/corona.h       (FxDoVehicleGlass takes SFxGlassCar *, forward declaration added)
build/reports/h6b.txt
No harness, src/render or include/render file was changed.

Checks
------
- progress.py --force --no-map physics/corona.cpp after the last edit: 40/54, no DRIFT or error line.
  tuscore --cmp against the baseline saved before the first edit: 8 changed, 4 gained, 0 lost.
- The seven other TUs that include corona.h (ai/C_vt_003A9398, vehicle/vehiclemodel, world/world_001, render/render_006,
  audio/audio_014, world/trafficmodels, debug/entitymgr) were rebuilt after the last edit: 0 changed, no DRIFT.
  LIMIT: their comparison scores were saved from the harness builds on disk AFTER the header edit, not before it. If another
  agent rebuilt one of those TUs in between, the comparison would not show a change caused by the header.
- datacheck --report, corona rows: only 0x17EE00 (STR, there before this batch) and 0x17E8A0 (operand-order rows, not edited);
  none for the functions changed here.
- Not run: any whole-program link. The four MATCHes are harness evidence only.
- No background job of mine is running.

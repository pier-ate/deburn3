esc48_constsched report (2026-10-12)

Result: 4 matched / 5 attempted (+1 one-try probe) / 8 assigned. No match lost in any touched TU.

TU counts (build/progress.json, per-TU harness MATCH / attempted)
  before: math_001 12/27, render_001 1/5, C_vt_003AB478 1/6, C_vt_003AB4D0 11/42, corona 13/54, score 48/72,
          vehiclemodel 20/34, vehicle_001 8/19
  after:  math_001 13/27, render_001 1/5, C_vt_003AB478 2/6, C_vt_003AB4D0 12/42, corona 13/54, score 48/72,
          vehiclemodel 21/34, vehicle_001 8/19

va | size | status | attempts | note
0x0018D020 | - | MATCH | 1 | +0x133C/+0x1348 (stride 0xC) written as a 2-trip loop over a 12-byte struct array (CModelFlat::m_133c[2], local struct in vehiclemodel.cpp); the unrolled loop ends a scheduling region so `mov edx,1` lands right before the +0x19AA store
0x000B95B0 | - | MATCH | 1 | trailing +0x24/+0x38 clear written as a 5-trip loop; `mov dl,1` stays at its first use (after the 0x65 store)
0x000D7F00 | - | MATCH | 1 | +0x30..+0x3C and +0x1F0..+0x200 groups written as loops; float-zero `xor edx,edx` and `or edx,-1` both land right after them
0x001B0820 | - | MATCH | 1 | crossing block as `if (...) { result = 1; ...; out->c.x = r - m; }` falling into one shared `return result;` (was early `return result` + sunk `mov eax,1`)
0x0017F6E0 | - | NONMATCHING | 1 | `while (n--)` without the if: score 30 (worse), reverted; loop-preheader order, not the constant cause; note updated
0x00104840 | - | not-attempted | 0 | store order around the inline memset (not a constant load); left
0x000F2010 | - | not-attempted | 0 | two induction-variable zeros around `push esi` (prologue); left
0x00197260 | - | not-attempted | 0 | mulss operand order with g_frameTime; left

Compile-and-compare runs: ~14 (12 labs + 6 real-TU scores).

New matching rule (ltcg-matching.md "esc48_constsched", RULES.md line added before esc50):
- In a straight-line store run, VC 7.1 /O2 loads a constant used >= 2 times (shared register) at the top of the
  run, whatever its type (bool/char/int/enum/float), use count, inline helper, copied-from-field, cast pointer,
  interleaved global stores, `this` stored to a global, /G5 or /G7 (labs 1-6, 9). volatile moves it only partially.
- A FULLY UNROLLED LOOP in the run changes that: a loop before the first use stops the load rising above the loop
  (lab10 Lab1/Lab3); an unrolled loop of >= 4 stores after the uses keeps the load at its first use (lab12 u5/u6/u7
  vs u1 with 3 stores; lab11 k2). Matched 0x29B40 and 0x2D3A0 already show it (lab8).
- Fix: write equal-stride field groups as constant-trip `for` loops, placed so the loop ends right where the game
  loads the constant.
- Return-value variant: `mov eax,1` at block head in the game, at `ret` in ours = one shared `return result;` merge
  instead of an early return (0x1B0820).
Labs: research/esc48_constsched/lab1.cpp .. lab12.cpp (run line in each header).

Further candidates for batch agents (game loads a constant at its first use with the register free, in a
non-matching function; from build/agent_esc48_constsched/scan.py, 48 sites; check each diff before applying):
0x22F60 0x2EF90 0x4A470 0x4DA90 0x50A70 0x51650 0x56DB0 0x5E6C0 0x5FD30 0x6DD70 0x769F0 0x79880 0x79A00
0x82010 0x837F0 0x8D490 0xA86D0 0xACB90 0xCE2B0 0xDC3E0 0xE21D0 0xFBF50 0xFC420 (and more: rerun scan.py).

Split corrections: none.
Merge items for header owners: none (no shared header touched; CModelFlat is local to src/vehicle/vehiclemodel.cpp).
Proposed symbols.csv rows: none (no new addresses).

Files changed:
  src/vehicle/vehiclemodel.cpp          (CModelFlat m_133c[2]; ResetModelState loop; annotation)
  src/frontend/widgets/C_vt_003AB478.cpp (Init 5-trip loop; annotation)
  src/frontend/widgets/C_vt_003AB4D0.cpp (Init two loops; annotation)
  src/cg1/math/math_001.cpp             (SphereTest shared return; annotation)
  src/physics/corona.cpp                (annotation only)
  docs/research/ltcg-matching.md        (section esc48_constsched)
  docs/RULES.md                         (one line)
  research/esc48_constsched/lab1..lab12.cpp (new labs)

# w7c: score/score 0x1935F0 ScoreUpdate (main), vehicle/playercarrumble 0x11AEF0 (second)

va | size | status | attempts | note
0x1935F0 | 3014 | NONMATCHING | ~25 builds + 1 permuter run (840 s, 8 workers) | 391 -> 341 (harness, tools/tuscore.py --cmp: 0 lost, 0 gained; score/score.cpp 61/73 before and after)
0x11AEF0 | 3302 | NONMATCHING | ~4 | 253 -> 251 (39/58 before and after, 0 lost)

No MATCH lost. No shared header touched (the only harness change is a TU-local stand-in, see below).

## 0x1935F0 ScoreUpdate

### Convention finding (harness, not source)
`tools/harness.py` ended with `conv verdict: conventions differ: fix the driver/stand-in first (0x1204c0 ...)`: the stand-in
`CVehicle::Func_1204C0` in harness/score/score.fold.cpp was `g_sfSink[2] = (int)this + (int)(t*t)`, which LTCG homed
in ECX; the game's 0x1204C0 is this=EAX, t=XMM0 with an aligned frame (`push ebp; and esp,-16`, as the stand-ins in
harness/vehicle/vehicle_001.standins.cpp and vehicle_005.slot0.cpp). Rewritten as `ALIGN_NEED(); g_sfSink[2]=(int)this; g_sfT=t; g_sfOp();`
(+ `#include "common/align.h"`): conv line now SAME. The score did not move by itself (391 -> 391) but the rest of
the work is now on the code, and the `lea edx,[eax+eax*2]` / `mov ecx` rows around the call keep the game's EAX
(the old verdict said work on the harness first). Frame size is `sub esp,0x14` on both sides now (w6d's "frame 0x14 vs 0x24" is gone).

### Block map (game -> source), with what is still different
| game block | source | status |
|---|---|---|
| prologue, ScoreComboUpdate, racer pos copy, canRetire | head of ScoreUpdate | match |
| switch dispatch: sub eax,0 / je case0; dec / je case1; dec / je case2; default CBoostBar::Update tail | `switch (P_(int,0x27C))` | match; VC lays the bodies out in reverse source order (default, case 2, case 1, case 0), same as the game |
| case 2: [0xC]=now-280; [0x2C8]; `28C == -1` -> StartLap else gate A/B | case 2 | game hoists `mov esi,edi` above the 28C test and has its own `call StartLap; jmp end` (3 StartLap sites: case 2 +0xF0, case 1 +0x175, case 0 +0x361); ours cross-jumps all three into one tail at the end of case 0 and puts `mov esi,edi` beside each call. NOT fixed |
| case 2 gate test | `P_(0x2E0) >= P_(0x2DC) + 1` | 356 -> 341; game `cmp edx,[2e0]; jl B` (B taken, A fall-through); the plain `2DC < 2E0` compiles the other polarity (`jge A`, B falls through) and so does `2E0 > 2DC` (357) and the A/B-swapped forms (354); only the `>= x+1` spelling flips it (it costs two instructions `mov eax,[2e0]; inc edx` but fixes the layout) |
| case 1: rolling start | `P_(0x280) >= 0 && now > 280` | match modulo the shared StartLap tail |
| case 0: grid countdown, `kind = ReplayType()==2` | chain with `goto notStarted` | `kind && A0` arms swapped (`!(kind && p[0xA0])` first) and `!(x >= 0.0f)`: the game's `comiss x,[0.0]; jb ns` is the NaN-taking form `!(x >= 0)` (ours had `0 < x` shape `jbe`, NaN goes the other way); layout unchanged: ours puts ns right after the compare chain, the game after the GO block (+0x368). The game also has a spurious `test al,al; jne ns` (al = p[0xA0] still, always true there) at +0x1E6 that none of: redundant `if (p[0xA0]) goto ns`, a `started` bool, if/else instead of goto reproduce (VC folds it) |
| position/air/stat tails | | air points now through MvpScorePoints (`mov edx,[4c]` first, `add [edi+0xb8],eax`: rows 575-582 gone), `P_(0x3AC) + g_frameTime` (sum operand order: `movss xmm0,[g_frameTime]; addss xmm0,[3ac]` as in the game); `p[0x2D6] = 0` stays imm (game `mov [..],al`; `= p[0x11E]` folds to imm too) |
| else branch (racer wrecked/finished) | `if (racer[0x18FA] || racer[0x18FB])` | arms written in that order now (same code) |
| `or ebx,-1` | stores 3E8/3EC/5B4 | ours hoists `-1` into EBX before the 179C test (callee-saved: it crosses the CalculateScoreForTakedowns call) and uses it for all four uses (two stores, cmp and store of 5B4); game: `or eax,-1` right after that call for the two stores, `cmp eax,-1` / `mov [5b4],0xffffffff` with immediates. Tried: `unsigned` compare+store of 5B4, chain assignment `3E8 = 3EC = -1`, a local `int none = -1`: no change (356/355). This one register also shifts the position block (hi/lo) |
| position block, stat tails | | register noise from EBX above |

### Permuter run (tools/permuter.py score/score 0x1935F0 --time 840 --jobs 8), best 296
It found: the `>= x+1` gate form (kept), flip_if on the else-branch (no code change), chain assignments
`p[0x3C9] = p[0x3C8] = 0` (no change when tried alone), a `while (i < n)` for the 0x558 loop, nested ifs, and a
structure that lays the countdown out like the game (ns last: 296). That 296 is NOT usable: it moved
`*(int*)(racer+0x179C) = 1` inside the `if (racer[0x27D8] != 1)` Reset block and dropped the `now = g_worldTime`
re-read, i.e. changed behaviour (the game stores 179C on every path: `mov [eax+0x179c],esi` at +0x26D is reached from both
`jne +0x267` and `je +0x267`). Applying only the nested-if part of it was 351. The layout lever is somewhere in how
the join after the 179C block is shaped; the next worker should try to keep the game's store-on-all-paths but
make the ns branch not mergeable with the GO chain (the game's chain has two independent decisions, ours folds them into
one `jae GO`).

### Follow-ups
- Make the three StartLap calls separate: VC merges `mov esi,edi; call X` when the tail falls into the common
  successor; in the game case 0's tail is `call; jmp end` because ns is laid out after it. Fixing ns placement probably fixes this too.
- `or ebx,-1`: the game's constant is a short-lived EAX temp; ours is a function-wide EBX. A source form where the two
  stores are one inline helper (CVec2-style pair store) is untested.

## 0x11AEF0 CVehicle::Func_11AEF0

253 -> 251: the -1000 force through named `float mass = ...; float k = -1000.0f;` locals (plausible source, tiny gain). Left, with evidence:
- the a/b Dot temp: game `Dot -> temp 0xc -> a (local 0x10)`, then `b` Dot -> temp 0xc -> b in place, then `row0*a` first; ours writes a to 0x10 directly and evaluates `row2*b` first (VC evaluates the arguments of the free function `MvpAdd(row0*a, row2*b)` right to left). `MvpAdd(row2*b, row0*a)` (w4c: 281) swaps the product order but costs elsewhere; a member `operator+` (this evaluated first) would keep both orders: untested, CVec4 has no member `operator+(const CVec4&)`.
- slotrefs: game rec = S 0x24 (own slot, lowest), ours rec shares S 0x44 with the n=11 object (disjoint lifetimes: rule 4 of "w6a: stack slot order"); the game's rec lifetime overlaps something that ours' does not. Compare: game S0x24 {lea 1, st 1 + four field stores}, ours rec fields at S 0x44..0x50 and S 0x24 holds a 4-ref temp.
- head pointer: `mov ecx,[edi+0x200]` hoisted to the top in ours (EBX/ESI zero order swapped `xor ebx,ebx; xor esi,esi`), the game loads it after `cmp eax,esi` into EAX and reloads per iteration; that is what makes 67 `!r` rows.

## Merge items
1. harness/score/score.fold.cpp: Func_1204C0 stand-in now this=EAX with an aligned frame (TU-local; verified score/score.cpp 61/73 unchanged, vehicle TUs untouched).
2. Rule candidate for ltcg-matching.md (one line for RULES.md): "a float compare against 0.0 that the game emits as `comiss x,[0.0]; jb` is `!(x >= 0.0f)` (jb takes NaN); `x < 0.0f` compiles `xorps; comiss 0,x; jbe` (NaN goes the other way) and flips the arm layout" (0x1935F0 case 0).
3. Rule candidate: "an int test `a < b` whose arms the game lays out B-taken / A-fall-through: `b >= a + 1` flips VC's polarity where `a < b`, `b > a` and swapped arms do not (0x1935F0 case 2: 356 -> 341)".
4. Permuter lesson: its semantic guard let through a variant that moved a store into a conditional and dropped a reload of a global (0x1935F0 best 296): diff best.cpp against the source for stores that changed path before trusting a score.

## Files changed
- src/score/score.cpp (ScoreUpdate)
- harness/score/score.fold.cpp (Func_1204C0 stand-in)
- src/vehicle/playercarrumble.cpp (Func_11AEF0: mass/k locals, annotation)
- docs/research/batches/w7c.md

Scratch: build/agent_w7c/ (mine, deletable).

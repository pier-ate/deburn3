# w9d: ai/ai_014 GenerateTarget 0x16C4B0 (main), physics/physics_002 0x12FA40 SpawnDebrisPiece (backup)

Harness totals before/after (tools/progress.py, ai_014 and physics_002 TUs): 3453 matched -> 3453, 0 lost, 0 gained.
ai_014 TU tools/tuscore --cmp: 13/20, 0 changed beyond the target, 0 lost.

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x16C4B0 GenerateTarget | 3407 | NONMATCHING | 836 -> 455 | frame now 0x68 (the game's); rules below |
| 0x12FA40 SpawnDebrisPiece | 1175 | NONMATCHING | 138 -> 58 | behaviour fix (`one != 2`), def through the parameter; convention now SAME (eax ecx, ret 0x2c) |

Attempts: GenerateTarget 23 tryfn builds (best.cpp = 455), SpawnDebrisPiece 14 (best 58).

## 0x16C4B0 GenerateTarget: block map and what changed

| game | block | source |
|---|---|---|
| +0x00..+0x3C | prologue, mode = owner[0x1BF4] when owner[0x1BFC]==0 and owner[0x1BF8] in {1,2} (slot [esp+0x1C]) | unchanged |
| min scan | first = m_442; minFree/minC over first..m_441 (MinF/MinC inline as store/load/minss) | `first` local, only the first element and the loop start use it |
| 16C609.. | `if (4 > minFree)`: lo = m_442 re-read here (EDI), thr = minFree-0.2, t = max(thr,0), then four scan loops | `int lo = m_442;` first statement of the block |
| loop 1 (i up) | d = i - m_440 against hi8 = m_441; arm A (d > hi8): `t > f` -> `i--; break`; arm B (d <= hi8) placed after the loop bottom: `t > f` -> `f < minFree` break else continue; common: `if (f >= prev) t = f - 0.2; prev = f` | plain loop with `i--; break;` and `else if (t > f) { if (!(f >= minFree)) break; i++; d++; continue; }` |
| loop 2 (j down) | `if (t1 > FS(j)) { j++; break; }` | same, no goto tails |
| L = Clamp((i+j)/2, 1, 255) | MMX clamp (two stack qwords) | unchanged |
| loops 3/4 | mirror of 1/2 with k down / m up and FS(k) re-called in the common part | same rewrite |
| R = Clamp((m+k)/2, 0, 254) | | unchanged |
| m_490/m_498/m_494/m_49c loops | wl = inv * m_490 and wr = m_494 * inv are live in registers/stack across the later loops; `leftSum = m_498 + wl`, `rightSum = wr + m_49c` are computed right after the m_49c loop (before the risk loop) and spilled to [esp+0x2C]/[esp+0x28] | locals wl, wr, leftSum (declared first: it takes the lower XMM), rightSum |
| risk loop | acc over m_a[m_442 .. +m_440) with `m_a[idx] > 1 && < 5` | index loop (kept) |
| L/R side choice | L arm (m_4ac = 1) is the fall-through, R arm (m_4ac = 2) after | `if (!(...R conditions...)) {L} else {R}` written as the De Morgan form |
| mc loop + chain | `for (a<b)`, then mc < 10 / 20 / 30 else (branch 1) ratio > 0.9 / 0.95 else default | one else-if chain in both branches: the game's `if (a < b)` guard is only the loop's entry test (mc starts at 500, the compiler folds the chain away), no `goto done` |
| done | pos, m_470, IsNearZero, GetSpeed twice, Length, Normalise, m_4ae/m_4ad bytes | `m_owner->m_car` re-read at every use (no `car` local) |

Score steps: 836 -> 755 (loops 1/2 plain) -> 657 (loops 3/4) -> 647 (`!(f >= minFree)`) -> 612 (wl/wr/sums as locals) -> 563
(mc chain without guard/gotos) -> 562 (L arm first) -> 557 (leftSum declared first) -> 483 (`lo` re-read) -> 481 -> 455 (no `car` local).

Left (455): (a) 109 stack-slot rows: the game packs the Clamp qword temps and the CVec4 temps differently (the game's scalar
spill slots start at [esp+8], ours at [esp+0xC]; ours has the CVec4 temp at 0x40/0x50/0x60 where the game has 0x30/0x50/0x60);
(b) the free/cover scale constants take xmm4/xmm3, the game xmm3/xmm4 (swapping the order of the two min-loop statements: worse, 502/496);
(c) the risk loop: the game walks a pointer (`lea ecx,[ebx+edi]` with ebx = -0x40 - this loop-invariant, count in a stack slot),
ours an index loop; a pointer walk (`risk - m_a`, `(int)risk - (int)m_a`) gives a second induction variable (603 / 544);
(d) else branch: the game holds `&m_owner->m_car` in EDI (lea edi,[ebx+0x2440]) and reloads m_car with `mov edi,[edi]` after the
operator* call; ours keeps the m_car value in EBX (no reload) and the owner in EDI; an opaque GetSpeed stand-in (g_sink store) did not
produce it (514); (e) the branch-1 default `m_488 = owner->0x1D0` is merged with the branch-2 copy in ours (different registers in the game).

## 0x12FA40 SpawnDebrisPiece: what changed

1. **Behaviour fix**: `if (c != 2)` -> `if (one != 2)` (src line of the `fx->m_17c = v->Length() * m_024` block). The game's
   `cmp edi, 2` at 0x12FD72 follows `mov edi, [ebp+0x20]` at 0x12FBBF (`one`, stored to m_040 at 0x12FBD1); c (EDI from the
   entry) is dead after the size-class test `cmp edi,6 / 0xA`. Score 138 -> 125 and c moved from the stack to a register.
2. **Convention**: the height reads `def->model->anchorA.z - anchorB.z` through the *parameter* (`(const SCarDefinition *)def`),
   not `fx->def` (the game's EBX = def up to 0x12FB10, `mov eax,[ebx+0x40]`). With `fx->def->model` ours preloaded `def` into ECX at
   entry (the scratch register c should arrive in); now `conv: SAME` (regs[eax ecx], ret 0x2C) and the score is 58.
   Rule: a stack parameter the game keeps in a callee-saved register (EBX = def) must be *read through the parameter* in the source;
   re-reading it through the stored member (`fx->def`) makes the compiler spend a scratch register early and pushes a register
   parameter (here c = ECX) to EDX or the stack.
3. A parameter reorder (esc224: stack params first, c, damage last) leaves both register parameters on the stack (regs[-]):
   reverted, no signature change anywhere (callers in boottask / physics_001 / surfaces and their stand-ins are untouched).

Left (58): `mov eax,[ebp+0xc]; mov [esi+0x1c],eax` (car store) sits before the `two`/`one` stores in ours, after them in the game;
the `lea` for the NormaliseLook / TransformPoint / TransformDirection arguments use ECX/EDX where the game uses EAX/ECX (the
last movaps from the matrix source is before the lea in the game); one stack slot (+0x10 vs +0x14). Moving the m_01c store
within the store list changes nothing.

## New matching rules (for RULES.md / ltcg-matching.md)

- (w9d) Scan loops whose exit steps the index back (`i--` after the break test): write the loop plain, `i--; break;` for that exit
  and `continue` for the other arm; the game's `jmp`-to-latch arm placed after the loop bottom is that form, and goto tails
  (`goto dec1; ... end1:`) give another layout. 0x16C4B0 836 -> 657 for the four loops (+ polarity rule below).
- (w9d) Compare polarity: the game's `comiss f,x; jb break` is `if (!(f >= x)) break;`; `x > f` or `f < x` give `comiss x,f; ja`
  (different rows: 657 -> 647).
- (w9d) A guard that only protects a loop which sets the value the following chain tests (`if (a < b) { for (..) mc = Min(mc, ..);
  if (mc < 10) ..; }` with mc starting at 500) is the compiler's entry test: write the loop and the else-if chain with no guard and no
  gotos; the game then lays the arms inline in the first branch and the second branch jumps into them (612 -> 563).
- (w9d) Values the game keeps in XMM/spill across later loops while also storing them to the member (`m_490 = inv*m_490` then
  `m_490 != 8` far below) are locals in the source (`float wl = inv * m_490; m_490 = wl;`); a sum used only by a late condition
  (`m_498 + wl`, `wr + m_49c`) is a local computed where the game computes it (before the loop in between): 647 -> 612.
  Declaration order of two such locals decides which gets the lower XMM (leftSum first: 562 -> 557).
- (w9d) The game re-reads `m_owner->m_car` at each use where we had a `car` local (done tail of 0x16C4B0: 481 -> 455); and
  `int lo = m_442;` declared where the game reloads it (after the min scan), not hoisted to the top (557 -> 483).
- (w9d) An `if (c != 2)` that the game compiles as `cmp edi, 2` after EDI was reloaded with another parameter is a wrong-variable bug
  (0x12FA40: `one`, not `c`). Check `cmp reg, imm` against the register's last write when a param is "dead" in the draft.
- (w9d) 0x12FA40: read a callee-saved-register parameter through the parameter, not through a stored member (see above): the
  entry convention followed (c: stack -> EDX -> ECX).

Suggested RULES.md line: `(w9d) plain loops with `i--; break;` / `continue` (not goto tails) for scan loops that step back; `comiss f,x; jb` = `!(f >= x)`; a loop-entry guard whose chain folds away is no source guard; late-used values/sums are locals; read a register-homed stack param through the param (0x12FA40 def: conv SAME), and check `cmp reg,imm` against the register's last write (`one != 2`, not `c`)`.

## Merge items
- None for headers, symbols or other TUs. (A parameter reorder of SpawnDebrisPiece was tried and reverted: it would need all five declarations
  physics_001 / boottask / surfaces (x2) / harness stand-ins, and it did not help.)
- symbols.csv: nothing new.

## Files changed
- src/ai/ai_014.cpp (CB3AIAvoidance::GenerateTarget, annotation)
- src/physics/physics_002.cpp (SpawnDebrisPiece: `one != 2`, def through the parameter, annotation)
- docs/research/batches/w9d.md

(harness/ai/ai_014.drv.cpp and harness/physics/physics_002.drv.cpp were edited during experiments and restored to their original text.)

## Follow-ups
- 0x16C4B0: slot layout (see Left (a)); try the pointer-walk risk loop together with a form that stops the second induction
  variable (e.g. the count in `m_440` re-read each time), and the `&m_owner->m_car` address kept across the operator* call.
- 0x12FA40: reorder the car/two/one stores' loads (a named `int carId = (int)car;` after the m_040 store?), then the lea/push
  register ties of NormaliseLook / TransformPoint / TransformDirection.

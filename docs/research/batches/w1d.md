# Batch w1d (wave 1): ai/ai_016, ai/ai_014, score/score, render/water

Result: 0 new MATCHes, no source change kept (every file is byte-for-byte as at the start; all experiments
reverted). Every near-miss in these four TUs already carries 15-54 recorded attempts (the notes were read and
not repeated); the work here was new experiments on the open causes, recorded below so nobody repeats them.

Baseline (progress.py, cached): ai_016 64/82-83, ai_014 13/20, score 61/73, water 11/20.

## Functions

| va | size | before -> after | status | what was tried here |
|---|---|---|---|---|
| 0x178B80 After (+ 0x178AD0 AILaneLerp 11, 0x1792F0 AISplineEval 9, 0x178E10 44) | 407 | 135 -> 135 | NONMATCHING | entry convention, see "After" below |
| 0x1987A0 TradingPaintImpl | 503 | 55 -> 55 (42 reachable, not kept) | NONMATCHING | permuter 900 s, 6 variants, see below |
| 0x195490 DetectAndScoreCrashEscape | 1283 | 39 -> 39 | NONMATCHING | 3 variants of the `K + left` read, see below |
| 0x1959A0 DetectAndScoreTailgating | 817 | 47 -> 47 | NONMATCHING | analysis only (the dead `mov [esp+0x1c],0`) |
| 0x3FA20 RenderEnvCube / 0x3FEE0 RenderLobbyCube | 994 / 992 | 103 / 122 -> same | NONMATCHING | 3 variants, slot-order analysis below |
| 0x172FA0 CalcSpeedMatchSpeed | 1298 | 15 -> 15 | NONMATCHING | analysis only (me=EBX / progress=EDI) |
| 0x16E5E0 AddBox | 1115 | 80 -> 80 | NONMATCHING | analysis only |

## What was learned

### After 0x178B80: R11 is not the limit (re-measured, new evidence)
- The note's "two-register limit comes in through the AILaneLerp edge" was tested by cutting AILaneLerp down to
  `v->After(node, out, unk, out);` (no vector locals, no stores, no Normalise/SegLength; AISplineEval and
  CalculateSplineVectors already stripped by earlier agents): After STILL arrives as regs[eax ecx] + `this` on the
  stack (ret 0xC). Without any caller it gets three registers (at=EAX, node=ECX, this=EDX). So an aligned ancestor is
  not what pushes `this` to the stack here; the presence of a caller whose set-up the callee must serve is.
- Moving `CRoadNode *nd = &seg->m_track->m_nodes[node];` above the KeyNodeFlags call (to give `node` a first use
  that is not the ECX demand): After becomes regs[ecx edx] (node=ECX, this=EDX, at on the stack): worse (185).
- Game vs ours at entry: game `mov ebx,ecx; mov esi,edx; mov edi,eax` then `mov ecx,edi; mov edx,ebx` for
  KeyNodeFlags (so ECX=node, EDX=this-view, [esp]=at, as in all 8 game callers of 0x174050). Ours takes the registers
  in KeyNodeFlags's demand order (at pushed first = EAX, node = ECX, this = EDX) and then loses `this` to the stack.
  The game's order is node, this, at = plain declaration order with `this` pinned ECX. No look-alike exists
  (lookalike.py: none). Open; the cluster After / AILaneLerp / AISplineEval / CalculateSplineVectors (4 NONMATCHING
  functions, 135/11/9/44) hangs on it.

### TradingPaintImpl 0x1987A0
- permuter (score/score 0x1987a0, 900 s, 4 workers, mix): 55 -> 42. The whole gain is ONE change:
  `pb->boostBar.Add(boost)` (the local copy of g_tradeBoost) instead of re-reading `g_tradeBoost`: the boost slot
  moves to [esp+0x14] as in the game. NOT kept: the game reloads the global for that Add (`mov ecx,[0x3F742C]`
  where ours then reads [esp+0x14]), so the 42 trades a faithful row for slot rows; if the local is ever kept
  it is a behaviour-neutral but less faithful form (a tuning constant). Lead: the game's slot map is points
  [esp+0x10], kind [esp+0x14], then boost [esp+0x14] and v [esp+0x10] (shared after the earlier values die).
- Variants (all worse than 55): later `RawAt<CRacer*>(b,0x13F4)` reads replaced by `rb` (68), plus the inner
  `rb` declarations removed (75), rb declared before points (55, same), both (74).
- Why the game spills points: `rb` is re-read into ECX right after Func_197F90 (`mov ecx,[esi+0x13F4]` before
  `add esp,4`), points in EDX, and the combo's `mov edx,[eax+0x148]` needs a third scratch: points goes to a slot.
  Ours loads rb at its use. No source form found that moves that load.

### DetectAndScoreCrashEscape 0x195490 (the `K + left` row)
The game's tail loop reads `left` again from memory (`movss xmm0,[K]; addss xmm0,[ebx]`), ours adds K to the
xmm0 that still holds `left`. Tried (variants.py form): the add through `P_(float,0x440+i*4)` (59), `lim += left`
form (59), `now - left > K` (45, different arithmetic): ours keeps the CSE every time. The other diff is the
traffic call's box/m register swap (game box=ECX, m=EAX).

### DetectAndScoreTailgating 0x1959A0 (analysis)
The dead store is `mov dword ptr [esp+0x1c], 0` placed between `cmp eax,-1` and `je` in the `cur != best &&
time > ..` branch; [esp+0x1c] is the `dist` spill slot (movss'd in the loop, reloaded at 0x195A64) and is never
read afterwards. An integer-zero store to a float slot, hoisted into the jcc gap of the block's first statement.
Nothing in the source of the esc622 history produces it (`dist = 0.0f` is deleted as dead). Leads: it is the first
statement of the branch, so a local of another type sharing the slot (pointer/int zero) assigned at the head of
`if (time > ..)` is the form to try.

### RenderEnvCube / RenderLobbyCube (0x3FA20 / 0x3FEE0)
- Frames agree (0x64), instruction counts differ by 3; all the diff is the spill-slot layout of the loop-invariant
  `gm + K` addresses and the order of the `lea` + spill stores. The game's slot map (low to high, from the `mov
  [esp+N], reg` rows): 0x10 view0 (gm+0x500), 0x14 face, 0x18 eye (gm+0x660), 0x20 faceView (gm+0xA10), 0x24 planes
  (gm+0x680), 0x28 cam (gm+0xA50), 0x2C proj (gm+0x540), 0x30 viewProj (gm+0x580), 0x34 viewProjT (gm+0x5C0),
  0x38 a second copy of gm+0x580 (the transpose input), 0x3C texProj (gm+0x620), 0x40 the stream pointer,
  0x44 saved (gm+0x6E0). That order is neither our declaration order nor first-reference order.
- Tried (variants, score 103 -> 103/103/105): the `memcpy(view0, faceView, 0x40)` as a 64-byte POD struct
  assignment (identical code), and `XGMatrixTranspose(viewProjT, XGMatrixMultiply(viewProj, ..))` (the transpose
  input as the returned pointer: 105). The game's second gm+0x580 slot is still unexplained.
- ptrcopy.tsv's MISSING row (`mov edi,edx` before the first rep movsd) is the same effect: the game loads the
  D3D device pointer `mov eax,[0x35FB48]` before the first rep movsd (hoisted above the copy), ours after it.

### CalcSpeedMatchSpeed 0x172FA0 and AddBox 0x16E5E0 (analysis)
- 0x172FA0: the game gives `progress` (EDI) a higher priority than `me` (EBX); ours the reverse. me has 4 direct
  refs in mode 4, progress 3 plus the call argument. No source form moved it (all in the note); progress would need
  more weight, i.e. more references, which changes the code.
- 0x16E5E0: the game's crashing block loads `t` (xmm2) and `start` = [edi] (xmm0) before the carPos copy; ours
  loads carPos first and `start` after (the note's "dt and pos before carPos"). 20 diff rows from there on.

## Tools / method notes (for the next agent)
- `tryfn.py <va> --variants FILE` is the cheapest experiment loop (4 variants in parallel, ~1 min). Generating the
  variant file from the current function body with a 20-line script (build/agent_w1d/mkvar.py: body + `old-->>new`
  pairs per variant; scratch, deleted) made 3-4 hypotheses cost one call.
- Full diff rows: `MSYS_NO_PATHCONV=1 python tools/harness.py src/<tu>.cpp harness/<tu-dir>/<name>.*.cpp --flags
  "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show --full --only 0x<va>`. Do not list `<name>.drv.cpp` AND the glob
  (duplicate symbols, the link fails with LNK2005 and prints no diff).
- A permuter started with `cmd &` inside a Bash call dies or leaks with the shell; start it as the whole command
  with run_in_background (a second start while the first is alive fails on support.lib: PermissionError).

## Merge items
- No source changes. No new rules for RULES.md (nothing validated): the After finding above could be appended to
  ltcg-matching.md as an esc-note ("R11 is not what limits After 0x178B80: stripping AILaneLerp to a bare call
  keeps `this` on the stack").
- No symbols.csv rows.

## Files changed
None under src/, include/ or harness/. Scratch: build/agent_w1d/ (deleted at the end), harness build dirs under
build/harness/ (regenerated by progress.py), attempt logs under build/attempts/0x<va>/ for the VAs above.

## Follow-ups
1. After 0x178B80 cluster: the one change that unlocks four functions. Try the first-use order directly: write the
   body so `node` and `this` are consumed before `at` (the game's IL order node, this, at), e.g. pass the key context
   through a local that is built after the call set-up, or call KeyNodeFlags through a `__fastcall (node, seg, ctx)`
   stand-in with `ctx` loaded late; check each with `conv target` lines.
2. 0x1987A0: find what makes the game load rb right after Func_197F90; with it the points/kind spills follow.
3. 0x1959A0: try a pointer/int local zero-assigned at the head of the `time >` branch that shares the dist slot.

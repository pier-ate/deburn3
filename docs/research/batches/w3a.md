# w3a: render_004 / widgets_007 / flow_003

Result: harness 3449 -> 3449 (no MATCH gained, 0 lost; progress.py per TU: widgets_007 6/17, render_004 0/6, flow_003 3/7, all unchanged).
Two near-miss improvements applied (0xECB60 72 -> 45, 0xED280 53 -> 39). ~110 tool calls. Permuter: one run at a time, 200-240 s each, all stopped.

## Functions

| va | size | before -> after | status | note |
|---|---|---|---|---|
| 0xECB60 Func_ECB60 | 767 | 72 -> 45 | NONMATCHING | permuter, reproduced by hand (below) |
| 0xED280 DrawFeIconBox | 679 | 53 -> 39 | NONMATCHING | permuter, reduced to its three effective changes (below) |
| 0xEA640 C_vt_003AB520::Release | 784 | 4 -> 4 | NONMATCHING | esc563 skip class (free-list heap load ECX/EDX tie); permuter 240 s: nothing |
| 0xF68E0 SetText | 597 | 6 -> 6 | NONMATCHING | permuter 240 s nothing; variants: text store before Place / in the stores group / tail text ptr: 6 / 78 / 22 |
| 0xF67B0 MeasureFeText | 301 | 15 -> 15 | NONMATCHING | permuter 240 s nothing (947 variants); `result = ts.x; result = result * (ext+sum)` is folded by VC back to the same code |
| 0xEA220 Slot0 | 1024 | 32 -> 32 | NONMATCHING | `((nt*g)*180)*k` and `nt = nt*g; (nt*180)*k`: byte-identical to the old build, same score |
| 0xED140 Func_ED140 | 305 | 25 -> 25 | NONMATCHING | permuter 240 s reached 21 only by storing `m_arrow0 = 0` in the else arm (extra write: rejected) |
| 0x655A0 / 0x65BF0 / 0x64BD0 FlowStepB/C/A | 1566/1788/2431 | 15 -> 15 | NONMATCHING | four tries below, all 15 or worse |
| 0x64580 OnMessage (AC10C) | 802 | 85 -> 85 | NONMATCHING | not touched (block layout, esc511/esc623 notes) |
| 0xEB5E0, 0xEAA10, 0xEBE20, 0xEAC60, 0xE9DA0, 0xEC2E0, 0xF6B40, 0xF7710, 0xF7C20, 0xF6DC0 | | unchanged | not attempted | scores >= 53 or long notes |

## What worked

1. **A second pointer copy of an argument, a dead partial struct copy and nested blocks, together (0xED280 53 -> 39).**
   From a permuter run (best.cpp scored 39 as tidied text only after adding back `boxView_0`; best.cpp without it scored 67, a
   second example of the w2c "best.cpp is not the exact text" warning: reproduce a permuter result by adding the lines back
   one at a time with `tryfn.py --variants FILE`, which takes several full function texts in one build round).
   The three parts that are each needed (removing any one gives 67 or 53):
   - `CFeIconBox *boxView_0 = boxView; const CFeIconBoxData *box = (const CFeIconBoxData *)boxView_0;`
   - `SFeIconRect tmp2 = place;` after `place.colour.y = 1.0f` and before `.z`/`.w` (dead copy; the compiler drops it but the
     frame/slot assignment changes. It reads two uninitialised floats: the permuter's semantic guard flagged it but did not reject it;
     it is dead code, no behaviour change).
   - the body in nested blocks: `{ const CFeIconBoxData *tmp3 = box; int frame = ...; { CFeSprite spr; { CTexture *tmp0 = tex;
     CVec2 uv1.. uv0..; { CTexture *tmp1 = tmp0; spr.SetImage(..tmp1..) } } SFeIconRect out; ... } }`.
   The junk the permuter also printed (`end = end;`, `tex = tex;`, `if (!name) {}`, `if (1) {}`) changes nothing (39 without them).
   What is left is the known frame (0xd4 vs 0xc4) and the x-product operand order (rows `!s` +6, `!o`/`!i` +1a/+41).
2. **0xECB60 72 -> 45:** `int i = first;` placed before `m_20 = (void *)e;`, `white.w = 1.0f;` after the `float k = ...` line,
   and `invSize->x = (inv * kx) * sz.y; invSize->y = (scale.y * inv) * sz.y;` with no `sx`/`sy` locals (parenthesised, as in w2b rule 1).
   The 45 reproduces from these three alone (the permuter's `new_var` copy of `m_0c` and `m_arrow1 = m_arrow0 = 0;` are not needed).
   Left: 28 stack-slot rows. The game's `root` lives at [esp+0x18] and the float k*19 at [esp+0x1c] (stored before the loop at +0xE0),
   ours at 0x14 and 0x3c, and the frame below is 8 lower. `float ky` instead of `CVec2 scale(kx, k*19)` gives 58 (the loop's
   register choice changes); declaring `scale` after `pv` changes nothing.
3. **Negative results worth keeping:**
   - Four FlowStepA/B/C attempts at the shared `idx`/`arg` tail (the one residue in three functions, 15 each): a forceinline helper
     `FlowBUnlockMovie(int idx)` called as `FlowBUnlockMovie(s->m_28 = req->m_398)` 43; `int mv = idx + 0x23;` assigned before
     FlowBFaderSetup and stored after Update (inlined FlowBFader written out) 15, i.e. VC forwards a single-use local to its use,
     so a local cannot force the early `lea edi,[esi+0x23]`; the same with the add after FlowBFaderSetup 15; `FlowBFader` as plain
     `inline` (not forceinline) is not inlined at all (509). The game's early lea needs `idx+0x23` to live in a register across
     Start/Update (EDI) while idx itself dies before Start (ESI = this); a forceinline parameter is substituted at its use.
     A form where the value is used twice (so it cannot be forwarded) has not been found: the game stores it once.
   - 0xF67B0: `result = ts.x; result = result * (ext + sum);` compiles to the same bytes as `ts.x * (ext + sum)` (VC propagates the copy):
     the game's separate `movss xmm0, [stack ts.x]` before the add, and ext in XMM2 instead of XMM0, are a register-web decision
     (result web = the zero constant register xmm0, ext should be forced out of it).
   - 0xEA220: the intro-outro angle `nt * g * 180 * k` compiles as `(g * 180) * nt * k` in ours no matter how it is parenthesised or
     split (`nt = nt * g` first): VC evaluates the chain in a different association than the source text when operands are loaded from
     globals. An unresolved lead for esc410's note ("`nt * g * 180` gets nt*g first only as `angle = nt; angle *= g`").
   - 0xECB60: the count test read through `e` (`*(int *)((char *)e + 8)`, `((const int *)e)[2]`) instead of `m_20`: byte-identical to the original.

## Merge items

None for shared headers. No behaviour-changing fixes.

## Files changed

- src/frontend/widgets/widgets_007.cpp (0xECB60 body + annotation, 0xED280 body + annotation)
- docs/research/batches/w3a.md
- build/agent_w3a/ (scratch: permuter logs, variants files)

## Follow-ups

- 0xECB60 (45): 28 slot rows from one displaced local pair; a second permuter pass from the new base, or locals-order variants of `root`, `first`, `kx`.
- 0xED280 (39): frame 0x10 too big; the game puts Vec4Min's result in `place`'s dead slot. The `tmp2` dead-copy idea might help other
  functions whose frames are bigger than the game's by one struct (slotscan.py leads).
- Rule candidate for RULES.md: "a permuter result that scores differently as best.cpp: restore lines one at a time with `tryfn.py --variants`;
  dead self-assignments are harmless noise, but a pointer alias (`T *p0 = p; q = (U*)p0`) and a dead partial struct copy can each be the
  effective part (0xED280)."

## Proposed config/symbols.csv rows

none.

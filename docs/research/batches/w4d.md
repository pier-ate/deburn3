# w4d: game/game_010.cpp, DrawGradientQuads 0x5CA10 (main), PromptDrawB 0x5B670 (backup)

Result: no function changed. src/game/game_010.cpp is byte-for-byte what it was at the start (tuscore --cmp: 0 changed,
0 gained, 0 lost; 0x5CA10 863, 0x5B670 805). About 115 tool calls. What follows is the block map and the
findings, so the next attempt does not repeat them.

## Starting state

The two functions were not structurally wrong in the sense of the brief. Both already have the game's control flow
(0x5CA10: 825 game insns vs 823 ours, frame 0x454 vs 0x464; 0x5B670: 730 vs 711, frame 0x134 = 0x134). The diff is
register-parameter roles, frame slot placement and the registers they cascade into.

| function | before | after | note |
|---|---|---|---|
| 0x5CA10 DrawGradientQuads | 863 | 863 | no kept change; lever found, see below |
| 0x5B670 PromptDrawB | 805 | 805 | black/halfBlack in a block with the five outline draws: 997, reverted |

## Block map, 0x5CA10 (game offsets; all in one function, the call to 0x1C7960 is the only call)

| game | block | our source |
|---|---|---|
| +0x00..0x5E | det = span.y*dir.x - span.x*dir.y; axis = (inv*(0-dir.y), dir.x*inv) stored [esp+0x218/0x21c]; xmm4 = 0.0 (xorps) and xmm5 = 1.0 (movss) hoisted | `dx`, `inv`, `axis` |
| +0x6B..0xF8 | `switch (style)` 3,2,1 into s0..s3 = [esp+0x50,0x30,0x20,0x40] | `switch (style)` |
| +0xFD..0x20F | four LerpSpillA (t spilled [esp+0x18], pointer to [esp+0x1c], result [esp+0x70]) then `* base` | LerpSpillA x4 |
| +0x210 | `count >= 4` else jump to the epilogue | `if (count >= 4)` |
| +0x216..0x24E | loop preheader: eax = corners (stack [ebp+0x10]); ecx = corners+4; eax -= edx (corners-uvs, [esp+0x1c]); esi = count+2; ebx = uvs+0xC; `mul` by 0xAAAAAAAB, shr 2 = q ([esp+0x18]); the constants 0.0/1.0 spilled to [esp+0x290]/[esp+0x1BC] for the MaxF/MinF slots; c+4 in [esp+0x68] | c, uv, q |
| +0x24E..0x2E3 | t0 = MaxF(...), t1 = MinF(...), compared with 0.48 / 0.51 | t0, t1 |
| +0x2E9..0x7CB | t0 < 0.48 arm: cols[0..1] LerpAB; t1 < 0.48 (n = 4) or the cut (pts/tex 2,3 as CVec2 operator temps) and t1 < 0.51 (n = 6) or the second cut (n = 8) | first if |
| +0x7CB..0xB00 | 0.48 <= t0 < 0.51 arm; second cut leaves cols[4..5] unset (the game bug, already in the source) | `else if` |
| +0xB00..0xB6E | t0 >= 0.51 arm (n = 4) | `else` |
| tail | pts/tex end pairs, push 4 args, call Draw2DColouredVerts, c += 6, uv += 6, `dec`, jne | tail |

## What this session found

1. The conv verdict "SAME" is only a register-set comparison. The game has dir=EAX span=ECX uvs=EDX, corners on the
   stack ([ebp+0x10]); ours has dir=EAX span=EDX corners=ECX, uvs on the stack ([ebp+8]) and so `base` at [ebp+0xC]
   where the game has it at [ebp+8]. Cause: our preheader does `lea edx,[eax+2]; mov eax,0xAAAAAAAB; mul edx`
   BEFORE it consumes the uvs value, so EDX cannot hold a long-lived parameter and the allocator hands ECX to the
   long-lived `corners`; the game computes corners-uvs and uvs+0xC first, then `mul esi` (count in ESI), so EDX
   (uvs) is dead before the mul. Tried (all unchanged or worse): c/uv declaration order, `uv` declared at the top,
   `CONV_STACK(corners)` (conv verdict then DIFFERS: span stays EDX, ECX unused, 874), `if (uvs == 0) return`
   as an early first use (uvs gets ECX, span goes to the stack: 957), q before/after c/uv. Any lever must make the
   scheduler emit the pointer set-up before the unsigned divide by 6; not found.
2. Prologue constant order: the game does xorps (0.0 = xmm4) before movss 1.0 (xmm5) and computes `0 - dir.y` before
   the divide; ours loads 1.0 first (xmm4) and divides first (xmm5 = 0.0). `float ny = 0.0f - dir->y;` first: no change;
   `CVec2(0.0f - dir->y, dx) * inv`: 885 (worse).
3. The frame size is 0x464 in ours against 0x454; every slot from [esp+0x80] on is 8 or 16 bytes above the game's
   (tools: build/agent_w4d_map.py style game-slot to our-slot map from the --full diff). The 8-byte hole sits at
   0x80..0x87 in ours and 0x98..0x9F; the slot ORDER of the 4-byte temps matches the game otherwise.
4. THE LEVER: the frame layout is sensitive to local-variable symbol numbering. The per-function permuter (4 workers, 700 s)
   reached 863 -> 695 in 5 minutes and its first best (700) has the game's frame (0x454) with every slot in the first
   0x270 bytes at delta 0 (hot set, s0..s3, Lerp temps, cols/pts/tex at the top). The ingredients that mattered, found by
   ablation in build/agent_w4d (scratch, deleted):
   - NOT the semantic-breaking edits (`new_var3[2].y` read the loop's first c forever; dead `inv = ...` store;
     `new_var3++; new_var3--`): reverting `new_var3[2].y` to `c[2].y` gave 716, the dead `inv =` store, `new_var2 = uv`
     copy and `new_var3` locals made no difference.
   - `int new_var; ... new_var = 1;` after the second LerpSpillA and `[new_var]` used as the index in `cols[new_var] =
     cols[0]`, `c[new_var]` and `uv[new_var]` at 7 sites (pts[3]/tex[3] of both arms, pts[5]/tex[5], pts[1]): 716.
     The same text with literal `[1]` everywhere: 864. Only some of the sites, or one site in the clean source
     (`int k = 1; pts[1] = c[k];`): 885 / 911 / 930. It is a combination effect (variable index forces the address of
     element 1 to be formed from a variable, which changes the number and order of CVec2 temps and so the frame order).
   - The permuter's other structural changes had no effect when applied alone: `if (4 > count) return;` plus the arrays at
     function scope (863), `long q`, `cols, pts, c, tex, uv, q` declaration order (863), pts/tex array order (863),
     `n = 4` placed before `cols[3] = cols[2]`.
   Reading: the original source very likely indexes the quad corners/uvs/colours with a variable (an offset `k` that is 0,
   2 or 4 per cut, or a pair helper `SetPair(cols, k, ...)`), which the optimiser folds. The first try at that (a
   `static __forceinline CutQuadEdges(src, dst, f)` helper for the six pts/tex pairs, dst + k): 869, no gain; the
   index form that gains has `c[1]` itself written through the variable, i.e. the helper would have to take the
   element index as a parameter, e.g. `Edge(src, i, j, f) = src[i] + (src[j] - src[i]) * f` with i = 0/1, j = 2/3. NOT tried yet.
5. Constants of the clamp slots: the game spills 0.0 at [esp+0x290] and 1.0 at [esp+0x1BC] (MaxF/MinF `b` operands, hoisted
   out of the loop); ours at 0x9C and 0x274 (with xmm4/xmm5 swapped). With the permuter's layout these two and the two
   CVec2 temps at 0x80/0x88 were the only slots still off (map file), so this is the residue to look at next.

## PromptDrawB 0x5B670

Same frame size as the game (0x134). Cols at [esp+0xA0] ours vs [esp+0x60] game, hot set at 0x18 vs 0x10 (ours has a hole at
0x10..0x17); the 4-byte temps sit below cols in ours and partly above in the game; lerp result / ghost share one slot in
both. The game keeps xmm4 in a stack reload (`movss xmm4,[esp+0x2c]`) where ours keeps it in a register (register
pressure, 63 moved rows). Tried: black/halfBlack declared in a block with the five outline draws (997, reverted).
The 0x5CA10 finding (variable-index symbol numbering) is the likely lever here too; the extra variable would be the
quads loop's `q`/`j` or `p` indices.

## Behaviour fixes

None. (The permuter's variants contained two semantic bugs the permuter's own semantic guard did not reject:
`new_var3[2].y` reading the first quad forever, and `new_var3++/--` pairs; neither was applied.)

## Merge items

None (no header or shared harness change). conv.h reading for a future `CONV_STACK` use: pinning one parameter of
this function moves the third register to nobody (ECX unused), it does not promote the next declared parameter.

## Files changed

None in the repo. Scratch under build/agent_w4d*, build/agent_w4d_*.{sh,py,txt} removed at the end.

## Follow-ups

1. 0x5CA10: try the index-parameter helper (point 4, last sentence) and the `int k` through-variable forms at all 7 sites with
   the permuter's declaration list, then re-check frame 0x454 and the slot map; if the frame matches, the register roles
   (point 1) are the next layer.
2. 0x5CA10: the preheader order (point 1) decides the convention; look for a source form where `q` is computed after the
   pointer set-up (the scheduler keeps `mul` early).
3. PromptDrawB: add a variable index (e.g. the quads loop `q`, the `j` of the inner loop as a counted index into `p`)
   and re-score.

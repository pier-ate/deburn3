# Matching notes: src/render/render_020.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

g10: DrawSparkList is built everywhere (the B3_MVP / B3_FINAL_DRAFTS / B3_WHOLE_PROGRAM guard is gone). The
harness keeps D3DDevice_BeginPush out of line as the game does with the driver's `/d2:"-inlT56 -inlfcsw20"`
plus an address-taken BeginPush (declared convention); esc75's "pool on the stack" was the body: the old draft
copied the point into the push buffer AFTER the four FloatToInt, so the copy needed a third scratch register
and took EBX (reloading pool from its parameter slot afterwards), which re-homed the parameter on the stack.
The pool as DrawSparkList sees it: 400 blocks (the placeholder CSparkPool::blocks is 100), then the
config and the two end colours of the colour ramp.

## 0x00044170 DrawSparkList

FUNCTION: 0x00044170 DrawSparkList
Writes every live spark as a point (x y z, packed ARGB) straight into the push buffer, in four
chunks of 100 blocks. pool in EBX.
g10 (255 -> MATCH), each step measured: the point copy before the colour conversions (pool = EBX, 180);
`!(a >= b)` tests (the game's `comiss t0,now; jae`; `a < b` gives `comiss now,t0; jbe`) and dt from a second
read of startTime[j]; the position built in place `np = vel; .. np *= dt;` (vel held in XMM5 from before the
gravity terms; `vel * dt` in one expression loads it late: 63 -> 40); gravity read once per acc component
(two re-reads of pool->config = the game's `mov ecx,eax` copy, esc672: 40 -> 25); blocks indexed
`&pool->blocks[chunk * 100 + b]` instead of one pointer walked across the chunks (the game re-spills the
block pointer at each chunk head: 25 -> 0); `(count * 4) << 18` keeps the redundant `and 0xFFFC0000`.

## 0x00044470 BeginSparks

g11: the game's DrawSparks is in stack-alignment mode (its caller CoronaFxDraw 0x17F7E0 holds CVec4s, so its
EBX parameter is re-homed: `push ebx; mov ebx,[esp+8]`, R7a/esc15) but DrawSparkList below it takes the pool
directly in EBX: alignment mode follows the call graph AS WRITTEN, so the list call sits in an inline helper
in the original (esc568's wrapper, here as the game's own structure). With the direct call the whole-program
link re-homed DrawSparkList's pool (`push ebx; mov ebx,[ebp+8]`) and DrawSparks kept it in ESI and pushed it.
(Named so that no tool matching the map by substring confuses it with DrawSparkList itself.)

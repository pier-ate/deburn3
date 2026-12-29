# Matching notes: src/render/carmodel.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render/carmodel. Part of carmeshdraw.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

The axes a set of blurred parts is tilted about (q37x: constant vectors of the file behind the headers', not data of the function).

`#include "core/assign.h"`
AssignRef (esc631)

## 0x000302A0 BuildDirectionMatrix

FUNCTION: 0x000302a0
(esc292: MATCH with t = 1 - b computed from the pool constant in its own statement BEFORE `one` is declared:
both are stack locals whose address escapes (CVec4 + float takes a reference), and their stores follow
statement order; b = 1.0f - b with the literal first scores 17, `one` first 18. esc254: the pool read
instead of the literal hoists the 1.0 load to the top.)
Builds a 3x3 rotation-like matrix (row 3 zero, the w column left unset) from the direction `n`:
diagonal 1 - (1 - n) * (1 - b), off-diagonals n * a with alternating signs.

esc44: DrawModelAtLod is an aligned (`and esp,-16`) caller; calling DrawBlurPartsSkinned 0x31E70 directly from it moved
the callee's matrix (EAX) to the stack and cost its match. The wrapper holds no aligned object.

The game reads every product's result from its return slot (never through EAX): a forwarder (esc179).

## 0x000303D0 DrawModelAtLod

h11b 917 -> 28: (1) the parameter order of the draw callees: DrawBlurParts / DrawBlurPartsSkinned take the graphics
manager and the cull mode BEFORE the matrix (`lea eax,[matrix]` is evaluated before `push gm`: 284 -> 92), SetBlurGeometry
the source before the geometry (-2); (2) each panel's set is read again at its draw, not held in a local (917 -> 752 with
the attached parts read through the block each time -> 710); (3) one function-wide `int i` (-156), order[6] / dist[6]
(-79), the swap with both temporaries first (-40); (4) c / scale in their own block; (5) the cull-off write once per arm of
the state[0x375] test (-15); (6) one matrix W for the attached and the detached parts, declared after their pass (-45).
Behaviour (h11b): the detached pool parts are drawn with cull mode 2 (`push 2` at 0x30FCE), i.e. pass 1; this source passed pass
2 (cull mode 0). h13b 28 -> MATCH: the view's matrix pointer goes in a local before its position row is copied (-16), and
the wheel's `sel` is set before the matrix copy (-12).
w48h 1016 -> 917 (0 lost in the TU): (1) the placement's pass byte (+0x5B) is NOT held in a `vis` local: the game re-reads
`mov al,[edi+0x5b]` at each of its uses (the test, then again for `(pass == 1) ? 2 : 0` / the Mvp_DrawParts pass argument),
because the char read cannot be kept across the dword stores of the inlined render-state writes and the calls; the local
copy (CSE'd in AL) cost 82 points (1016 -> 934); (2) `idx = pl[0x59]` is read before `if (pal)`, as the game's
`movsx ecx,[edi+0x59]` sits above the je (-15); (3) statement order tab store, arg, model (-2). Tried, no change (934):
wheel sets through a `SBlurSet **` view (`wheelSets[2]` tests): the game's `mov ecx,[ebx+0x24]; test ecx,ecx` instead of
our `cmp [edx+0x24], eax` is not the source form. Left (917): lo / pl / blk live in EDI / ESI / EBX (the game: EBX / EDI /
ESI) and the loop counters sit in registers where the game keeps them at [esp+0x10] (the pool walk then loads m_used into
registers, the game `and eax,[0x734fa8]`); the game's join after the body draw has a dead `mov al,[state+0x375]; test al,al`
(a state[0x375] test whose both arms are the same cull-mode write); frame 0x2F4 vs 0x304.
FUNCTION: 0x000303d0 (h13b MATCH, notes above; earlier history: w48h 1016 -> 917; w42a 1053 -> 1016 (whole-program relink 1059 -> 1022, DrawModel 0x18DE00 still MATCH): the LOD walk's down loop sits inside `if (!lo) { slot = &lods[lod]; while (!lo && lod > 0) .. }` (the game's `jmp` over the second loop's test and the `lea` after it: -18); the wheel / panel loop bounds are re-read from the model (`i < MvpF<signed char>(model, 0xD)`: the game reloads the byte after each call, `movsx edx,[ecx+0xd]`) and the wheel spin is tested with core/maths.h Abs(*spin) twice through a pointer (fld/fabs/fstp twice: -11 with the re-read bound); state / blk / pl are macros over the three parameters, so VC re-reads the stack parameters as the game does (-8; a local copy of each keeps a register). Tried, no gain: one function-scope `int i` for all loops (1019: the counters stay in EBX in the wheel / pool loops, the game keeps them at [esp+0x10] and gives EBX to lo there), `pool->m_used & (1ULL << i)` (same: the game's `and eax,[mem]` form needs the registers to be busy), dist / order declaration order. Left: register homes (game pl EDI, model ESI, lo EBX in the tail with the loop counters in memory, state ECX); g12:lod = EAX as in the game (was ECX; DrawModel 0x18DE00 matches in the whole-program relink again): the LOD walk works the slot out again from lod between the up and the down loop (`slot = &lods[lod]`, the game's second `lea ecx,[esi+eax*4+0x4c]`); with one pointer walked through both loops the slot took EAX and lod ECX. `arg` is a 16-bit local (the game's `movzx bx,bl; mov word [esp+0x24],bx`); the game pushes that slot as a dword, so the draw functions' `arg` is an unsigned short (DrawPart 0x31AB0 masks it as one): retyping DrawPart / DrawBlurParts / DrawBlurPartsSkinned is open, ours widens with movzx in the wrappers. Tried: fully indexed walk `lods[++lod]` (EAX too, but no slot pointer: 1079), the down loop inside `if (!lo)` with a break (1080), a union word view of a pointer (scalarised to a dword: no change); w32a 1765 -> 1067(docs/research/batches/w32a.md): the detached-part pool walk written (g_carMgr part pool, as CarMgrCall), RenderState writes as an if/else of two inlined copies (SetRenderStateInline: the body is over the inline budget), `M = *placement` assigned (movaps), parts[6] and one shared `rot` matrix (frame 0x304 = the game's), panel distance as CVec4 subps + LengthSq, MatMul forwarder (result read from the return slot), product results ASSIGNED to declared locals (T, wheel/part W), panel loop `s >= 3` copy first, switch (3: pass 1, 4: skip), LOD search as a pointer walk with no null test; left: register roles (game pl=EDI model=ESI lo=EBX, state/block re-read from the parameters), `arg` is a word local in the game (high half stale), the wheel `sel` test uses the asm Abs twice in the game (Abs(*spin) gives the shape but 1180: the temporaries take other slots), dist[]/order[] slots 0x30/0x18 in the game (ours 0x50/0x30), the pool test reads `and eax,[0x734FA8]` memory operands in the game (ours loads m_used into registers); fields are raw MvpF offsets)
TODO(merge): the placement/block/model records have no struct yet; MvpF reads them by offset.

k1: one counter for every loop below, first used beside `model`: the order of their two reloads at 0x308B4 follows the
symbol numbers modulo 64 (tools/padscan.py). p3x: model first, wrong at 1 of 32 pads; the counter first, at 10 of 32.

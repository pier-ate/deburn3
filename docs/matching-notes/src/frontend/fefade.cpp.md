# Matching notes: src/frontend/fefade.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

fefade. Part of raceresults.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

g21: the __m128 product lives in an inline helper. Written in Func_63050's own body it is an aligned
temporary there (deleted, no `and esp`), and that takes EBX away as a parameter register from everything
below the function in the whole-program link (esc57): CPool::Init 0x1BEF30 through InitSpriteView.

## 0x00063050 CFeFade::Func_63050

g22: g_fe559668 / g_fe55966C (written here only, never read in the image) are exported in the whole-program
link (config/data_cppescape.csv), as the harness driver escapes them: with unescaped globals the epilogue's
`pop edi` rises above the four tail stores (score 8); escaped, it stays below the two global stores as in the
game (relink g22_a: MATCH, 0 lost).
FUNCTION: 0x00063050 ?Func_63050@CFeFade@@
(matched esc293 with InitSpriteView declared `__stdcall (nodeCount, totalSize, ...)`, unpinned. History: score 2: only the InitSpriteView ECX/EDX set-up order; esc268: MATCH in a scratch harness with InitSpriteView declared `__stdcall (nodeCount, totalSize, view, numPools, layers, mem)` (unpinned, body homing totalSize=ECX, nodeCount=EDX): the game sets ECX up first at all 3 call sites (0x15C85, 0x52849, 0x63062), i.e. totalSize is declared after nodeCount; waits on the twod.h/render2d/batch2d declaration change)
Front-end start-up (this = g_feFade 0x557880, ESI): the sprite view at +0x1A0, the 26 front-end
colours (0..255 RGB, scaled to 0..1 by 0x3FFE70), the glyph UVs and the widget manager.

## 0x00063670 CFeFade::Reset

esc568: Func_636D0's CVec2 `scale` realigns its frame in our whole-program link (`and esp,-8`, the game has a
plain EBP frame), and an aligned caller takes the register params away from everything below it (esc57/esc65):
CStateMachine::SetState lost EDI and FindState EBX in ltcgfull, costing SetState's 28 callers. A call written in
a forceinline helper carries no aligned context (esc500), so the SetState call goes through this one.

## 0x000636D0 CFeFade::Func_636D0

FUNCTION: 0x000636d0 ?Func_636D0@CFeFade@@QAEXXZ (h5p 44 -> MATCH: width and height as floats before dt, both scale
products in the CVec2 constructor (44 -> 20); the online test as an int inline with two returns (20 -> 2); the hold
time read in the compare and again into its local in the else arm (2 -> 0). History: esc556: 304 -> 44: CVec2 scale copy (EBP frame
back, CONV_ALIGN_NEED dropped), the fade arms read and write `timer` through the reference (`timer = dt + timer;
if (timer >= k) ..; alpha = timer * g`: the game's `addss xmm0,[timer]` / `mulss xmm0,[g]`; a `float t` local
made g the destination), hold time read once per case 2, `done = false` inside the paused test, the fade-out
tests as `timer <= 0` (alpha = 0 first), the !g_fe_5A3759 arm first. Left: the game loads dt at the top into
XMM0 (scale in XMM1) and gives dt its own slot (frame 0x10); dt read at the top in any position before the scale
store gives the frame but puts dt in XMM1 (118-128), so dt is read after the scale store (frame 8, 44); also
`mov eax,ecx; mov [0x4D5380],eax` (int/bool locals: no change). Older note: structure and prologue (EBP frame, CVec2 scale) agree; differs in the fade switch codegen: game keeps dt in XMM0 and the 0.4/hold-time constants in XMM1/XMM2 with `addss xmm0,[timer]`, ours loads timer first; `xor cl,cl` (done flag) hoisted to entry in ours vs after the g_app test in the game; case 2 compare shape; tried: raw CFeFade::Reset call, CVec2 scale local)
f9d: dt read at the top (any position; scale through the CVec2 constructor arguments or one expression; a `step`
copy for the fade arms; the bits read once into an int for the two tick calls) always gives the game's frame
(0x10) with dt in XMM1 and the scale temps in XMM0, the reverse of the game (118). The game pushes dt for the tick
calls as `mov ebx,[ebp-4]` / `mov eax,[ebp-4]; push`, but a float-typed virtual view for Slot0 is worse (130/135).
A named bool for the 0x4D5380 store: 55.
Per-frame front-end update (this=ESI=g_feFade): scales the root node to the safe area, advances the
fade state machine (+0x1E4: 0 fade-in, 1 fade-out, 2 hold, 3/4 fade to the caller's result, 5/6 idle), then
ticks the screen and the registered widgets.

esc391 BEHAVIOUR FIX: the game stores to 0x4D5380 (g_game.fe2E1E0, mov [0x4D5380],eax at
0x63A18), not feLocalPlayer (0x4D537C, which it only tests above); was g_game.feLocalPlayer

## 0x00063B00 FeStartScreenBack

==== data this file owns (from raceresults.cpp, q10x) ====

`CFeFade g_feFade;`
0x00557880 (p8x: one object of 0x1A00 bytes, 31 globals before)

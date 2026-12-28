# Matching notes: src/app/carviewer.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00012790 CBootTask::Start

FUNCTION: 0x00012790
The `return false` arm is the else of a wrapping if: VC7.1 lays the else after the fall-through into case 2
(at the function end); `if (delay > 0) return false;` puts it right after the test (esc33).

## 0x00012AC0 BtFloatAt

FUNCTION: 0x00012ac0 ?Update@CBootTask@@UAEXXZ (i8v 52 -> MATCH: the fade table read from `body` (+0xf60, the game's lea
ebx,[edi+0xf60]) instead of `matrix` (+0xfe0, the same address), one `pos` for both spawn blocks at function scope, the part
list read through `matrix` (which is therefore set first), the six flag bytes cleared in a loop. Older notes:
h18c 53 -> 52: pos / dir assigned, not initialised, in both spawn blocks; matrix before body, both from a `racer` local, or the quaternion result initialised / by reference:
109-238. h13c 103 -> 53:the orientation is copied from the
product into a second matrix (`orient = both`, assigned, not initialised: 396). Left: CVec4 slots (game pos 0x20, dir and
keep 0x30, the quaternion results and axis 0x50; ours shares the results' slot with pos) and the two homes below; 30,000
climbed forms. h12c 196 -> 103: the wheel spins and the fade table are indexed
from body / matrix in the loops (no walked pointers), which gives the game's loop registers. Left: body computed in place
(`add edi,0x90`) with matrix by lea in the game, ours the other way round; the slots of pos / dir / the quaternion axes.
1,700 climbed forms. h9c 328 -> 196:matrix in EBX and body in EDI as in the
game: body declared before matrix, and fadeOut derived from matrix (one body use fewer: 321 -> 198); the 6 flag bytes
cleared by memset (the game's `add eax,0x101c`). Left: which of the two is computed in place (game `lea ebx,[edi+0x10];
add edi,0x90`), the game walks `out` and `ang` in the slot [esp+0x10] (`*out++`, `*ang++` flip the homes back: 240).
Older notes: w51j 328 unchanged, no source change: the game pre-spills both homes right after computing them (`lea ebx,[edi+0x10]; add edi,0x90; mov [esp+0x1c],ebx; mov [esp+0x18],edi`; matrix slot 0x1c, body slot 0x18) and EBX holds matrix only until the first loop (the loops reuse EBX for `lea ebx,[edi-0x30]` / the fadeOut walker and reload matrix from [esp+0x1c]); ours pre-spills the other way (matrix EDX -> [esp+0x18], body EBX -> [esp+0x1c]) and keeps body in EBX throughout: a web-priority swap (matrix must outrank body for EBX), not a statement-order effect; UpdateFade/Func_12F820/SpawnDebrisPiece conventions are SAME (conv lines); w48i 328 unchanged: the register-home difference located: the game keeps matrix in EBX and body+0x300 in EDI (body itself lives in [esp+0x18] and is reloaded: `mov edi,[esp+0x18]` after the m_23c block, `mov edi,[esp+0x44]` for the damage argument of SpawnDebrisPiece) with `sub` (&m_sub) taking EDI only inside the m_23c block; ours keeps body in EBX throughout (racer web, `add ebx,0x90` in place), matrix in EDX / [esp+0x18] reloaded into EDI per use; tried: body = racer + 0x90 with matrix = body - 0x80: 334, matrix first with body = matrix + 0x80: 362 (both reverted; the allocator ranks body above matrix however they are derived); w45a 469 -> 328, 588 insns vs 594, frame 0x154 = the game's; w45a: (1) rotX/rotY/both in their own block (frame 0x194 -> 0x154: the matrix temps share slots after the block ends, g17), `CMatrix both; both = rotX * rotY;` (declare then assign: the game copies the product out); (2) the view-camera store goes through the member `CBootSub::m_camera` (+0x40, include/app/carviewer.h) of a local `CBootSub *sub = &m_sub` (the game's `mov [edi+0x40], &g_viewCamera` reuses EDI = &m_sub; `[esi+0x210]` when written through m_sub directly), the virtual call stays `m_sub.Slot2()`; (3) both bone loops index CMatrix arrays (`wheel[i]`, `part[j].row[3]`) and `d->m_320[j]` / `out[i]` by the counter: the pointer-pair `*ang++ = *fadeOut++` merged into one induction (ang - fadeOut), the indexed forms give the game's two induction registers + the stack-held third; (4) the model is re-read through `matrix + 0x40` at the m_238 part-list test (the game keeps `model` only for the m_23c block and the loop-2 index); (5) racer is not a local: matrix/body/list each add to g_raceState.racers[0] (328 vs 342 with `racer`); left: the game keeps matrix in EBX and body in EDI (`lea ebx,[edi+0x10]; add edi,0x90` in place), ours body in EBX and matrix in EDX/stack (75 regalloc rows, 33 slot rows: regwebs: game matrix web w=8, body w=5+3+3, ours body w=7 only); the tail clear `add eax,0x101c; [eax]=0; [eax+4]=0` (flags pointer local does not move it; likely an inlined helper taking the flags pointer); out[i] (384) vs `*out++` (406 but 593 insns: the game computes `lea ecx,[edi+0x4e8]` after the loop guard); earlier: first draft, QuatRight/QuatUp .v reads (810 -> 756), no named sub local, Func_12F820 stand-in shape, inline_depth(0) rejected, body-before-matrix order neutral (also 339 here))
Per-frame step: steps the two link objects, drives the first racer's camera/part model from the online
pad (sticks 23/24/25/27 orbit and zoom, buttons 1/14/15 spawn debris pieces and toggle the draw flag, 26
selects the part list entry, 12 cycles a model byte), and copies the six pad axes into the racer's flags.
The header inlines (Min, Max, QuatRight, QuatUp, Rotation, operators) are called out of line in the game.

esc66 (esc44 wrapper): Render's aligned body would take EBX from CLightVolume::Setup 0x3A740 (BeginFrame ->
EntityMgr_Prepare -> RenderStreamDecals -> Setup) in the final link.

## 0x000134D0 CBootTask::Render

FUNCTION: 0x000134d0 ?Render@CBootTask@@UAEXXZ
(k2v 56 -> MATCH: both loops index `arrows` with one running counter; the compiler makes the two pointers of loop 2 itself.
Earlier notes: h13c 79 -> 56: loop 1 reads the two rows in place,
loop 2 takes `side` after the first barb. Left: EAX/ECX/EDX rotation in loop 2 and the order of the pointer set-ups in
front of both loops; about 700 more climbed forms. h12c 153 -> 79: the head sizes are plain `* 0.2f * 0.3f` factors
(the compiler splats them once in front of each loop, in the game's registers); one tail for both loops, and loop 1's
references taken after it. 700 climbed forms. Left: two splat slots, register rotations. h8p 242 -> 153:the instruction structure now agrees. head and
both barbs declared once above the two loops, the head-size splats declared and then assigned, Vec4Sub instead of open
subtractions, and in loop 2 an outer `pair` pointer copied to an inner cursor (`cursor = pair; pair += 2;`, the game's
[esp+0x28] += 0x180) plus a tail copy and row references. Left: the four splats' stack slots and XMM homes (game
xmm3-xmm6, ours xmm4-xmm7) and the order of a few stores before the loops; 700 climbed forms of the loop bodies.
Older notes: w58b 263 -> 241: each arrow loop writes through a walked element cursor (`CDebugArrow *cursor1 = arrows; ... cursor1->Set(..); cursor1++;` in loop 1, `cursor = &arrows[8]` in loop 2: 263 -> 251 -> 241; `CDebugArrow *e = cursor++; e->Set(..)` was 283); tried, worse: walked `axis`/`wheel`/`length` pointers for the 0xC00 / 0x180 matrices and the 0xA90 floats (294, 274 for `wheel` alone, 269 for `length` alone); left: 325 vs 331 insns, the game's loops are `jmp`-to-test while loops (`mov [esp+0x10],6; jmp L` / `mov [esp+0x20],2; jmp L`) where ours rotate, xmm splat homes xmm3-6 vs ours xmm4-7, scalar slots 0x10/0x14 vs 0x14/0x18; w49m 281 -> 263, frame 0x1054 = the game's now: the arrow tail of loop 1 is a by-value copy `CVec4 p; p.v = ...` (one movaps; the CVec4 struct copy came out as dword moves, 325), the head arrow of each loop uses the FIRST declared splat pair (k02a/k03a) and the tail head the second (the game stores the four splats in use order; the other way round 264); left: the game keeps the loop-2 arrow pointer as its own walked variable (outer `[esp+0x28] += 0x180`, inner edi) where ours runs one pointer (`&arrows[8+i*2]` per outer iteration and `arrows[8+i*2+k]` fold back to one induction variable, 265/263), a `CVec4 tail` copy of m.row[3] in loop 2 (the game stores m.row[3] AND a tail copy) gives 328 insns but scores 271, scalar slots 4 higher than the game's (an unused 0x10 hole in ours), xmm splat homes xmm4-7 vs xmm3-6; NONMATCHING 300 diff lines; first draft from the disassembly, structure and callees in order; the game keeps matrix=EDI/body=ESI (ours swapped), frame 0x1054 (ours 0x1044, 16 bytes of locals missing), RwCameraBeginUpdate call set-up differs; the arrow loops are the inlined body of CPhysicsBody::DrawOverlay's loops 1 and 2 with colours scaled to 255, written after src/physics/partdebugdraw.cpp; tried: SBtArrow with out-of-line ctor for the vector constructor iterator, DrawOverlay/Update/BeginFrame stand-ins in the original conventions; esc525 405 -> 281: g_graphicsManager.m_currentView/2 stored before RwCameraBeginUpdate(g_graphicsManager.m_currentView->m_camera) (0x1355D), distinct Begin/End stand-ins (ICF had folded them), the driver's -inlT56 budget keeps the `vector constructor iterator` call (0x135FA) over a 120-vertex array with an empty ctor, SetDebugUntextured __forceinline, each arrow loop splats its own 0.2/0.3 constants (0x137D3). Left: frame 0x1044 vs 0x1054, sign-mask/arrow-pointer schedule, slot numbering)
Clears the screen, starts the first racer's camera and, when the task's draw flag (+0x24D) is set, draws the
racer's debug overlay: through CPhysicsBody::DrawOverlay in mode 2, else 20 arrows (8 suspension axes + 12
wheel axes) drawn as one line list.

`int n = 0;`
k2v: one arrow index counts through both loops (56 -> 0)

## 0x00013AD0 CBootTask::Stop

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_bootKeepView = 0;`
0x004A1C70 (q33x: `= 0` has a block of its own in .bss)

(q27x) This file is the first to use CVec4::Normalise, so its 1.0 is everybody's; the same for the function of the files with a body of their own.
A discardable COMDAT, removed by /OPT:REF.

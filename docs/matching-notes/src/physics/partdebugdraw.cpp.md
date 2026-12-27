# Matching notes: src/physics/partdebugdraw.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "core/deadlocals.h"`
DEAD_LOCALS_64 (m58x, 0x131F60)

## 0x00131E30 CPhysicsDebug::DrawRect

m27p: the owner is the car damage record (SCarDamage, physics/cardamage.h); its pose arrays as the overlay reads them.

A small marker rect where the model's bound segment (ent[lo]..ent[hi]) meets the owner's line.
m1p: the rect's centre is a vector of the caller (one for both ticks): it then has the original's stack slot.
m58x: the direction `d` is a vector of the caller too (one for both ticks), see the note at 0x131F60.

`CVec4 half = ((CPartFxEnd *)dbg)->PartAnchor(false, 0) * 0.5f;`
read through EAX (esc182)

CPartFxEnd::PartAnchor (0x128C30) expanded inline over the owner's pose rows and the model block, as the game
does for the two box anchors (the ticks call it out of line): the by-value return is the game's x/y/w copy.
m58x: the sum `v` is a vector of the caller, the same one that later holds the ticks' centres.

## 0x00131F60 CPhysicsBody::DrawOverlay

m4p (59): the pose or single rows through a reference, a helper, a pointer or written out in full 59-398, the second loop's two
matrices as references, one owner local or equal arms 59-80; 21 forms.
m11l 59 -> 42: owner in a local, the row accesses written out, the row 2 address for the use behind the call through memcpy. Left: [owner + offset] for
[offset + owner] in both loops and one EAX / ECX / EDX step from the second loop's second matrix address on, two counters' slots. The same memcpy
on that address gives the game's `lea ecx` but 51. Equal arms / named references / indexed matrices on either loop 42-274.
m27p (42, 33 builds): the owner typed with [part][end] arrays (SOverlayPoses) gives the same code without the memcpy; owner read again at each use 133-136.
m51x (42 kept, 40 builds; start here): [owner + offset] in both loops and every EAX / ECX / EDX step follow the NUMBER OF SYMBOLS in front of the
loops: 170 to 200 dead locals at the top give 16 (88 give 21, 240 give 37), so the plain statements are right. Left of the 16, two causes:
(1) slots 0x48 / 0x4c / 0x68: the body offset (4 references) ties with the shared 16-byte slot 0x50 (16); one reference more there gives the
game's frame (slotorder.py --what "54+1"). (2) `mov edx,[dbg->m_owner]` for pairData stands behind the four stores of `m = r`: our scheduler
lets them alias, the game's does not. m as row copies, barbs as values or references, the tick's difference named: all 16.
m53x: the count matters here through three sums of an owner pointer and an offset temporary (opsort.py --force 1d:278:98,20:278:98,3c:278:585 gives
18): 0x183 to 0x27A numbers more in front of the loops, or 0x231 to 0x27D fewer. VecAt / FloatAt as macros and the ticks written out do not give them.
m58x 42 -> MATCH (52 builds). Three causes: (1) CONV_STACK(dbg) took the address of `dbg`, so every load through it could alias the locals: the
read of m_owner for pairData stood behind the four stores of `m = r`. (2) The game has about 500 more symbols in front of the loops
(three DEAD_LOCALS_64; [183h, 27Ah] fits, m53x); with more than 800h symbols in all the function also keeps the plain convention by itself.
(3) The frame: `centre` also holds the two box anchors and `dir` is one vector for both ticks: found by computing the frame for all
19,200 ways to share these vectors (build/agent_m58x/slotvars.py on slotorder.py's trace); exactly one gives the game's.
FUNCTION: 0x00131f60 ?DrawOverlay@CPhysicsBody@@ (m58x MATCH; history: 42; m1p 181 -> 59: the ticks' centre as one function-scope vector gives the
original's slots 0x20 / 0x30 for the ticks and the colours (rule 33), the second loop copies m.row[3] into p, and both shaft
ends are built in d in two steps. Left: &q in EDI across operator- in the first loop (ours keeps the owner), and
a one-step EAX / ECX / EDX rotation in the second loop from its first instruction. Before: 181; i5p 200 -> 181: the poses as an array of matrices, the first loop's barbs scaled in h1 / h2 themselves, the model read before the owner for the
two boxes; ~1,950 climbed forms. m12l (42 kept, 52 builds): byte offsets stepped by hand (`off += 0x40` for loop 1's rows, `body += 0x40`
from 0x180 for the body matrix in loop 2) turn all [owner+offset] and scratch rows right: 45, only 7 rows by mnemonic. Left there: both
offsets are set too early (before the hoisted vectors), slots 0x48/0x4c/0x68, the owner read too late behind `m = r`. Left: the game holds &q in EDI across the call to operator- 0x11570 and copies m.row[3] in the second loop. i2p 213 -> 200 (the second loop's shaft end), 620 forms of the first loop none better: order of s / q / r / p, q as a reference or a pointer, the owner or the row block in a local; h18a 226 -> 213: the arrow is set and drawn through one
pointer (the game's EDI across the calls); an inlined DrawArrow helper gives the same code, q / r as rows of one matrix
254-267, the shaft start read before s 240, colour declaration orders no change; h11a no change, 369 climbed forms; h9a 315 -> 226 (~2400 climbed forms): the shaft and barb vectors
are declared once for both loops, the barbs are bound to const references, the first loop counts i < 8, and the tick
reuses its direction vector for the point (237 with a second one); `p = m.row[3]` in the second loop 244, `CVec4 L =`
in the tick 377. Left: the slot order (game red/a/b 0x20, tick d / green 0x30; ours 0x20 / 0x60), q through a register in
loop 1. w52h 501 -> 315 (insns 558 of 556): (1) the harness PartAnchor 0x128C30 stand-in (harness/physics/partdebugdraw.partfx.cpp) is now the REAL body with CONV_STACK(wide) and `#pragma inline_depth(8)` (the file's inline_depth(0) kept the CVec4::operator* calls out of line and gave this=EBX / ret slot ESI-EBX): conv line SAME (eax edx, two stack args, ret 8, 0x106 bytes) and 501 -> 486; (2) the two box anchors are `CVec4 a = PartAnchorAt(..)` / `b` (a static __forceinline helper = the game's inline expansion of PartAnchor over the owner pose rows and the model block; the by-value return is the game's dead x/y/w copy into slot 0x50) with SEPARATE a and b: the game loads a.z into EDX (0x132274) before the second anchor overwrites slot 0x20, the first DrawRect reads a.z and the second b.z (w49b's `one vector v, both rects read the second anchor's z` was a misreading and a behaviour bug; CONV_EXPOSE is gone) 486 -> 315. Left (97 slot rows): the frame order of the colour vectors (game: red/a/b 0x20, green 0x30, tail vector 0x40, red2 0x70, yellow 0xC0; ours green 0x20, tail 0x30, red/a/b 0x40, red2 0x90, yellow 0xA0; declaration order, a/b at function scope, q/r as pointers: no change), the loop-1 splat pair of h1 in regs vs h2's in memory. w52h tried without effect: q/r as CVec4 pointers, colours declared in another order, a/b declared at function scope, assignment instead of copy-init. Older: w49b 534 -> 501: the two anchors are ONE vector `v` (the game's single slot 0x20: its second DrawRect and the first read the SECOND anchor's z; the old separate a/b drew the first rect at a.z, a behaviour difference) with CONV_EXPOSE(v) after the first anchor (the game keeps that anchor's y adjust and x/y/w copies into slot 0x50 as dead stores; an explicit dead `CVec4 p = v;` copy after each anchor gives 450 but is a dead assignment, not applied); the 0x128C30 PartAnchor stand-in still takes the return slot in ESI whatever the body (a `CVec4 r = g_paVec` before the opaque call: same 534); older note (w18b 797 -> 534: the 0.2/0.3 splat locals were not source: the game hoists `(r - q) * 0.2f * 0.3f` (CVec4::operator*(float) twice) per loop (loop-invariant splats in stack slots, one pair per arrow loop, slots shared with other locals), so write the expression plainly (797 -> 686, prologue now identical); the arrow tail is a by-value copy `CVec4 p; p.v = ..` (one movaps, not a union copy) while q and r stay reached through the owner (686 -> 648); the tick's `L` likewise `.v` (648 -> 534). Left: slot layout (frame 0x254 vs 0x264: the game keeps a and b in ONE slot, 0x20, and does a partial x/y/w copy of each into 0x50 that ours drops as dead, together with the .y adjust), the second loop's tail argument (game: copy of r.row[3] at 0x110; copying it here cost 5), register homes of owner/model pointers (game EAX/ECX, ours EDI); esc517 911 -> 888: the harness's ToMatrix is harness/common/quatpos_opaque.h (memory-opaque, as the game's 0x13E50); esc466: the conv verdict had drifted to dbg in EAX (ret 4); CONV_STACK on both params restores the game's this=ECX + 2 pushed (913 -> 911); PartAnchor's stand-in still takes the return slot in ESI (game: stacked), the real body gives EBX (976); structure, stack params, PartAnchor call and loop shapes match; the game's inline budget calls CVec4::operator-(0x11570) in the loop-1 arrows and CVec4::Normalise(0x11640) in the two tick blocks out of line (CMatrix::operator* 0x116E0 matches) while inlining it in the loop-2 arrows, which flagless harnesses expand everywhere (the /d2 -inlT56 flag also breaks DrawRect/DrawBoxes' SetDebugUntextured inlining); tried: for-n loop vs forceinline helper (unrolled correctly with helper), HARNESS-LINK -inlT56/-inlT62, inline_depth(0) (everything out of line))

m58x: matching: no code; about 500 more symbols in front of the loops, see the note above (0 with it, 42 without). They also
keep the plain convention (both arguments pushed) that esc466 had pinned with CONV_STACK(dbg) and CONV_STACK(matrix).

`CVec4 dir;`
scratch: the ticks' direction, then the point on the segment (m58x)

`const SOverlayPoses *poses = (const SOverlayPoses *)dbg->m_owner;`
m27p: replaces m11l's memcpy of the row's address (42 too)

`h1 = Vec4Sub(m.row[0], m.row[2]) * 0.2f * 0.3f;`
m58x: written as in the first loop

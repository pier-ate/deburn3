p215_phys report (src/physics/physics_002.cpp; progress.py physics_002: 11/26, was 9/26 before this batch, no regressions)

va | size | status | attempts | note
0x00130B40 | 0x13d | MATCH | 1 | CPartProbe::Func_130B40 (this=EDX, 5 stack args, ret 0x14); new view struct in partfx.h
0x00128860 | 0x145 | MATCH | 5 | CPartFx::PartMatrix; real definition replaces the old stand-in in harness/physics/physics_002.standins.cpp
0x0012D310 | 0x14e | NONMATCHING | 8 | AxisAngleBetween; only b/out homes swapped (game b=EBX from stack, return slot ESI; ours b=ESI, out=EBX), ops identical
0x001309F0 | 0x14f | NONMATCHING | 7 | MeshClosest; only the loop's normal-pointer reload uses EDX where game uses ECX; rest identical

New matching rules
- A header inline the game calls OUT of line (CVec4::Length 0x13C10) with the driver already at /d2:-inlT60: inlsweep with a lower T fails ("build failed", the driver's own /d2 collides with HARNESS_LINKFLAGS) and editing the driver's T to 40/20 lost matches. What worked: `#pragma inline_depth(0)` ... `#pragma inline_depth()` around just that function, and write every copy that the game does inline as raw operations: `m.row[0].v = g_vecX.v` (movaps), `memcpy(&m.row[3], &m_50, sizeof(CVec4))` (gives the four integer dword moves; `a.x=b.x...` gives movss, `row = vec` calls operator=). Inside such a region CVec4 operator=, Vec4Cross, IsNearZero, LengthSq, Normalise all become calls; a call the game expands (first IsNearZero of 0x12D310) must be open-coded with intrinsics; `static __forceinline` was NOT inlined under inline_depth(0).
- 0x128860 float tail: `(1-len)*(ref-x) + (pose.x + x)`: the parenthesised sum reproduces `xmm2 = pose + x; xmm1 += xmm2`.
- A hidden-return-slot CVec4 function whose slot sits in ESI in the game (0x12D310): writing it as a struct return gives slot=EBX(stack), b=EDI, angle=ESI. An explicit `CVec4 *F(a, angle, out, b)` that returns `out` (copy via memcpy) gives angle=EDI, out/b in ESI/EBX; declaration order does not decide, use counts do (out stores as per-field copies make out=ESI but move angle to EBX).
- Stand-in for a callee that takes (EAX, EDX, ESI, EDI + 3 stack, caller-pop) while ECX is only clobbered: use the EAX param first (before any call), force EDX with `g_fsink(int, (int)v2)` (address-taken `__fastcall FSink`, first arg = a dummy global for ECX) as the second statement, keep the other two as ESI/EDI by loading/storing through them after g_fp(); a param first used AFTER the FSink call falls to ESI/stack. Register roles came out permuted vs declaration order (n went to ESI, v1 to EAX): swap the two declarations until convprobe/diff shows the right roles.
- Tools: tryfn.py prints the diff of every function in the TU, not just the requested one; filter by the symbol line (build/agent_p215_phys/t.sh).

Split corrections: none. (0x130700 is a separate un-decompiled function in the same TU, 0x130700-0x1309ef.)

Merge items for header owners (additions only, include/physics/partfx.h, appended at the end)
- struct SPartMesh (+0x00 tris, +0x04 normals, +0x10 edges, +0x18 edgeCount, +0x19 triCount), SPartAnchors/SPartAnchorOwner, CPartProbe (this view of the part object, +0x10 owner -> +0x40 -> anchors at +0xE80/+0xE90; fold into CPartFx/CPartDyn views later), decls of CPartProbe::Func_130B40, MeshClosest (0x1309F0), TriProject (0x130700, stand-in only, not decompiled), CVec4 *__stdcall AxisAngleBetween(a, angle, out, b) (0x12D310).
- src/physics/physics_002.cpp now includes vehicle/crashprops.h (SignedAngleAbout decl) and <string.h>.

Harness changes: removed the PartMatrix stand-in from harness/physics/physics_002.standins.cpp; added SignedAngleAbout (0x10C3B0) and TriProject (0x130700) stand-ins there; driver defines g_vecX/Y/Z (escaped) and calls CallAxisAngle/CallProbe.

Proposed symbols.csv rows
0x0012D310,AxisAngleBetween,function,custom (a=EAX; angle=EDI; return slot=ESI; b stack; ret 4),medium,p215_phys,axis (Y if degenerate) and signed angle in (-180;180] between two directions; callers 0x12D948 0x12DD2E 0x12DDA3
0x001309F0,MeshClosest,function,custom (mesh=EAX; 3 stack; caller-pop),medium,p215_phys,distance from p to nearest triangle whose plane projection lands inside it (FLT_MAX none); *out=projected point
0x00130B40,CPartProbe::Func_130B40,function,member this=EDX 5 stack ret 0x14,medium,p215_phys,nearest vertex of verts to a point on probe segment among edge records with type id; falls back to MeshClosest
0x00130700,TriProject,function,custom (n=EAX; v2=EDX; v1=ESI; out=EDI; p v0 maxSq stack; caller-pop; bool),low,p215_phys,projects p onto triangle plane within maxSq and inside; not decompiled

Context pack gaps
- Pack said 0x130700 "same TU, not yet decompiled; no stand-in": register roles had to be read off its disassembly (n=EAX, v2=EDX, v1=ESI, out=EDI, p/v0/maxSq stack).
- Pack listed 0x13C10/0x3B060/0x11640 as "needs inline_depth(0) around the caller" but not that this turns every CVec4 operator= into a call (the copies must then be written raw), nor that inlsweep fails when the driver already carries a /d2:-inlT.
- The PartMatrix stand-in in physics_002.standins.cpp was not flagged as a duplicate-to-remove when the real body is added.
- tryfn.py with targets prints every function's diff (no filtering).
- NOTE: the "0x12c3f0 ?inline_depth@@: symbol not found" line in the TU status is a pre-existing comment-parse quirk (that annotation's NONMATCHING note mentions inline_depth), unrelated to this batch.

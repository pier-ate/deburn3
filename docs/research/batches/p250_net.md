Batch p250_net report (TU src/net/C_vt_003AC6E8.cpp, harness/net/C_vt_003AC6E8.*)

va         | size  | status         | attempts | note
0x000FF270 | 0x2d5 | NONMATCHING    | 9 (over budget; counted by compile runs while discovering structure) | Orthonormalise. Inlining structure matches: degenerate cases inline the cross product, main case calls Dot/Vec4Cross/operator=/Normalise out of line (reproduced by building the function under #pragma inline_depth(0) with spelled-out _mm cross products in the degenerate arms). Differs: original keeps the first two NormaliseLength results in the stack slots of the later CVec4 d ([esp+0x10]/[esp+0x14], stored after each call, reloaded for the compares); mine keeps them in xmm4/xmm5 (volatile locals reproduce store+reload but at other slots); A/B/C block order of the final 3-way pick (orig A,B,C with B reached from two compares).
0x001019B0 | 0x2d7 | NONMATCHING    | 4 | Func_1019B0 (ret 4 stdcall, now defined in src; harness stand-in removed). Logic, calls (SetVelocity, 2x inlined SetMasterMatrix, CMatrix::operator*, Orthonormalise, NormaliseLook) agree. Differs: original walks the ring with pointer base ring+0x20 in loop 1 (m_b0 at +0x90) and &m_b0 in loop 2, recomputing b+0x3c20 for the search; mine bases at ring+0, spills it (frame 0xa4 vs 0x94).
0x00103FB0 | 0x2e6 | NONMATCHING    | 3 | CPoseMatrixFull::UnpackFull (now defined in src, returns bool; harness stand-in removed). Same fixed-point decode lo/hi register-role issue as Unpack 0x103660, plus position-maths scheduling.
0x00102CA0 | 0x32c | not-attempted  | 0 | budget (70 tool calls) used on the above.

New matching rules / findings
- Mixed inlining in one function (some sites of a header inline expanded, others calling the COMDAT copy): `#pragma inline_depth(0)` around the whole function out-lines every header inline; the sites the game inlined must then be spelled out with _mm intrinsics in the body (a __forceinline helper is ALSO out-lined under depth 0). Reproduced for Orthonormalise.
- Float results of a callee that sit in memory slots shared with a later address-taken CVec4 local (spill+reload) are not reproduced by plain locals: the optimiser promotes to xmm4/xmm5. Unsolved (see 0xFF270).
- Marking the CVec4::NormaliseLength stand-in as clobbering all xmm regressed SetVelocity/MatrixToQuatAxis: the real clobber set (xmm0-3) is the correct one; the spill in Orthonormalise is not from a clobber-all callee.
- SetMasterMatrix (0xFFBF0) is expanded inline twice in 0x1019B0: write a `static __forceinline` copy of its body (src/net) for pose cars.

Split corrections: none found.

Merge items (headers): none (no include/ files changed). Declarations changed inside src/net/C_vt_003AC6E8.cpp only: CPoseMatrixFull::UnpackFull is now `bool`; harness/net/C_vt_003AC6E8.drv.cpp updated to match (stand-ins for Orthonormalise, Func_1019B0, UnpackFull removed from the driver).

Proposed symbols.csv rows (only if not present):
0x000FF270,Orthonormalise,function,custom(esi=matrix),medium,p250_net,"rows normalised, degenerate row rebuilt by cross product, else two rows with smallest |dot|"
0x001019B0,Func_1019B0,function,stdcall(ret 4),medium,p250_net,"applies pose-ring entries of a CNetPlayer to traffic cars (SetVelocity/SetMasterMatrix)"
0x00103FB0,CPoseMatrixFull::UnpackFull,function,thiscall(this=eax msg=edi ret 0x14),medium,p250_net,"unpacks a 0x30-byte car message; returns bool"

Context pack gaps
- Pack listed 0x1019B0 / 0x103FB0 / 0xFF270 as having harness stand-ins in the driver; they had to be deleted by hand (pack could say "stand-in in drv: remove when defining").
- NormaliseLength was listed "can be included as the real callee" but a clobber-all stand-in experiment needed knowing it is used by 3 matched functions in this TU.
- tryfn prints the diff BEFORE each function's header line (easy to misread); an option to print only the requested targets would help.

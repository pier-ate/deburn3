Batch p333_phys report

va         | size  | status         | attempts | note
0x0012CEF0 | 0x390 | NONMATCHING    | 5 | physics_002.cpp CPartFxEnd::Func_12CEF0(bool wide) (this=EAX, wide stack, ret 4). Arm test `(wide && j==0) || (!wide && j==1)` reproduces the game's branch layout (the ?: form did not); vector maths/calls match. Differs: game keeps n in EBX and loads m_pose/m_model (and ent.y in XMM2) before the 2nd PartAnchor call in arm B, we load after the call and spill n; frame 0x74 vs 0x84.
0x0017FFF0 | 0x3cd | NONMATCHING    | 6 | corona.cpp FxSub17FFF0 (real body now; driver stand-in removed). Structure, constants, RNG, operator*= x2, TransformPoint, Float, operator+=, AddPoint set-up all match. Differs: stack layout (game frame 0xb4, height float h inside an otherwise unused 16-byte slot at [esp+0x3c], TransformPoint result shares the vel slot; ours 0xa4) and `add edi,0xe80` once for the e80/e90 reads.
0x00183140 | 0x395 | not-attempted  | 0 | budget; 7 stack dwords (ret 0x1c) + EAX/ECX; needs CSparkPool::Add stand-in (0x43fc0: EAX, EDI, xmm5, 2 stack, ret 8) and full caller push list (convprobe --callers).
0x00186E70 | 0x36c (disasm ends 0x1871b6 = 0x346) | not-attempted | 0 | budget; ECX=this ptr, 1 stack, ret 4, switch on byte [obj+0x10] (jump table 0x1871b8, 9 entries), CRandom::PointInRange call.

Counts: matched 0 / attempted 2 / assigned 4. progress.py: corona 12/30 (was 12/29), physics_002 13/39 (was 13/38): no regression.

New rules / observations
- 3-float vector built from loads (`p.x=a; p.y=b; p.z=c*k`): write the three loads into float locals first (pz, py, px), then the three stores; direct stores in either order interleave load/store (0x17FFF0).
- Constants like 0.1 may be 0x3dcccccc (0.099999994f), not 0.1f: use the shortest repr of the pooled bits (0x3b1b54).
- `(a && j==0) || (!a && j==1)` gives the game's `test al; je L; test j; je A / L: cmp j,1; jne B` layout where `a ? j==0 : j==1` gives sete (0x12CEF0).
- A CVec4 return-by-value copy in a loop head (`pos = PartAnchor(..)` then reloaded from its slot) comes from `CVec4 pos; pos = f();` (not `CVec4 pos = f();`).
- Using a 16-byte local only for its .w changes frame size by exactly 0x10 (hv.w trick) but adds another slot elsewhere; not a fix.

Split corrections: none. 0x186E70 size: batch said 0x36c, the disassembly ends at 0x1871b6 (0x346) with the jump table following at 0x1871b8.

Merge items (include/): include/physics/partfx.h: added `void CPartFxEnd::Func_12CEF0(bool wide);` (0x12CEF0). No existing declaration changed.
Harness: harness/physics/corona.drv.cpp: removed the FxSub17FFF0 stand-in (replaced by the real body in src/physics/corona.cpp), added HARNESS-LINK /d2 line at the top; new harness/physics/corona.fx17ff.cpp (CRandom::Float body, CTrail::AddPoint stand-in, g_breakerRandScale dynamic definition, includes src/app/app_001.cpp under inline_depth(0)). harness/physics/physics_002.drv.cpp: CallLinks helper + call. Other drivers that include src/physics/corona.cpp as a callee (if any) now need CRandom::Float, CTrail::AddPoint, TransformPoint/operator+= out-of-line copies and g_breakerRandScale: none found by grep during this run (not exhaustively checked).

Proposed symbols.csv rows
0x0012CEF0,CPartFxEnd::Func_12CEF0,function,thiscall-eax-stack1,medium,p333_phys,re-aims the two link parts of a chain end (index 1/4 then paired part); wide bool on stack ret 4
0x0017FFF0,FxSub17FFF0,function,stdcall,medium,p333_phys,fast-car crash smoke trail: points added to the fx CTrail (fx+0x39DD0)

Context pack gaps
- Pack gave no Ghidra pseudo-C section; had to grep build/decomp/<tu>.c.
- Stack-argument callers' full push list was not shown for 0x183140 (only the last three).
- Pack did not warn that a driver stand-in (FxSub17FFF0 in corona.drv.cpp) already exists for a target function and must be removed.
- include/fx/fxtypes.h cannot be included next to physics/corona.h (SFxCar redefinition); g_breakerRandScale needs a local extern.
- tryfn.py prints each function's diff block BEFORE its status line (helper: build/agent_p333_phys/blk.sh).

p330_phys report

va        | size  | status        | attempts | note
0x0017F360 | 0x30c | NONMATCHING   | 8 | CCoronaFx::Func_17F360 (this=ESI). Convention, frame 0x10, UpdateSparks call, tail match; loop differs (game walks slot 0 of each 8-slot block, eax=this+0x138, z stored before y; ours rebases the induction pointer mid-block and pads the loop head)
0x00183BD0 | 0x2d6 | not-attempted | 0 | collision-pair dispatcher; needs stand-ins for 0x183EF0, 0x184590 (undecompiled), audio 0x150480/0x14DDF0/0x14E780/0x14E960 and 8-entry jump tables; out of tool budget
0x0017F7E0 | 0x322 | not-attempted | 0 | Prep_17F7E0(void *corona, int flag) stdcall ret 8 (decl exists in src/debug/entitymgr.cpp:486); ~14 callees without stand-ins (0x34130, 0x367c0, 0x38200 custom conv); out of tool budget
0x0012A8B0 | 0x34e | NONMATCHING   | 5 | CPartFx::Func_12A8B0 (this=ESI, ret 0x14). Flow, frame 0xe8, all calls and constants match; differs: idx/a registers (game idx=EBX, a=EDI), axis stores scheduled after the pushes, blend uses operator*(float) expanded (t spilled and addressed). Callers 0x12AC00..0x12AD10 still MATCH with the real body. 

TU counts: corona 12/29 (was 12/28 + the new NONMATCHING), physics_002 13/38 (unchanged). No regressions.

New matching rules / notes
- 0x17F360: a 3x8 unrolled slot loop wants a shared CVec4 temp declared outside a __forceinline helper (reference param) to get one stack slot (frame 0x10); a per-element local gives a 0x80 frame; `old = s->v` (assignment) gives movaps, `CVec4 old = s->v` gives four int moves.
- 0x12A8B0: float blend `a + (b-a)*t` where the game spills t and takes its address is operator*(float) expanded; under inline_depth(0) the header op is an out-of-line call, so it cannot be written naturally.
- CPartFx pose/model offsets confirmed (same as 0x129D00): model +0x270 rest [part][2], +0x770 base [part][2]; pose +0x900 out [part][2], +0xC00 rotated [part][2], +0xF00 swing floats [part][2], +0xF90 accum float [part], +0x4B2 state byte [part], +0x101C flags.

Split corrections: none. Note 0x183BD0 ends at 0x183EA6 (size 0x2d6, jump tables 0x183EA8/0x183EC8 follow), not 0x318.

Merge items (include/)
- include/physics/corona.h: added `void Func_17F360();` to struct CCoronaFx (after EndUpdate).
- harness/physics/physics_002.standins.cpp: removed the CPartFx::Func_12A8B0 stand-in (real body now in src/physics/physics_002.cpp).
- harness/physics/corona.drv.cpp: added UpdateSparks stand-in (0x18AF90, stdcall ret 8, ALIGN_NEED), g_worldTime definition, g_fx.Func_17F360() call (0x1aa8d9: mov esi,0x5a9a00). dupsyms: UpdateSparks(SSparkParticle*, float) declared in corona.cpp matches the world_002.cpp definition.

Proposed symbols.csv rows
0x0017F360,CCoronaFx::Func_17F360,func,thiscall_esi,medium,p330_phys,per-frame: UpdateSparks(g_fxFireSys) + wobble stamp on 24 slots + additive RNG step
0x0012A8B0,CPartFx::Func_12A8B0,func,thiscall_esi_stack5,medium,p330_phys,hinge swing between two parts: ret 0x14

ctxpack issues
- 0x183BD0 note says 0x318 bytes but disassembly ends at 0x183EA6 (jump tables follow); already noted by pack.
- Pack listed `convention regs[ebx]` for 0x183BD0 although EBX is assigned from [eax+0xc] on the path (flow-insensitive read); real convention is stdcall(2 stack).
- Pack said 0x17F7E0 callee 0x44470 etc. have no decl; src/debug/entitymgr.cpp:486 already declares Prep_17F7E0.
- Pack's stand-in list for 0x12A8B0 missed that harness/physics/physics_002.standins.cpp:32 holds a stand-in that must be deleted once the real body is defined.
- tryfn prints the whole TU's diffs, not only the requested function (the target block is the lines before its status line).

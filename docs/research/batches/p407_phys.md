Batch p407_phys report (src/physics/corona.cpp, TU 0x17E490-0x188750)

va | size | status | attempts | note
0x00182920 | 0x389 (batch said 0x18f; false start at 0x182AB0) | NONMATCHING | 2 | FxSpawnImpact. Flow/constants/rng/call sequence match. Differs: frame 0xe4 vs 0xb4 (game keeps lo/quarter/hi/up/ranges/diff in separate 16-byte slots, diff at +0xe0) and XMM numbering (scale XMM5, k XMM3 in the game; XMM6/XMM2 ours). Dot() for the plane test is right (scalar form changes the code).
0x001868A0 | 0x308 | NONMATCHING | 2 | FxHitSparks1868A0 (fx=EBX, car on the stack, ret 4). Frame 0xc8 vs 0xb8 (one extra 16-byte temp), slot layout differs; body, callees and call set-ups as the game. Game reuses the (0,1,0) vector as the offset: x = z = r*s + s*0.5, y = 1 (this reduced the diff).
0x00183BD0 | 0x2D6 (batch said 0x318) | NONMATCHING | 2 | FxHitContact (fx, cue on the stack, ret 8). Both jump tables (kinds 0..7, fall-through cases 0->1->2) now reproduced; register homes differ (game cue=ESI, secondary entity=EDI, primary car=EBX loaded late).
0x00183140 | 0x395 | NONMATCHING | 4 | FxGlassSpray183140. Differs in convention (game tbl=EAX->ESI, fx=EBX, n and pool pointer spilled; ours tbl=EDX, pool/n in callee-saved) and frame (0x104 vs 0xc4). Flow and call set-ups as the game.
Summary: 0 matched / 4 attempted / 4 assigned. TU progress corona: 12/47 (before: 12/43; no regression).

New matching rules / findings
- CVec4 plane test `dot = a.x*b.x + ...` must be a.Dot(b): the game's mulps+shufps chain through a stored float (FxSpawnImpact, GlassSpray, HitSparks).
- A callee-saved vec arg in a stand-in (CSparkPool::Add vel=EDI): ours landed in ESI. Fix = a second local used more times than the param (`int k = g_s4; ... k + (int)vel.x + k + k`) so k takes ESI and vel EDI (a local used only twice does NOT take ESI; use count wins). Applied to the CSparkPool::Add stand-in in harness/physics/corona.drv.cpp (checked by --dump: pos=EAX, vel=EDI).
- Jump tables with fall-through: `case 0: if(!A) return; case 1: if (kind==1) {..} case 2: ..` reproduces the 0x183BD0 tables (8-entry dword tables, 3/4 share, 5/7 exit). Writing 0/1/2 as one shared body gave a compare chain instead.
- FxGlassSpray183140's 6th stack param is a CVec4 pointer (kind 3 reads |*spd|), not `int zero`; the 4th stack dword (+0x14) of 0x183140 = spd. Declaration changed (see merge items).
- 0x182920/0x183140 mirror 0x182CB0 (FxBurst182CB0): same range-build prologue, same frame-size mismatch class; a fix for one probably fixes all three (unsolved; permuter candidates).

Split corrections
- 0x182920 real extent 0x182920-0x182ca9 (size 0x389): config/function_starts_vtable_agent.csv line 3321 lists a false start at 0x182ab0 (movs inside the function: `subps xmm3,xmm4` at 0x182ab0).
- 0x183BD0 real extent 0x183bd0-0x183ea6 (0x2d6), not 0x318.

Merge items for header owners
- include/physics/corona.h: FxGlassSpray183140 signature changed (it is only used in src/physics/corona.cpp, updated): `(const CVec4 *tbl, int kind, CCoronaFx *fx, const CVec4 *pos, const CVec4 &axis, const CVec4 *spd, const CVec4 &vel, float size, float h)` (tbl moved first: register param order; `int zero` -> `const CVec4 *spd`). include/physics/carphyscallees.h comment at line 54 says kind=ECX, tbl=EAX: still true.
- corona.h additions: struct SFxGlassKind {int pool; float spread; float rise;} + extern g_fxGlassKinds[] (0x60DFE0, 12-byte records); externs g_fxImpactAcc (0x41A534), g_fxGlassAcc (0x41A52C), g_fxScrapeSparkScale (0x41A520, 0.15f); prototypes FxHitSparks1868A0, FxHitContact. These globals are defined only in harness/physics/corona.drv.cpp / corona.p407.cpp: datadefs/ltcgfull still needs real definitions (.data floats 0x41A52C/0x41A534 are written at run time; 0x41A520 is read-only).
- SCarBody (cardamage.h): +0x290 (CScrapeEmitter), +0x2BA (state byte: 0 steady, 2 crash, else typed cue), +0x2B8 (short cue type) and +0x1920 racer field are accessed through casts; candidates for real members.
- CCueCar::m_2BA is `bool` but the game compares it with 2 (byte); the code reads it as unsigned char via a cast.
- New harness file harness/physics/corona.p407.cpp (stand-ins: CScrapeEmitter::AddPoint 0x44EF0 this=EDI mgr=EDX; CTrackAudio::Func_150480, Func_14DDF0, Func_14E780, Func_14E960; g_cueTable). Removed from corona.drv.cpp: the FxGlassSpray183140 and FxSpawnImpact stand-ins (real bodies now in src).

Proposed config/symbols.csv rows (only addresses not already present)
0x001868A0,FxHitSparks1868A0,function,custom(ebx=fx;stack 1;ret 4),medium,p407_phys,scrape sparks under an upright car then hit spray; called from 0x1839E0 at 0x183B4C
0x00183BD0,FxHitContact,function,custom(stack 2;ret 8),medium,p407_phys,contact dispatcher: lower-kind emitter primary; calls FxHit183EF0/FxHitEffects/FxImpact/FxSub188600 then CTrackAudio::Func_14E960
0x0041A534,g_fxImpactAcc,data,float,medium,p407_phys,fractional impact-spark carry (.data)
0x0041A52C,g_fxGlassAcc,data,float,medium,p407_phys,fractional glass-spark carry (.data)
0x0041A520,g_fxScrapeSparkScale,data,float,medium,p407_phys,scrape spark offset scale 0.15 (.data)
0x0060DFE0,g_fxGlassKinds,data,SFxGlassKind[],medium,p407_phys,12-byte records {pool index; spread; rise} indexed by glass spray kind (0x60DFD0 + 0x10)

Context pack corrections
- Pack listed FxSpawnImpact as 0x18f bytes ending at 0x182ab0 (false start) and 0x183BD0 as 0x318; real sizes 0x389 and 0x2d6 (pack's own EXTENT note was right for the first).
- The pack's FxGlassSpray183140 "declaration" described the 3rd-from-last stack dword as `int zero`; it is a CVec4 pointer (kind 3 dereferences it).
- Pack showed CSparkPool::Add vel=EDI but the existing stand-in produced ESI; not flagged by convprobe match (register sets only). tools/ctxpack.py could run `convprobe match` on stand-ins used by a batch and report role (not set) mismatches.
- tryfn prints the diffs of ALL differing functions in the TU (diff text precedes its status header line); had to locate the target by header line numbers.

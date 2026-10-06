p357_phys report
================
va | size | status | attempts | note
0x0017E8A0 | 0x557 | NONMATCHING | 8 | CCoronaFx::Construct (CB3EffectsManager::Construct), this=EBX. Loops, calls, ctor-without-null-check, prologue match; differs: 0x5AD78/0x5AD70 store order, list set-up store order, spark colour blocks (loads w,z,y,x then mul/store z,y,x,w with xmm0=255 hoisted first). In src/physics/corona.cpp.
0x00184590 | 0x533 | NONMATCHING | 2 | FxHitEffects (src=EAX, car=ECX, fx/e on stack, ret 8). Body/call set-ups/rumble tail as game; register homes differ (game src=EBX reused for h, car=EDI, n=ESI; ours src=EDI, car=EBX, n=EDX) and dist loaded into XMM0 before each compare. In src/physics/corona.cpp.
0x0012BEB0 | 0x53c | NONMATCHING | 3 | CPartDyn::Func_12BEB0. Very close (flow, x87 rng, calls identical) but Func_14ECB0 pos goes on the stack in ours (EBX in game) and block order of a/b products differs. DISABLED with #if 0 in src and driver: compiling it drifted matched 0x12AC70/0x12ACC0/0x12AD10 (13 -> 10 in physics_002). Not bisected: suspect its many calls to the in-TU real 0x12A8B0 (this=ESI) changing that callee's LTCG convention for its other callers.
0x0012C860 | 0x686 | NONMATCHING (first draft, disabled) | 1 | CPartDyn::Func_12C860, draft from Ghidra, compiled OK, never diffed. Currently #if 0 (see above); re-enable together with 0x12BEB0 after fixing the drift.

Counts: matched 0 / attempted 4 / assigned 4. corona 12/39 matched (no regression); physics_002 13/45 (no regression after disabling).

New rules / findings
- Placement construction without the null check: `((CScrapeMgr *)p)->CScrapeMgr::CScrapeMgr();` (explicit ctor call, VC 7.1 extension) emits no `cmp eax,0; je`; `new (p,0) T` with a throw() operator new still emitted the check here (address arithmetic, not a constant).
- Float colour scale blocks: arguments loaded in order w,z,y,x match the game when the helper takes the values as args and stores x,y,z,w; storing z,y,x,w with the loads inside the helper gives a different load order.
- A caller that is an aligned frame holding two CDebugBox (CVec4) locals makes Func_14ECB0's pos (EBX direct in the standins) go to the stack; driver helper must be plain, and still did (open).
- CCoronaFx::Construct: this arrives in EBX direct only when the CreateShape stand-in has this=EDI with extra post-call uses of a pointer local (`int *q = g_pq; ... q[0..2], this`), so the loop counter takes ESI.

Split corrections
- 0x12C860: real extent 0x12C860-0x12CEE6 (size 0x686); the start list cuts it at 0x12CDC0 (false start inside it; 0x12CDC0 has no callers). Add to config/function_starts_vtable_agent.csv removal of 0x12CDC0.
- 0x17E8A0 ghidra size 0x54D vs pack 0x557 (padding), harmless.

Merge items (include/ additions only)
- include/physics/corona.h: CCoronaFx::Construct() declared; new block "added by p357_phys": SFxSparkDef, g_fxSparkDefs/g_fxPoolSizes/g_fxPoolStarts/g_fxShapeParticles/g_fxListParticles/g_fxListNext/g_trailRng externs, SFxRumbleRacer/SFxRumbleCar/SFxHitSrc, FxHitEffects, g_fxTable60DFC0, g_fxJolt* externs.
- include/physics/partfx.h: CPartDyn gained Func_12BEB0(float,float), Func_12C860() and trailing fields pad15C, m_160[6], m_178, m_17c, m_180, m_184, m_185 (offsets from code).
- src/physics/physics_002.cpp: includes game/raceobj.h (needed only by the disabled 12C860).
- New harness files: harness/physics/corona.p357.cpp, harness/physics/physics_002.p357.cpp; driver edits in corona.drv.cpp (CallConstruct, FxHitEffects call) and physics_002.drv.cpp (CallSnd, under #if 0).

Proposed config/symbols.csv rows
0x0017E8A0,CCoronaFx::Construct,function,custom (this=EBX),medium,p357_phys,CB3EffectsManager::Construct: trail memory, scrape mgr, list windows, pools, sparks, trails
0x00184590,FxHitEffects,function,custom (src=EAX car=ECX stack fx e; ret 8),medium,p357_phys,contact sparks/steam + controller jolt
0x0012BEB0,CPartDyn::Func_12BEB0,function,custom (this=EAX; ret 8),medium,p357_phys,per-part sound/effect update
0x0012C860,CPartDyn::Func_12C860,function,custom (this=EAX),low,p357_phys,per-part wear/flip update; real size 0x686
0x0060DFC0,g_fxTable60DFC0,data,,medium,p357_phys,table passed by address to FxSub188600 (0x60DFD0 is the other entry)
0x004A1CB8,g_fxJoltModeA,data,int,medium,p357_phys,0 small motor 1 large (hit rumble, non-player-flag)
0x004A1CBC,g_fxJoltFadeA,data,float,medium,p357_phys,large-motor fade
0x004A1CC0,g_fxJoltModeB,data,int,medium,p357_phys,same for the flagged racer
0x004A1CC4,g_fxJoltFadeB,data,float,medium,p357_phys,
0x003C8474,g_fxJoltScaleA,data,float 1.0,medium,p357_phys,
0x003C8478,g_fxJoltTimeA,data,float 0.05,medium,p357_phys,
0x003C847C,g_fxJoltScaleB,data,float 1.0,medium,p357_phys,
0x003C8480,g_fxJoltTimeB,data,float 0.1,medium,p357_phys,
0x0045D1A0,g_trailRng,data,CRandom,medium,p357_phys,seeded 0xFD462907/0x02B9D6F8 by 0x17E8A0
0x003EADE8,g_fxSparkDefs,data,SFxSparkDef[4],medium,p357_phys,stride 0x50
0x0045D4C0,g_fxListParticles,data,SFxParticle[],medium,p357_phys,stride 0x30
0x00549FE0,g_fxShapeParticles,data,,medium,p357_phys,stride 0x60
0x004A1D14,g_fxListNext,data,int,medium,p357_phys,next free index in g_fxListParticles
0x00387470,g_fxPoolSizes,data,int[4],medium,p357_phys,
0x00387480,g_fxPoolStarts,data,int[4],medium,p357_phys,

Context-pack gaps (for ctxpack.py)
- 0x184590 / 0x12BEB0 / 0x12C860: no per-argument roles for custom-convention params; had to read the callers.
- 0x17E8A0 callee 0x44BF0 pack said real def can be included, but the explicit-ctor form was needed; null-check pitfall not mentioned.
- Pack listed 0x180650 / FxHitVelocity etc. as stand-in present while the real defs are in the same TU (ambiguous).
- tools/tryfn.py prints the diff for every function of the TU that differs, not only the targets (output hundreds of lines); a --only filter would save calls.
- 0x12C860 extent: pack correctly flagged; real size 0x686 (task said 0x55f).

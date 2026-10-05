p339_rend report
va | size | status | attempts | note
0x00039F60 | 0x45e | MATCH | 2 | SetTrailPassStates (new name): SConst4 const 100, render states 0x40,0x3B,0x43,0x93,0x3C, shaders from gm+0x468/+0x46C, stage 0/1 states; the bump-matrix stage states 0x16,0x17,0x19,0x18 are written twice (first group is dead, game keeps both flag checks)
0x00038D10 | 0x424 | NONMATCHING | ~11 (over budget, variants) | Render_Begin (name taken from the existing src/debug/entitymgr.cpp declaration). Body complete; frame 0x54 vs game 0x64: our negation temp shares a slot with lightB; game keeps 5 vec slots (lightB lowest, then col, fog, negCol, temp). Also game addresses the fog fields off entry+0x10 (esi = entry+0x10, uses [esi],[esi+0x10]); our view struct at +0x10 gives [esi+0x20]. Declaration orders tried: 6. Candidate for permuter.
0x0003C390 | 0x400 | NONMATCHING | 3 | CShapeParticlePool::Draw. Matches up to the XGMatrixRotationAxis (0x1CF251, axis in ECX) call; game builds its 4x4 identity matrix before AND again after the rotation call and has a bigger frame (0x178 vs 0x138); diff 159 lines.
0x000496E0 | 0x3ed | not-attempted | 0 | BoostFlameSide0: out of tool budget (heavy SSE + 3 CVec4 temps, args ebp+8/c/10 on the stack)

New rules
- Render state/stage-state inline queues: value store follows the NEXT flag check in the asm (scheduling); map each value store to its state by address ((addr-0x75D4A0)/4 = state; stage state (addr-0x75D740)/16 = type), do not read them in asm order.
- A group of RwXbSetStageState calls repeated twice in the game (two dirty-flag checks, only one value store) = the same four calls written twice; first values are dead.
- Float passed as a state value through memory (movss [esp+N]; mov eax,[esp+N]) = `float f; ... *(RwUInt32 *)&f` with f a named local; integer immediates for float bits (0x3F666666) are plain integer literals.

Split corrections: none.

Merge items (header owners)
- include/render/lightvolume.h: added declarations `void SetTrailPassStates(); // 0x39F60` and `void Render_Begin(); // 0x38D10` after SetBlurPassStates.
- include/render/shapeparticles.h: added member `void Draw(float time);` to CShapeParticlePool (this in EDI, time on stack).
- include/render/graphicsmgr.h: CGraphicsManager still holds pads over +0x468/+0x46C (shader handles), +0x4A8/+0x4AC.. (trail textures), +0x5C0, +0x660..+0x66C (CVec4), +0x670; src/render/render_009.cpp reads them through a GM_WORD macro / casts. Suggest named fields (not done: existing declaration).
- include/world/environment.h: CEnvEntry bytes +0x10..+0x27 (fog RGB floats, +0x20 fog end, +0x24 fog range) are padding; render_009.cpp uses a local SEnvFogView.

Harness changes: render_009.drv.cpp (+SetTrailPassStates/Render_Begin calls, g_texAnimPhase, g_549E08), render_009.d3d.cpp (+D3DDevice_SetVertexShaderConstant4 stand-in), render_014.drv.cpp (+HARNESS-LINK xgraphicsltcg, pools array, RwXbDrawPrim stand-in, g_shapeGravity4, g_graphicsManager).
progress: render_009 5/7, render_014 2/3 (Draw nonmatching), C_vt_003AB368 9/16 unchanged.

Proposed symbols.csv rows
0x00039F60,SetTrailPassStates,function,cdecl,medium,p339_rend,sets trail pass VS const+render/stage states
0x00038D10,Render_Begin,function,cdecl,medium,p339_rend,fog+light VS constants and render states
0x001CF251,XGMatrixRotationAxis,function,custom,medium,p339_rend,pOut+angle on stack axis in ECX ret 8
0x001D7D30,RwXbDrawPrim,function,cdecl,low,p339_rend,(primType start count) as called by 0x3C390
0x003FBED0,g_shapeGravity4,data,,medium,p339_rend,CVec4 gravity used by CShapeParticlePool::Draw

Pack gaps: pack gave the entry's offsets in graphicsmgr/environment as padding with no field names (needed manual offset-to-state mapping); the "first reads" list for 0x38D10 missed that it is a no-arg function called with ebp pushed by a caller (fine).

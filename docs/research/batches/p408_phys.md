Batch p408_phys report

va         | size  | status      | attempts | note
0x00129770 | 0x13c | NONMATCHING | 6 | CPartDyn::Func_129770 now defined (stand-in removed from standins.cpp). Same frame/flow as the game; game keeps pos in XMM0 across the scale switch and passes by-value copies of ext/pos to min/max; ours reloads. Written outside inline_depth(0) (#pragma inline_depth() before, (0) after) so CVec4 ops inline.
0x001314d0 | 0x2ad | NONMATCHING | 7 | PartMeshRefit (free __stdcall, hull=ESI). Whole body + 130C80/127340/127cc0/128180 call tail match in shape; only diff is an extra `xor ebx,ebx` zero hoist (cmp al,bl) that re-homes triangle-loop offsets ECX/EDX. Permuter candidate.
0x0012fa40 | 0x497 | NONMATCHING | 4 | SpawnDebrisPiece (signature as declared in physics_001/surfaces). Body flow, constants and callees follow the game; convention differs: game c=ECX (ret 0x2c), ours c on stack (ret 0x30) and `one` preloaded into EDI.
0x0012e4d0 | 0x6c5 | not-attempted | 0 | ran out of budget (about 25 callees, aligned frame, needs stand-ins for 0x12B390/0x12EBA0/0x12D640/0x1298B0 chain). Stand-in for it in standins.cpp left untouched.

Header/harness changes
- include/physics/partfx.h (added only): SPartVertRefEx (SPartVertRef + mesh), extern g_partVerts (0x478A48), PartBoxFit decl (0x127340, stand-in only), SPartRefitHull, PartMeshRefit decl.
- harness/physics/physics_002.drv.cpp: g_partVerts now SPartVertRefEx; CallRefit, CallSpawn helpers; g_debrisScaleA/B definitions.
- harness/physics/physics_002.standins.cpp: removed Func_129770 stand-in; added PartBoxFit (0x127340) and NormaliseLook (0x40AE0) stand-ins.
- progress.py physics_002: 13/51 (unchanged, no regression).

New matching rules / notes
- A pure out-of-line-vs-inline question: a function in a file region under `#pragma inline_depth(0)` gets CVec4::operator= / Normalise out of line; wrap functions whose game body has the movaps copies inline in `#pragma inline_depth()` ... `#pragma inline_depth(0)`.
- Functions defined in a TU but never called from the driver vanish under LTCG ("symbol not found" in tryfn): add a noinline CallXxx helper to the driver.
- For __stdcall free functions the // FUNCTION: annotation needs the mangled name (?Name@@YG...); tryfn prints "symbol not found" otherwise.

Split corrections: none.

Merge items
- CPartDyn::Func_129770 is now a real definition; the include/physics/partfx.h comment "not yet decompiled" is stale.
- SCarPartFx has no names for +0x188 (zeroed by 0x12FA40) and +0x0C (owner hi dword, m_008[1]).
- 0x40AF40 / 0x40AF50 (g_debrisScaleA/B, two CVec4 .data scales used by 0x12FA40) are extern placeholders in src/physics/physics_002.cpp; no owner definition yet.

Proposed symbols.csv rows
0x00129770,CPartDyn::Func_129770,func,thiscall ecx,low,p408_phys,part-6 pose height vs box lower corner (airborne test)
0x001314D0,PartMeshRefit,func,esi stack2 ret 8,low,p408_phys,recompute hull planes then box/hull (0x130C80/0x127340/0x127CC0/0x128180)
0x0012FA40,SpawnDebrisPiece,func,eax ecx stack11 ret 0x2C,low,p408_phys,start one debris piece in the part-effects slot
0x00127340,PartBoxFit,func,eax ecx stack1 ret 4,low,p408_phys,fits box from vertex ref (stand-in only)
0x0040AF40,g_debrisScaleA,data,,low,p408_phys,CVec4 scale (0x12FA40)
0x0040AF50,g_debrisScaleB,data,,low,p408_phys,CVec4 scale (0x12FA40)
0x00478A48,g_partVerts,data,,low,p408_phys,SPartVertRefEx {verts,mesh}; set by 0x1314D0

Context pack gaps
- Pack lists 0x1314D0/0x12FA40 as unnamed/undeclared; the real prototypes already existed (SpawnDebrisPiece in physics_001.cpp and surfaces.cpp, carphyscallees.h comments). 0x1314D0 caller passes the CPartDyn itself as the probe.
- Pack's 0x1314D0 callee 0x127340 has no stand-in and no header declaration; had to write one.
- tryfn prints the label AFTER the diff body of that function; easy to misread.

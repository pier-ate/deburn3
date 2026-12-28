Batch p466_dbg report

va | size | status | attempts | note
0x001ADD60 | 0x497 | NONMATCHING | 5 | RenderStreamDecals: real source, control flow/callees/stores match; register allocation and frame differ (game keeps stream in EBP and g_streamIndex only in a stack slot, counter EBX, type index ESI; ours EBX=index, EDI=stream, EBP=counter, frame 0x38 vs 0x44)
0x001A9C50 | 0x4A8 | NONMATCHING | 1 | CEntityMgr::Func_1A9C50 (CB3World::Construct): real source; frame 0x24 vs 0x14, zero-register homes (game uses ESI then EDI zero, counters on stack), zero-store scheduling, CreateVertexBuffer2 inlined in the game but a call in the harness

Harness status: entitymgr TU 23/34 matched (before: 23/33; the two new functions are NONMATCHING, no regression; progress.py entitymgr run).

Drafts replaced
- Mvp_RenderStreamB_1ADD60 (MVP, partial) removed; the MVP render caller now calls RenderStreamDecals((CWorldStream *)stream). The instanced scenery part used to be Mvp_DrawStreamInstances_1ADD60 in src/render/render_010.cpp (B3_MVP only, now unused): merge item, delete it (and the file-static DrawInstances/DrawTypeInBlocks helpers) when render_010.cpp is next edited. I did not touch render_010.cpp.
- The B3_MVP draft of Func_1A9C50 is now real code outside the MVP block (the #ifdef B3_MVP now starts after it, before the SEntityMgrInit/EntityMgr_LoadStep draft). Behaviour changes versus the draft: the sun-direction normalise is now CVec4::Normalise() on a CVec4& at g_environment+0x80 (the game uses the vector SSE sequence), the 0x3C878 constant is Field<float>=0.0833f (same bits 0x3DAA9931), CONV_STACK_THIS() added.
- p463 note (sun texture bound through g_rwXbStageTexture[0] where the game writes g_2dBoundTexture 0x75DB70): config/symbols.csv line 311 names 0x0075DB70 g_rwXbStageTexture [4], and every g_2dBoundTexture user is the same address, so entitymgr.cpp:~1671-1677 (Mvp_ draft near g_sunTexA, not a function I touch) is the same store at the same address; no behaviour change; at most the name differs (g_2dBoundTexture is the 2D-pass alias of stage 0). Not edited.

Files changed
- src/debug/entitymgr.cpp (RenderStreamDecals + helpers added after EntityMgr_RenderStreamLit; Func_1A9C50 made real; Mvp_RenderStreamB_1ADD60 removed; one call site renamed)
- include/debug/entitymgr.h (added: class CWorldStream fwd, void __stdcall RenderStreamDecals(CWorldStream *))
- harness/debug/entitymgr.drv.cpp (SCrashPropTable g_crashPropTable; RenderStreamDecals(ws) call in HarnessEntry; new HarnessEntry4 calling Func_1A9C50)
- harness/debug/entitymgr.setup.cpp (new: CLightVolume::Setup 0x3A740 stand-in, this=EDI vb=EAX mode=ECX rotate=BL, ret 0x14; confirmed with --dump)
- harness/debug/entitymgr.world.cpp (new: stand-ins and data for Func_1A9C50: CWorldStream::Reset, CTrafficWorld::ResetAll, CLock::TryAcquire, Func_110280, CWorldEnv::Reset, CFlowRecord::Setup, ResetAIDriver, ResetModelState, BuildEffectDome (PIN_FUNC), D3DDevice_CreateSurface2, InitFlareQuad, CCoronaFx::Construct, CHud::Construct; data g_snapBufferLock, g_fx, g_hud, g_effectVB, g_effectDrawArg, g_effectDrawArg2, g_skyDomeUpperIndices, g_skyDomeLowerIndices, g_skyDomeIndexCount, g_45D124)

New matching rules / observations
- A real-Setup callee only reads EBX/EDI/rotate: the caller is allowed to keep values in them, but RenderStreamDecals needs them for Setup arguments (BL=rotate, EDI=this) anyway; the game spills g_streamIndex to a stack slot (re-read per type: `mov edi,[esp+0x14]`) rather than keeping it in a register. Re-reading the table pointer per use (`Field<char*>(index,0x38)+i*0x70` written at every access, material as an int offset `matIdx*0x28` added to index->8 at each use) moved ours toward the game (offset-walking addressing, [index+0x38] reloads), so keep that form.
- Stand-in recipe check: for `this`=EDI with rotate=BL and mode=ECX, give a local (from a stack-param load) ~11 uses after the calls so it takes ESI; extra uses of `this`/param did not move `this` off ESI.
- The two block-draw loops of 0x1ADD60 (forward/backward by material flag 0x10) are one __forceinline helper called at 4 sites (near and far LOD, each forward/backward in the helper), as the game duplicates the loop 4 times.

Split corrections: none.

Merge items for header owners
- include/debug/entitymgr.h: added RenderStreamDecals declaration (and a repeated forward declaration of CWorldStream).
- src/render/render_010.cpp: Mvp_DrawStreamInstances_1ADD60, DrawInstances, DrawTypeInBlocks are now unused (B3_MVP only); delete.

Proposed symbols.csv rows (addresses not yet in the file)
0x00737674,g_crashPropTable,data,,medium,p466_dbg,SCrashPropTable (mats +4, loose count +0xC, type count +0x12, per-section counts/lists +0x14/+0x18); this of 0x1ACE00 SCrashPropTable::Draw
0x0045BC18,g_skyDomeUpperIndices,data,,low,p466_dbg,stored in g_effectDrawArg by 0x1A9C50 (placeholder)
0x0045C698,g_skyDomeLowerIndices,data,,low,p466_dbg,stored in g_effectDrawArg2 (0x4A1D00) by 0x1A9C50 (placeholder)
0x0045D120,g_skyDomeIndexCount,data,,low,p466_dbg,set to 0x540 by 0x1A9C50 (placeholder)
0x0045D124,g_45D124,data,,low,p466_dbg,set to 0 by 0x1A9C50 (placeholder)
0x004A1D00,g_effectDrawArg2,data,,low,p466_dbg,second index buffer pointer set by 0x1A9C50
(Rows already present in the file are not repeated: 0x1ADD60 RenderStreamDecals, 0x1A9C50 CB3World::Construct; for 0x1ADD60 the convention note is `stack ret 4`, ok.)

Context pack corrections / gaps
- tools/tryfn.py prints the instruction diff BEFORE the function's "differs" header line (one function's diff ends at its header), which is easy to misread as the following function's diff.
- The pack said the CLightVolume::Setup callee had no stand-in; it also has no stand-in for CWorldStream::Reset, CWorldEnv::Reset, CFlowRecord::Setup, CCoronaFx::Construct, CHud::Construct, InitFlareQuad (writing them was most of the Func_1A9C50 work); g_localOwnerId is already defined by the TU's included d3d.standins/physics stand-ins.
- The pack's "D3DDevice_CreateVertexBuffer2" callee list shows _XMemAllocDefault/_XMemFreeDefault inside Func_1A9C50, i.e. the library function is inlined there; the pack did not flag that the harness stand-in (a call) cannot match that region without linking the real d3d8ltcg.lib (which would also need d3d.standins.cpp's definition excluded).
- 0x1ADD60 callee "ResetBlurPassStates 0x39140" is the same address the TU's other functions call Render_End.

esc16 report: naming the D3D (0x34C2E0-0x360A54) and XGRPH (0x360A60-0x362ACC) sections from the CIL libs

Tool: tools/cilmatch.py (build + match subcommands, docstring has the recipe). Output: build/d3dnames.csv (va,symbol,confidence,evidence).
Hand-checked overrides: build/cil/d3d_overrides.csv. Doc: docs/research/xbox-platform.md 'Naming the CIL library sections'. RULES.md item 19.

Counts (function starts found: D3D 246 incl. 1 jump table, XGRPH 32):
  D3D: named 245; high 235, medium 9, low 1
  XGRPH: named 32; high 31, medium 1, low 0
  0x351FE0 is a jump table (PixelJar::GetSurfaceFormat), not a function. 0x350BD0 is a present.obj static helper (only caller SwapCopy) with no counterpart in our DLL: listed low with a placeholder name.

Priority functions (va | symbol | confidence | what game source should call):
  0x34DE60 | _D3DDevice_SetPalette@8 | high | D3DDevice_SetPalette(Stage, pPalette) -- public API, call directly
  0x34EDB0 | _D3DDevice_SetStreamSource@12 | high | D3DDevice_SetStreamSource(StreamNumber, pStreamData, Stride) -- public API
  0x34FBC0 | _D3DDevice_CreateVertexBuffer2@4 | high | D3DDevice_CreateVertexBuffer2(Length) -- reached from the d3d8.h inline D3DDevice_CreateVertexBuffer(Length,Usage,FVF,Pool,&vb) or IDirect3DDevice8_CreateVertexBuffer; src/render/render_012.cpp already calls CreateVertexBuffer2 directly
  0x34E790 | _D3DDevice_SetPixelShader@4 | high | D3DDevice_SetPixelShader(Handle) -- public API
  0x34F6D0 | _D3DDevice_SetVertexShader@4 | high | D3DDevice_SetVertexShader(Handle) -- public API
  0x34F8F0 | @D3DDevice_SetVertexShaderConstant4@8 | high | D3DDevice_SetVertexShaderConstant4(Register, pData), D3DFASTCALL (ecx,edx) -- reached via the d3d8.h inline D3DDevice_SetVertexShaderConstantFast/D3DDevice_SetVertexShaderConstant with constant Count==4 (d3d8.h:1974 passes Register+96)
  0x351770 | ?BlockOnTime@D3D@@YGXKK@Z | high | D3D::BlockOnTime(time, flag) -- internal; appears when LTCG inlines D3DDevice_SetTile (0x3D500), D3DVertexBuffer_Lock (0x3BFB0), D3DDevice_BlockOnFence or BlockUntilIdle; call those APIs
  0x3518E0 | ?MakeRequestedSpace@D3D@@YGPCKKK@Z | high | D3D::MakeRequestedSpace(min, request) -- internal push-buffer slow path; appears from any inlined push writer: D3DDevice_Begin, SetVertexData2f/4f/Color, SetRenderState_*/SetTextureState_* setters, D3DDevice_MakeSpace
  0x351490 | ?SetFence@D3D@@YGKK@Z | high | D3D::SetFence(flags) -- internal; appears from inlined D3DDevice_End() (out of line at 0x350320) or D3DDevice_InsertFence()
  0x358FB0 | ?LazySetState@D3D@@YGXXZ | high | D3D::LazySetState() -- internal; appears from inlined D3DDevice_Begin(PrimitiveType) (never out of line in the XBE; DrawSkids 0x3BA10, 0x367C0)

Corrections to existing config/symbols.csv rows (old -> new):
  0x00350EC0: D3D_VBlankHandler (sp00nznet) -> D3D::SwapFirstFlip (?SwapFirstFlip@D3D@@YGXPAVCDevice@1@@Z), score 1.03 vs 0.22, present.obj order
  0x00351B50: D3DResource_BlockUntilNotBusy -> D3D::BlockOnResource (?BlockOnResource@D3D@@YGXPAUD3DResource@@@Z); BlockUntilNotBusy is 0x34CA00
  0x00351490: D3D_KickOff (guess) -> D3D::SetFence (?SetFence@D3D@@YGKK@Z); CDevice::KickOff is 0x351A30
  0x00358FB0: D3D_SetStateUP (guess) -> D3D::LazySetState (?LazySetState@D3D@@YGXXZ); LazySetStateUP is 0x3591F0, LazySetStateVB 0x359040
  0x00352290: D3D_GetLevelInfo (guess) -> PixelJar::FindSurfaceWithinTexture
  0x0034FA80: D3D_CreateSurface (guess) -> D3D::CreateSurfaceOfTexture
  0x003568C5: D3D_FreeTileTags -> CMiniport::DestroyTile
  0x00360A7F: XGEncodeResourceHeader -> XGRAPHICS::EncodeFormat
  0x00351770: D3D_BlockOnTime -> confirmed: ?BlockOnTime@D3D@@YGXKK@Z
  0x003518E0: D3D_MakeRequestedSpace -> confirmed: ?MakeRequestedSpace@D3D@@YGPCKKK@Z

Data found on the way: D3D__pDevice = 0x35FB48 (already g_pD3DDevice), D3D__RenderState[] base = 0x35FB58 (RenderState[152]=0x35FDB8 ... checked against d3d8types.h D3DRS_* values).

New matching rules:
  - XBE library-object contiguity: each d3d8ltcg/xgraphicsltcg object's functions are contiguous in the XBE and in the same order as a forced-all /LTCG DLL link; anchors + in-order pairing name wrappers whose inlining differs (state.obj MultiSample* setters 0x355130-0x355190).
  - Internal D3D:: callees in game code = an inlined d3d8 API; write the API call (RULES 19).
  - xgraphicsltcg swizzler.obj needs libcmt.lib in the link or LINK dies with LNK1000; HLSL members need an unshipped PCH.

Table: va | size | status | attempts | note   (status = naming confidence; no matching attempted, this is a naming task)
  0x0034C2E0 | 761 | high | 1 | _D3DDevice_Clear@24
  0x0034C700 | 75 | high | 1 | ?CleanPrivateData@D3D@@YGXPAX@Z
  0x0034C750 | 170 | medium | 1 | ?DestroyResource@D3D@@YGXPAUD3DResource@@@Z
  0x0034C800 | 89 | high | 1 | ?InternalReleaseSurface@D3D@@YGXPAUD3DResource@@@Z
  0x0034C860 | 55 | high | 1 | _D3DResource_AddRef@4
  0x0034C8A0 | 77 | high | 1 | _D3DResource_Release@4
  0x0034C8F0 | 120 | high | 1 | _D3DResource_GetType@4
  0x0034C970 | 130 | high | 1 | _D3DResource_IsBusy@4
  0x0034CA00 | 12 | high | 1 | _D3DResource_BlockUntilNotBusy@4
  0x0034CA10 | 84 | high | 1 | ?GetPitch@PixelJar@D3D@@YGKPAUD3DPixelContainer@@@Z
  0x0034CA70 | 123 | high | 1 | ?GetSlice@PixelJar@D3D@@YGKPAUD3DPixelContainer@@@Z
  0x0034CAF0 | 255 | high | 1 | _D3DDevice_GetDisplayMode@4
  0x0034CBF0 | 768 | high | 1 | _D3DDevice_SetRenderTarget@8
  0x0034CEF0 | 361 | high | 1 | _D3DDevice_SetRenderTargetFast@12
  0x0034D060 | 809 | high | 1 | _D3DDevice_CopyRects@20
  0x0034D390 | 54 | high | 1 | _D3DDevice_GetRenderTarget2@0
  0x0034D3D0 | 57 | high | 1 | _D3DDevice_GetDepthStencilSurface2@0
  0x0034D410 | 280 | high | 1 | _D3DDevice_SetTransform@8
  0x0034D530 | 533 | high | 1 | _D3DDevice_SetViewport@4
  0x0034D750 | 48 | high | 1 | _D3DDevice_SetMaterial@4
  0x0034D780 | 950 | high | 1 | _D3DDevice_SetLight@8
  0x0034DB40 | 337 | high | 1 | _D3DDevice_LightEnable@8
  0x0034DCA0 | 436 | high | 1 | _D3DDevice_SetTexture@8
  0x0034DE60 | 148 | high | 1 | _D3DDevice_SetPalette@8
  0x0034DF00 | 55 | high | 1 | _D3DDevice_Release@0
  0x0034DF40 | 52 | high | 1 | _D3DDevice_BeginVisibilityTest@0
  0x0034DF80 | 96 | high | 1 | ?GetVisibilityAddress@D3D@@YGPAKK@Z
  0x0034DFE0 | 90 | high | 1 | _D3DDevice_EndVisibilityTest@4
  0x0034E040 | 93 | high | 1 | _D3DDevice_GetVisibilityTestResult@12
  0x0034E0A0 | 60 | high | 1 | _D3DDevice_GetDisplayFieldStatus@4
  0x0034E0E0 | 193 | high | 1 | ?SetTileNoWait@D3D@@YGXKPBU_D3DTILE@@@Z
  0x0034E1B0 | 745 | high | 1 | _D3DDevice_SetScissors@12
  0x0034E4A0 | 58 | high | 1 | _D3DDevice_SetFlickerFilter@4
  0x0034E4E0 | 76 | high | 1 | _D3DDevice_SetScreenSpaceOffset@8
  0x0034E530 | 576 | high | 1 | ?D3DInternals@D3D@@YAJKPAX@Z
  0x0034E770 | 29 | high | 1 | _D3DDevice_DeletePixelShader@4
  0x0034E790 | 513 | high | 1 | _D3DDevice_SetPixelShader@4
  0x0034E9A0 | 708 | high | 1 | _D3DDevice_SetPixelShaderConstant@12
  0x0034EC70 | 305 | high | 1 | ?InitializeVertexShaderFromFvf@D3D@@YGXPAUVertexShader@1@K@Z
  0x0034EDB0 | 140 | high | 1 | _D3DDevice_SetStreamSource@12
  0x0034EE40 | 163 | high | 1 | ?ShadowVertexShaderState@D3D@@YGXPAUVertexShader@1@K@Z
  0x0034EEF0 | 96 | high | 1 | ?ParseProgram@D3D@@YGPCKPCKPBKK@Z
  0x0034EF50 | 130 | high | 1 | _D3DDevice_LoadVertexShader@8
  0x0034EFE0 | 160 | high | 1 | _D3DDevice_SelectVertexShader@8
  0x0034F080 | 281 | high | 1 | _D3DDevice_SetShaderConstantMode@4
  0x0034F1A0 | 408 | high | 1 | ?ParseDeclarationStream@D3D@@YGXPAUVertexShader@1@PBKH@Z
  0x0034F340 | 247 | high | 1 | ?ParseDeclarationConstants@D3D@@YGKPBKPCK@Z
  0x0034F440 | 324 | high | 1 | _D3DDevice_CreateVertexShader@16
  0x0034F590 | 27 | high | 1 | _D3DDevice_DeleteVertexShader@4
  0x0034F5B0 | 285 | high | 1 | ?CommonSetPassthroughProgram@D3D@@YIXPAVCDevice@1@@Z
  0x0034F6D0 | 362 | high | 1 | _D3DDevice_SetVertexShader@4
  0x0034F840 | 95 | high | 1 | @D3DDevice_SetVertexShaderConstant1@8
  0x0034F8A0 | 73 | high | 1 | @D3DDevice_SetVertexShaderConstant1Fast@8
  0x0034F8F0 | 162 | high | 1 | @D3DDevice_SetVertexShaderConstant4@8
  0x0034F9A0 | 208 | high | 1 | @D3DDevice_SetVertexShaderConstantNotInlineFast@12
  0x0034FA80 | 106 | high | 1 | ?CreateSurfaceOfTexture@D3D@@YGPAUD3DSurface@@KKPAUD3DBaseTexture@@PAX@Z
  0x0034FAF0 | 142 | high | 1 | _D3DDevice_CreateSurface2@16
  0x0034FB80 | 24 | high | 1 | _D3DSurface_GetDesc@8
  0x0034FBA0 | 32 | medium | 1 | _D3DSurface_LockRect@16
  0x0034FBC0 | 75 | high | 1 | _D3DDevice_CreateVertexBuffer2@4
  0x0034FC10 | 133 | high | 1 | _D3DVertexBuffer_Lock2@8
  0x0034FCA0 | 78 | high | 1 | _D3DPalette_Lock2@8
  0x0034FCF0 | 136 | high | 1 | ?FastCopyToWC@D3D@@YGXPCKPAKK@Z
  0x0034FD80 | 418 | high | 1 | _D3DDevice_DrawVerticesUP@16
  0x0034FF30 | 200 | high | 1 | _D3DDevice_DrawVertices@12
  0x00350000 | 715 | high | 1 | _D3DDevice_DrawIndexedVertices@12
  0x003502E0 | 64 | high | 1 | _D3DDevice_SetVertexData2f@12
  0x00350320 | 74 | high | 1 | _D3DDevice_End@0
  0x00350370 | 326 | medium | 1 | ?SwapSetState@D3D@@YGXPAUSwapSavedState@1@@Z
  0x003504C0 | 208 | high | 1 | ?SwapSaveState@D3D@@YGXPAUSwapSavedState@1@@Z
  0x003505A0 | 546 | high | 1 | ?SwapRestoreState@D3D@@YGXPAUSwapSavedState@1@@Z
  0x003507D0 | 220 | high | 1 | ?SwapSaveSurfaces@D3D@@YGXPAVCDevice@1@@Z
  0x003508B0 | 159 | medium | 1 | ?SwapRestoreSurfaces@D3D@@YGXPAVCDevice@1@@Z
  0x00350950 | 634 | high | 1 | ?SwapCopyBlt@D3D@@YGXPAVCDevice@1@@Z
  0x00350BD0 | 53 | low | 1 | (static present.obj helper)
  0x00350C10 | 413 | high | 1 | ?SwapCopy@D3D@@YGXPAVCDevice@1@K@Z
  0x00350DB0 | 269 | high | 1 | ?SwapFlip@D3D@@YGXPAVCDevice@1@@Z
  0x00350EC0 | 386 | high | 1 | ?SwapFirstFlip@D3D@@YGXPAVCDevice@1@@Z
  0x00351050 | 64 | high | 1 | ?SwapFinish@D3D@@YGXPAVCDevice@1@@Z
  0x00351090 | 227 | high | 1 | _D3DDevice_Swap@4
  0x00351180 | 183 | high | 1 | ?GPUScale@D3D@@YGXPAUD3DSurface@@0M@Z
  0x00351240 | 174 | high | 1 | _D3DDevice_CreateTexture2@28
  0x003512F0 | 72 | high | 1 | _D3DTexture_GetSurfaceLevel2@8
  0x00351340 | 35 | high | 1 | _D3DTexture_LockRect@20
  0x00351370 | 75 | high | 1 | _D3DCubeTexture_GetCubeMapSurface2@12
  0x003513C0 | 38 | high | 1 | _D3DCubeTexture_LockRect@24
  0x003513F0 | 154 | high | 1 | ?InitializePushBuffer@CDevice@D3D@@QAEJXZ
  0x00351490 | 185 | high | 1 | ?SetFence@D3D@@YGKK@Z
  0x00351550 | 43 | high | 1 | ?ComputeGap@D3D@@YIKPAVCDevice@1@PAUFence@1@PCK@Z
  0x00351580 | 254 | high | 1 | ?FindFence@D3D@@YGPAUFence@1@K@Z
  0x00351680 | 122 | high | 1 | ?GpuGet@CDevice@D3D@@QAEPCKXZ
  0x00351700 | 98 | high | 1 | ?GpuGetOrNewer@D3D@@YGPCKPAVCDevice@1@H@Z
  0x00351770 | 358 | high | 1 | ?BlockOnTime@D3D@@YGXKK@Z
  0x003518E0 | 309 | high | 1 | ?MakeRequestedSpace@D3D@@YGPCKKK@Z
  0x00351A20 | 15 | high | 1 | _D3DDevice_MakeSpace@0
  0x00351A30 | 162 | high | 1 | ?KickOff@CDevice@D3D@@QAEXXZ
  0x00351AE0 | 90 | high | 1 | ?ReentrantKickOffAndWait@CDevice@D3D@@QAEXXZ
  0x00351B50 | 123 | high | 1 | ?BlockOnResource@D3D@@YGXPAUD3DResource@@@Z
  0x00351BD0 | 45 | high | 1 | ?FlushWCCache@D3D@@YGXXZ
  0x00351C00 | 30 | high | 1 | _D3DDevice_IsFencePending@4
  0x00351C20 | 82 | high | 1 | _D3DDevice_BeginPush@4
  0x00351C80 | 15 | high | 1 | _D3DDevice_EndPush@4
  0x00351C90 | 98 | high | 1 | ?DumpMatrixTransposed@D3D@@YGXPCKKPBU_D3DMATRIX@@@Z
  0x00351D00 | 163 | high | 1 | _Direct3D_CreateDevice@24
  0x00351DB0 | 9 | high | 1 | ?FloatToLong@D3D@@YGJM@Z
  0x00351DC0 | 9 | high | 1 | ?Cos@D3D@@YGMM@Z
  0x00351DD0 | 82 | high | 1 | ?Exp@D3D@@YGMM@Z
  0x00351E30 | 11 | high | 1 | ?Log@D3D@@YGMM@Z
  0x00351E40 | 12 | high | 1 | ?Log2@D3D@@YIKK@Z
  0x00351E50 | 76 | medium | 1 | ?MapToLinearD3DFORMAT@D3D@@YG?AW4_D3DFORMAT@@W42@@Z
  0x00351EF0 | 60 | high | 1 | ?CalcTilePitch@D3D@@YGKKW4_D3DFORMAT@@@Z
  0x00351F30 | 18 | medium | 1 | ?GetSurfaceFormat@PixelJar@D3D@@YGKPAUD3DPixelContainer@@0@Z
  0x00352040 | 14 | high | 1 | ?GetDepthBufferScale@PixelJar@D3D@@YGXPAUD3DPixelContainer@@PAM@Z
  0x00352090 | 339 | high | 1 | ?GetSize@PixelJar@D3D@@YGXPAUD3DPixelContainer@@KPAK1111@Z
  0x003521F0 | 159 | high | 1 | ?Get2DSurfaceDesc@PixelJar@D3D@@YGXPAUD3DPixelContainer@@IPAU_D3DSURFACE_DESC@@@Z
  0x00352290 | 564 | high | 1 | ?FindSurfaceWithinTexture@PixelJar@D3D@@YGXPAUD3DPixelContainer@@W4_D3DCUBEMAP_FACES@@IPAPAEPAK333@Z
  0x003524D0 | 133 | high | 1 | ?Lock2DSurface@PixelJar@D3D@@YGXPAUD3DPixelContainer@@W4_D3DCUBEMAP_FACES@@IPAU_D3DLOCKED_RECT@@PBUtagRECT@@K@Z
  0x00352560 | 517 | high | 1 | ?EncodeFormat@PixelJar@D3D@@YGKKKKKW4_D3DFORMAT@@KHHPAK1@Z
  0x00352770 | 89 | high | 1 | ?JBInvSqrt@D3D@@YGMM@Z
  0x003527D0 | 60 | medium | 1 | ?NormalizeVector3@D3D@@YGXPAU_D3DVECTOR@@@Z
  0x00352810 | 87 | high | 1 | ?XformBy4x3@D3D@@YGXPAU_D3DVECTOR@@PBU2@MPBU_D3DMATRIX@@@Z
  0x00352870 | 250 | high | 1 | ?MatrixProduct4x4@D3D@@YGXPAU_D3DMATRIX@@PBU2@1@Z
  0x00352970 | 1322 | high | 1 | ?Inverse4x4@D3D@@YGHPAU_D3DMATRIX@@PBU2@H@Z
  0x00352EA0 | 190 | high | 1 | ?Explut@D3D@@YGXMPAM0@Z
  0x00352F60 | 245 | high | 1 | ?InitializeKelvin@D3D@@YGXXZ
  0x00353060 | 273 | high | 1 | ?InitializeHardware@D3D@@YGXXZ
  0x00353180 | 474 | high | 1 | ?InitializeD3dState@D3D@@YGXXZ
  0x00353360 | 3128 | high | 1 | ?Init@CDevice@D3D@@QAEJPAU_D3DPRESENT_PARAMETERS_@@@Z
  0x00353FB0 | 481 | high | 1 | ?UnInit@CDevice@D3D@@QAEXXZ
  0x003541A0 | 519 | high | 1 | ?FreeFrameBuffers@CDevice@D3D@@QAEXXZ
  0x003543B0 | 1476 | high | 1 | ?InitializeFrameBuffers@CDevice@D3D@@QAEJPAU_D3DPRESENT_PARAMETERS_@@@Z
  0x00354980 | 64 | high | 1 | _D3DDevice_SetRenderState_EdgeAntiAlias@4
  0x003549C0 | 64 | high | 1 | _D3DDevice_SetRenderState_ShadowFunc@4
  0x00354A00 | 96 | high | 1 | _D3DDevice_SetRenderState_FogColor@4
  0x00354A60 | 128 | high | 1 | _D3DDevice_SetRenderState_CullMode@4
  0x00354AE0 | 80 | high | 1 | _D3DDevice_SetRenderState_FrontFace@4
  0x00354B30 | 66 | high | 1 | _D3DDevice_SetRenderState_NormalizeNormals@4
  0x00354B80 | 156 | high | 1 | _D3DDevice_SetRenderState_ZEnable@4
  0x00354C20 | 161 | high | 1 | _D3DDevice_SetRenderState_StencilEnable@4
  0x00354CD0 | 120 | high | 1 | _D3DDevice_SetRenderState_StencilFail@4
  0x00354D50 | 89 | high | 1 | _D3DDevice_SetRenderState_TextureFactor@4
  0x00354DB0 | 110 | high | 1 | _D3DDevice_SetRenderState_LineWidth@4
  0x00354E20 | 128 | high | 1 | _D3DDevice_SetRenderState_Dxt1NoiseEnable@4
  0x00354EA0 | 51 | high | 1 | _D3DDevice_SetRenderState_YuvEnable@4
  0x00354EE0 | 112 | high | 1 | _D3DDevice_SetRenderState_OcclusionCullEnable@4
  0x00354F50 | 112 | high | 1 | _D3DDevice_SetRenderState_StencilCullEnable@4
  0x00354FC0 | 32 | high | 1 | _D3DDevice_SetRenderState_RopZCmpAlwaysRead@4
  0x00354FE0 | 32 | high | 1 | _D3DDevice_SetRenderState_RopZRead@4
  0x00355000 | 32 | high | 1 | _D3DDevice_SetRenderState_DoNotCullUncompressed@4
  0x00355020 | 176 | high | 1 | _D3DDevice_SetRenderState_ZBias@4
  0x003550D0 | 48 | high | 1 | _D3DDevice_SetRenderState_MultiSampleMode@4
  0x00355100 | 48 | high | 1 | _D3DDevice_SetRenderState_MultiSampleRenderTargetMode@4
  0x00355130 | 64 | high | 1 | _D3DDevice_SetRenderState_MultiSampleAntiAlias@4
  0x00355170 | 32 | high | 1 | _D3DDevice_SetRenderState_MultiSampleMask@4
  0x00355190 | 32 | high | 1 | _D3DDevice_SetRenderState_SampleAlpha@4
  0x003551B0 | 96 | high | 1 | _D3DDevice_SetRenderState_LogicOp@4
  0x00355210 | 80 | high | 1 | _D3DDevice_SetRenderState_FillMode@4
  0x00355260 | 32 | high | 1 | _D3DDevice_SetRenderState_BackFillMode@4
  0x00355280 | 96 | high | 1 | _D3DDevice_SetRenderState_TwoSidedLighting@4
  0x003552E0 | 80 | high | 1 | _D3DDevice_SetRenderState_VertexBlend@4
  0x00355330 | 34 | high | 1 | _D3DDevice_SetRenderState_PSTextureModes@4
  0x00355360 | 39 | high | 1 | @D3DDevice_SetRenderState_Simple@8
  0x00355390 | 93 | high | 1 | _D3DDevice_SetRenderStateNotInline@8
  0x003553F0 | 270 | high | 1 | _D3DDevice_SetTextureState_TexCoordIndex@8
  0x00355500 | 108 | high | 1 | _D3DDevice_SetTextureState_BumpEnv@12
  0x00355570 | 70 | high | 1 | _D3DDevice_SetTextureState_BorderColor@8
  0x003555C0 | 66 | high | 1 | _D3DDevice_SetTextureState_ColorKeyColor@8
  0x00355610 | 236 | high | 1 | _D3DDevice_SetTextureStageStateNotInline@12
  0x00355700 | 104 | high | 1 | ?CommonSetTextureBumpEnv@D3D@@YIPCKPAVCDevice@1@PCK@Z
  0x00355770 | 290 | high | 1 | _D3DDevice_GetViewportOffsetAndScale@8
  0x003558A0 | 511 | high | 1 | ?CommonSetViewport@D3D@@YIPCKPAVCDevice@1@PCK@Z
  0x00355AA0 | 93 | high | 1 | ?CommonSetControl0@D3D@@YIPCKPAVCDevice@1@PCK@Z
  0x00355B00 | 74 | high | 1 | ?CommonSetAntiAliasingControl@D3D@@YIXPAVCDevice@1@@Z
  0x00355B50 | 215 | high | 1 | ?CommonSetDebugRegisters@D3D@@YIXXZ
  0x00355C30 | 795 | high | 1 | ?CommonSetMultiSampleModeAndScale@D3D@@YIXPAVCDevice@1@PBU_D3DVIEWPORT8@@@Z
  0x00355F50 | 320 | high | 1 | ?UpdateProjectionViewportTransform@D3D@@YGXXZ
  0x00356090 | 352 | high | 1 | ?InitHardware@CMiniport@D3D@@QAEHXZ
  0x003561F0 | 43 | high | 1 | ?MapRegisters@CMiniport@D3D@@AAEHXZ
  0x0035621B | 67 | high | 1 | ?GetGeneralInfo@CMiniport@D3D@@AAEHXZ
  0x0035625E | 129 | high | 1 | ?InitEngines@CMiniport@D3D@@AAEHXZ
  0x003562DF | 159 | high | 1 | ?LoadEngines@CMiniport@D3D@@AAEHXZ
  0x0035637E | 58 | high | 1 | ?InitGammaRamp@CMiniport@D3D@@AAEXK@Z
  0x003563B8 | 71 | medium | 1 | ?GetAddressInfo@CMiniport@D3D@@AAEXPAXPAPAXPAKH@Z
  0x003563FF | 201 | high | 1 | ?CreateCtxDmaObject@CMiniport@D3D@@QAEHKKPAXKPAUOBJECTINFO@12@@Z
  0x003564C8 | 94 | high | 1 | ?InitDMAChannel@CMiniport@D3D@@QAEHKPAUOBJECTINFO@12@0KPAPAX@Z
  0x00356526 | 436 | high | 1 | ?ShutdownEngines@CMiniport@D3D@@QAEXXZ
  0x003566DA | 491 | high | 1 | ?CreateTile@CMiniport@D3D@@QAEHKKKKKKK@Z
  0x003568C5 | 189 | high | 1 | ?DestroyTile@CMiniport@D3D@@QAEHKK@Z
  0x00356982 | 102 | high | 1 | ?TilingUpdateIdle@CMiniport@D3D@@QAEXPAK@Z
  0x003569E8 | 206 | high | 1 | ?SetTimerAlarm@CMiniport@D3D@@AAEX_KH@Z
  0x00356AC0 | 3 | high | 1 | ?GetTime@CMiniport@D3D@@QAEKXZ
  0x00356AD0 | 279 | high | 1 | ?Isr@CMiniport@D3D@@SGEPAU_KINTERRUPT@@PAX@Z
  0x00356BF0 | 203 | high | 1 | ?Dpc@CMiniport@D3D@@SGXPAU_KDPC@@PAX11@Z
  0x00356CD0 | 194 | high | 1 | ?ServiceQueuedFlips@CMiniport@D3D@@AAEKXZ
  0x00356DA0 | 266 | high | 1 | ?VBlank@CMiniport@D3D@@AAEKXZ
  0x00356EB0 | 322 | high | 1 | ?ServiceTimerInterrupt@CMiniport@D3D@@AAEKXZ
  0x00357000 | 179 | high | 1 | ?ServiceGrInterrupt@CMiniport@D3D@@AAEKXZ
  0x003570C0 | 299 | high | 1 | ?ServiceFifoInterrupt@CMiniport@D3D@@AAEKXZ
  0x00357250 | 482 | high | 1 | ?SoftwareMethod@CMiniport@D3D@@AAEXK@Z
  0x003574A0 | 112 | high | 1 | ?ShutdownNotification@CMiniport@D3D@@SGXPAU_HAL_SHUTDOWN_REGISTRATION@@@Z
  0x00357510 | 11 | high | 1 | ?ReportHardwareError@D3D@@YGXKKKK@Z
  0x00357558 | 126 | high | 1 | ?DacProgramVideoStart@CMiniport@D3D@@QAEXK@Z
  0x003575D6 | 83 | high | 1 | ?DacProgramGammaRamp@CMiniport@D3D@@QAEXPAU_D3DGAMMARAMP@@@Z
  0x00357629 | 31 | high | 1 | ?GetDisplayCapabilities@CMiniport@D3D@@SGKXZ
  0x00357648 | 121 | high | 1 | ?GetTableForCurrentAvInfo@D3D@@YGPBUDISPLAYMODE@1@XZ
  0x003576C1 | 611 | high | 1 | ?SetVideoMode@CMiniport@D3D@@QAEJKKKKW4_D3DFORMAT@@KK@Z
  0x00357930 | 350 | high | 1 | ?LazySetPointParams@D3D@@YGXPAVCDevice@1@@Z
  0x00357A90 | 893 | high | 1 | ?LazySetShaderStageProgram@D3D@@YGXPAVCDevice@1@@Z
  0x00357E10 | 494 | high | 1 | ?LazySetTextureState@D3D@@YGXPAVCDevice@1@K@Z
  0x00358010 | 482 | high | 1 | ?LazySetSpecFogCombiner@D3D@@YGXPAVCDevice@1@@Z
  0x00358200 | 616 | high | 1 | ?LazySetTextureTransform@D3D@@YGXPAVCDevice@1@@Z
  0x003585D0 | 152 | high | 1 | ?GetColorMaterial@D3D@@YGKXZ
  0x00358670 | 238 | high | 1 | ?SetLightColors@D3D@@YGPCKPCKPBULight@1@KK@Z
  0x00358760 | 424 | high | 1 | ?SetSceneAmbientAndMaterialEmission@D3D@@YGPCKPCKK@Z
  0x00358910 | 286 | high | 1 | ?SetSpecularParameters@D3D@@YGPCKPCK@Z
  0x00358A30 | 865 | high | 1 | ?LazySetLights@D3D@@YGXPAVCDevice@1@K@Z
  0x00358DA0 | 510 | high | 1 | ?LazySetTransform@D3D@@YGXPAVCDevice@1@K@Z
  0x00358FB0 | 130 | high | 1 | ?LazySetState@D3D@@YGXXZ
  0x00359040 | 417 | high | 1 | ?LazySetStateVB@CDevice@D3D@@QAEXK@Z
  0x003591F0 | 325 | high | 1 | ?LazySetStateUP@CDevice@D3D@@QAEXXZ
  0x00359340 | 65 | high | 1 | ?InitSurfaceHeader@D3D@@YGXIIW4_D3DFORMAT@@PAUD3DSurface@@II@Z
  0x00359390 | 922 | high | 1 | ?HandleMovieFrameIdle@D3D@@YGXXZ
  0x00359740 | 140 | high | 1 | ?HandleShaderSnapshotPreSwap@D3D@@YGXXZ
  0x003597F0 | 1376 | high | 1 | ?HandleShaderSnapshotOpcode@D3D@@YGXXZ
  0x00359D93 | 355 | high | 1 | ?HalMcControlInit@CMiniport@D3D@@AAEXXZ
  0x00359EF6 | 256 | high | 1 | ?HalFbControlInit@CMiniport@D3D@@AAEXXZ
  0x00359FF6 | 207 | high | 1 | ?HalDacControlInit@CMiniport@D3D@@AAEXXZ
  0x0035A0C5 | 54 | high | 1 | ?HalVideoControlInit@CMiniport@D3D@@AAEXXZ
  0x0035A0FB | 48 | high | 1 | ?HalGrControlInit@CMiniport@D3D@@AAEXXZ
  0x0035A12B | 113 | high | 1 | ?HalFifoControlInit@CMiniport@D3D@@AAEXXZ
  0x0035A19C | 636 | high | 1 | ?HalGrControlLoad@CMiniport@D3D@@AAEXXZ
  0x0035A418 | 63 | high | 1 | ?HalGrIdle@CMiniport@D3D@@AAEXXZ
  0x0035A457 | 289 | high | 1 | ?HalGrLoadChannelContext@CMiniport@D3D@@AAEXK@Z
  0x0035A578 | 57 | high | 1 | ?HalGrUnloadChannelContext@CMiniport@D3D@@AAEXK@Z
  0x0035A5B1 | 133 | high | 1 | ?HalFifoControlLoad@CMiniport@D3D@@AAEXXZ
  0x0035A636 | 504 | high | 1 | ?HalFifoContextSwitch@CMiniport@D3D@@AAEXK@Z
  0x0035A82E | 410 | high | 1 | ?HalFifoAllocDMA@CMiniport@D3D@@AAEXKKKPAUOBJECTINFO@12@@Z
  0x0035A9C8 | 2527 | high | 1 | ?HalGrInit3d@CMiniport@D3D@@AAEXXZ
  0x0035B3B0 | 145 | high | 1 | ?FixupPushBuffer@D3D@@YGXPAUPushBufferFixup@1@@Z
  0x0035B450 | 51 | high | 1 | ?DBGPRINT@D3D@@YAXPADZZ
  0x0035B490 | 128 | high | 1 | ?CombinerInput@D3D@@YGKKKK@Z
  0x0035B530 | 181 | high | 1 | ?LazySetCombiners@D3D@@YGKPAVCDevice@1@K@Z
  0x0035BB00 | 8 | high | 1 | _Direct3DCreate8@4
  0x0035BB10 | 183 | high | 1 | _Direct3D_GetAdapterModeCount@4
  0x0035BBD0 | 403 | medium | 1 | _Direct3D_EnumAdapterModes@12
  0x00360A60 | 21 | high | 1 | ?IsCompressedD3DFORMAT@XGRAPHICS@@YG_NK@Z
  0x00360A75 | 10 | high | 1 | ?Log2@XGRAPHICS@@YIKK@Z
  0x00360A7F | 427 | high | 1 | ?EncodeFormat@XGRAPHICS@@YGKKKKKW4_D3DFORMAT@@K_N1PAK2@Z
  0x00360C2A | 73 | high | 1 | ?EncodeTexture@XGRAPHICS@@YGKKKKKKW4_D3DFORMAT@@K_N1KPAUD3DBaseTexture@@@Z
  0x00360C73 | 42 | high | 1 | _XGSetTextureHeader@36
  0x00360C9D | 33 | high | 1 | _XGSetPaletteHeader@12
  0x00360CBE | 29 | high | 1 | ??0Swizzler@@QAE@XZ
  0x00360CDB | 97 | high | 1 | ?Init@Swizzler@@QAEXKKK@Z
  0x00360D3C | 41 | high | 1 | ?SwizzleU@Swizzler@@QAEKK@Z
  0x00360D65 | 41 | high | 1 | ?SwizzleV@Swizzler@@QAEKK@Z
  0x00360D8E | 112 | high | 1 | ?GetMasks2@XGRAPHICS@@YGXHHPAK0@Z
  0x00360DFE | 28 | high | 1 | ?swiz2d_8bit@XGRAPHICS@@YGXPBXPAXHH@Z
  0x00360EFE | 28 | high | 1 | ?swiz2d_16bit@XGRAPHICS@@YGXPBXPAXHH@Z
  0x00360FFC | 28 | high | 1 | ?swiz2d_32bit@XGRAPHICS@@YGXPBXPAXHH@Z
  0x003610F5 | 28 | high | 1 | ?unswiz2d_8bit@XGRAPHICS@@YGXPBXPAXHH@Z
  0x003611D8 | 28 | high | 1 | ?unswiz2d_16bit@XGRAPHICS@@YGXPBXPAXHH@Z
  0x003612EA | 28 | high | 1 | ?unswiz2d_32bit@XGRAPHICS@@YGXPBXPAXHH@Z
  0x003613E0 | 34 | medium | 1 | _XGBytesPerPixelFromFormat@4
  0x00361454 | 1660 | high | 1 | _XGSwizzleRect@32
  0x00361BB4 | 1804 | high | 1 | _XGUnswizzleRect@32
  0x003622DA | 123 | high | 1 | ?Swizzle1x1Column@?$XGInternalSwizzler@K@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x00362355 | 123 | high | 1 | ?Unswizzle1x1Column@?$XGInternalSwizzler@K@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x003623D0 | 206 | high | 1 | ?Swizzle2x1@?$XGInternalSwizzler@K@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x0036249E | 206 | high | 1 | ?Unswizzle2x1@?$XGInternalSwizzler@K@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x0036256C | 125 | high | 1 | ?Swizzle1x1Column@?$XGInternalSwizzler@G@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x003625E9 | 125 | high | 1 | ?Unswizzle1x1Column@?$XGInternalSwizzler@G@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x00362666 | 198 | high | 1 | ?Swizzle2x1@?$XGInternalSwizzler@G@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x0036272C | 198 | high | 1 | ?Unswizzle2x1@?$XGInternalSwizzler@G@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x003627F2 | 117 | high | 1 | ?Swizzle1x1Column@?$XGInternalSwizzler@E@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x00362867 | 117 | high | 1 | ?Unswizzle1x1Column@?$XGInternalSwizzler@E@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x003628DC | 214 | high | 1 | ?Swizzle2x1@?$XGInternalSwizzler@_J@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
  0x003629B2 | 214 | high | 1 | ?Unswizzle2x1@?$XGInternalSwizzler@_J@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z

Proposed config/symbols.csv rows (addresses not already in the file). The convention column comes from the symbol's decoration
(stdcall ret = arg bytes in decimal). LTCG can still have rewritten the real convention (e.g. 0x34E0E0 SetTileNoWait takes eax/ecx): check with convprobe before relying on it.
0x0034C2E0,D3DDevice_Clear,func,stdcall ret 24,likely,cilmatch esc16,_D3DDevice_Clear@24
0x0034C700,D3D::CleanPrivateData,func,,likely,cilmatch esc16,?CleanPrivateData@D3D@@YGXPAX@Z
0x0034C800,D3D::InternalReleaseSurface,func,,likely,cilmatch esc16,?InternalReleaseSurface@D3D@@YGXPAUD3DResource@@@Z
0x0034C8F0,D3DResource_GetType,func,stdcall ret 4,likely,cilmatch esc16,_D3DResource_GetType@4
0x0034CA00,D3DResource_BlockUntilNotBusy,func,stdcall ret 4,likely,cilmatch esc16,_D3DResource_BlockUntilNotBusy@4
0x0034CA10,D3D::PixelJar::GetPitch,func,,likely,cilmatch esc16,?GetPitch@PixelJar@D3D@@YGKPAUD3DPixelContainer@@@Z
0x0034CA70,D3D::PixelJar::GetSlice,func,,likely,cilmatch esc16,?GetSlice@PixelJar@D3D@@YGKPAUD3DPixelContainer@@@Z
0x0034CAF0,D3DDevice_GetDisplayMode,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_GetDisplayMode@4
0x0034CBF0,D3DDevice_SetRenderTarget,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SetRenderTarget@8
0x0034CEF0,D3DDevice_SetRenderTargetFast,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_SetRenderTargetFast@12
0x0034D060,D3DDevice_CopyRects,func,stdcall ret 20,likely,cilmatch esc16,_D3DDevice_CopyRects@20
0x0034D390,D3DDevice_GetRenderTarget2,func,stdcall ret 0,likely,cilmatch esc16,_D3DDevice_GetRenderTarget2@0
0x0034D3D0,D3DDevice_GetDepthStencilSurface2,func,stdcall ret 0,likely,cilmatch esc16,_D3DDevice_GetDepthStencilSurface2@0
0x0034D530,D3DDevice_SetViewport,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetViewport@4
0x0034D750,D3DDevice_SetMaterial,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetMaterial@4
0x0034D780,D3DDevice_SetLight,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SetLight@8
0x0034DB40,D3DDevice_LightEnable,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_LightEnable@8
0x0034DCA0,D3DDevice_SetTexture,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SetTexture@8
0x0034DE60,D3DDevice_SetPalette,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SetPalette@8
0x0034DF00,D3DDevice_Release,func,stdcall ret 0,likely,cilmatch esc16,_D3DDevice_Release@0
0x0034DF40,D3DDevice_BeginVisibilityTest,func,stdcall ret 0,likely,cilmatch esc16,_D3DDevice_BeginVisibilityTest@0
0x0034DF80,D3D::GetVisibilityAddress,func,,likely,cilmatch esc16,?GetVisibilityAddress@D3D@@YGPAKK@Z
0x0034DFE0,D3DDevice_EndVisibilityTest,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_EndVisibilityTest@4
0x0034E040,D3DDevice_GetVisibilityTestResult,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_GetVisibilityTestResult@12
0x0034E0A0,D3DDevice_GetDisplayFieldStatus,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_GetDisplayFieldStatus@4
0x0034E1B0,D3DDevice_SetScissors,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_SetScissors@12
0x0034E4A0,D3DDevice_SetFlickerFilter,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetFlickerFilter@4
0x0034E4E0,D3DDevice_SetScreenSpaceOffset,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SetScreenSpaceOffset@8
0x0034E530,D3D::D3DInternals,func,,likely,cilmatch esc16,?D3DInternals@D3D@@YAJKPAX@Z
0x0034E770,D3DDevice_DeletePixelShader,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_DeletePixelShader@4
0x0034E790,D3DDevice_SetPixelShader,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetPixelShader@4
0x0034E9A0,D3DDevice_SetPixelShaderConstant,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_SetPixelShaderConstant@12
0x0034EC70,D3D::InitializeVertexShaderFromFvf,func,,likely,cilmatch esc16,?InitializeVertexShaderFromFvf@D3D@@YGXPAUVertexShader@1@K@Z
0x0034EDB0,D3DDevice_SetStreamSource,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_SetStreamSource@12
0x0034EE40,D3D::ShadowVertexShaderState,func,,likely,cilmatch esc16,?ShadowVertexShaderState@D3D@@YGXPAUVertexShader@1@K@Z
0x0034EEF0,D3D::ParseProgram,func,,likely,cilmatch esc16,?ParseProgram@D3D@@YGPCKPCKPBKK@Z
0x0034EF50,D3DDevice_LoadVertexShader,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_LoadVertexShader@8
0x0034EFE0,D3DDevice_SelectVertexShader,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SelectVertexShader@8
0x0034F080,D3DDevice_SetShaderConstantMode,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetShaderConstantMode@4
0x0034F1A0,D3D::ParseDeclarationStream,func,,likely,cilmatch esc16,?ParseDeclarationStream@D3D@@YGXPAUVertexShader@1@PBKH@Z
0x0034F340,D3D::ParseDeclarationConstants,func,,likely,cilmatch esc16,?ParseDeclarationConstants@D3D@@YGKPBKPCK@Z
0x0034F440,D3DDevice_CreateVertexShader,func,stdcall ret 16,likely,cilmatch esc16,_D3DDevice_CreateVertexShader@16
0x0034F590,D3DDevice_DeleteVertexShader,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_DeleteVertexShader@4
0x0034F5B0,D3D::CommonSetPassthroughProgram,func,,likely,cilmatch esc16,?CommonSetPassthroughProgram@D3D@@YIXPAVCDevice@1@@Z
0x0034F6D0,D3DDevice_SetVertexShader,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetVertexShader@4
0x0034F840,D3DDevice_SetVertexShaderConstant1,func,fastcall,likely,cilmatch esc16,@D3DDevice_SetVertexShaderConstant1@8
0x0034F8A0,D3DDevice_SetVertexShaderConstant1Fast,func,fastcall,likely,cilmatch esc16,@D3DDevice_SetVertexShaderConstant1Fast@8
0x0034F8F0,D3DDevice_SetVertexShaderConstant4,func,fastcall,likely,cilmatch esc16,@D3DDevice_SetVertexShaderConstant4@8
0x0034FAF0,D3DDevice_CreateSurface2,func,stdcall ret 16,likely,cilmatch esc16,_D3DDevice_CreateSurface2@16
0x0034FB80,D3DSurface_GetDesc,func,stdcall ret 8,likely,cilmatch esc16,_D3DSurface_GetDesc@8
0x0034FBA0,D3DSurface_LockRect,func,stdcall ret 16,guess,cilmatch esc16,_D3DSurface_LockRect@16
0x0034FBC0,D3DDevice_CreateVertexBuffer2,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_CreateVertexBuffer2@4
0x0034FC10,D3DVertexBuffer_Lock2,func,stdcall ret 8,likely,cilmatch esc16,_D3DVertexBuffer_Lock2@8
0x0034FCA0,D3DPalette_Lock2,func,stdcall ret 8,likely,cilmatch esc16,_D3DPalette_Lock2@8
0x0034FCF0,D3D::FastCopyToWC,func,,likely,cilmatch esc16,?FastCopyToWC@D3D@@YGXPCKPAKK@Z
0x0034FD80,D3DDevice_DrawVerticesUP,func,stdcall ret 16,likely,cilmatch esc16,_D3DDevice_DrawVerticesUP@16
0x0034FF30,D3DDevice_DrawVertices,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_DrawVertices@12
0x00350000,D3DDevice_DrawIndexedVertices,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_DrawIndexedVertices@12
0x003502E0,D3DDevice_SetVertexData2f,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_SetVertexData2f@12
0x00350320,D3DDevice_End,func,stdcall ret 0,likely,cilmatch esc16,_D3DDevice_End@0
0x00350370,D3D::SwapSetState,func,,guess,cilmatch esc16,?SwapSetState@D3D@@YGXPAUSwapSavedState@1@@Z
0x003504C0,D3D::SwapSaveState,func,,likely,cilmatch esc16,?SwapSaveState@D3D@@YGXPAUSwapSavedState@1@@Z
0x003505A0,D3D::SwapRestoreState,func,,likely,cilmatch esc16,?SwapRestoreState@D3D@@YGXPAUSwapSavedState@1@@Z
0x003507D0,D3D::SwapSaveSurfaces,func,,likely,cilmatch esc16,?SwapSaveSurfaces@D3D@@YGXPAVCDevice@1@@Z
0x003508B0,D3D::SwapRestoreSurfaces,func,,guess,cilmatch esc16,?SwapRestoreSurfaces@D3D@@YGXPAVCDevice@1@@Z
0x00350950,D3D::SwapCopyBlt,func,,likely,cilmatch esc16,?SwapCopyBlt@D3D@@YGXPAVCDevice@1@@Z
0x00350C10,D3D::SwapCopy,func,,likely,cilmatch esc16,?SwapCopy@D3D@@YGXPAVCDevice@1@K@Z
0x00350DB0,D3D::SwapFlip,func,,likely,cilmatch esc16,?SwapFlip@D3D@@YGXPAVCDevice@1@@Z
0x00351050,D3D::SwapFinish,func,,likely,cilmatch esc16,?SwapFinish@D3D@@YGXPAVCDevice@1@@Z
0x00351090,D3DDevice_Swap,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_Swap@4
0x00351180,D3D::GPUScale,func,,likely,cilmatch esc16,?GPUScale@D3D@@YGXPAUD3DSurface@@0M@Z
0x00351240,D3DDevice_CreateTexture2,func,stdcall ret 28,likely,cilmatch esc16,_D3DDevice_CreateTexture2@28
0x003512F0,D3DTexture_GetSurfaceLevel2,func,stdcall ret 8,likely,cilmatch esc16,_D3DTexture_GetSurfaceLevel2@8
0x00351340,D3DTexture_LockRect,func,stdcall ret 20,likely,cilmatch esc16,_D3DTexture_LockRect@20
0x00351370,D3DCubeTexture_GetCubeMapSurface2,func,stdcall ret 12,likely,cilmatch esc16,_D3DCubeTexture_GetCubeMapSurface2@12
0x003513C0,D3DCubeTexture_LockRect,func,stdcall ret 24,likely,cilmatch esc16,_D3DCubeTexture_LockRect@24
0x003513F0,D3D::CDevice::InitializePushBuffer,func,,likely,cilmatch esc16,?InitializePushBuffer@CDevice@D3D@@QAEJXZ
0x00351550,D3D::ComputeGap,func,,likely,cilmatch esc16,?ComputeGap@D3D@@YIKPAVCDevice@1@PAUFence@1@PCK@Z
0x00351580,D3D::FindFence,func,,likely,cilmatch esc16,?FindFence@D3D@@YGPAUFence@1@K@Z
0x00351680,D3D::CDevice::GpuGet,func,,likely,cilmatch esc16,?GpuGet@CDevice@D3D@@QAEPCKXZ
0x00351700,D3D::GpuGetOrNewer,func,,likely,cilmatch esc16,?GpuGetOrNewer@D3D@@YGPCKPAVCDevice@1@H@Z
0x00351A20,D3DDevice_MakeSpace,func,stdcall ret 0,likely,cilmatch esc16,_D3DDevice_MakeSpace@0
0x00351A30,D3D::CDevice::KickOff,func,,likely,cilmatch esc16,?KickOff@CDevice@D3D@@QAEXXZ
0x00351AE0,D3D::CDevice::ReentrantKickOffAndWait,func,,likely,cilmatch esc16,?ReentrantKickOffAndWait@CDevice@D3D@@QAEXXZ
0x00351BD0,D3D::FlushWCCache,func,,likely,cilmatch esc16,?FlushWCCache@D3D@@YGXXZ
0x00351C00,D3DDevice_IsFencePending,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_IsFencePending@4
0x00351C20,D3DDevice_BeginPush,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_BeginPush@4
0x00351C80,D3DDevice_EndPush,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_EndPush@4
0x00351C90,D3D::DumpMatrixTransposed,func,,likely,cilmatch esc16,?DumpMatrixTransposed@D3D@@YGXPCKKPBU_D3DMATRIX@@@Z
0x00351D00,Direct3D_CreateDevice,func,stdcall ret 24,likely,cilmatch esc16,_Direct3D_CreateDevice@24
0x00351DB0,D3D::FloatToLong,func,,likely,cilmatch esc16,?FloatToLong@D3D@@YGJM@Z
0x00351DC0,D3D::Cos,func,,likely,cilmatch esc16,?Cos@D3D@@YGMM@Z
0x00351DD0,D3D::Exp,func,,likely,cilmatch esc16,?Exp@D3D@@YGMM@Z
0x00351E30,D3D::Log,func,,likely,cilmatch esc16,?Log@D3D@@YGMM@Z
0x00351E40,D3D::Log2,func,,likely,cilmatch esc16,?Log2@D3D@@YIKK@Z
0x00351E50,D3D::MapToLinearD3DFORMAT,func,,guess,cilmatch esc16,?MapToLinearD3DFORMAT@D3D@@YG?AW4_D3DFORMAT@@W42@@Z
0x00351EF0,D3D::CalcTilePitch,func,,likely,cilmatch esc16,?CalcTilePitch@D3D@@YGKKW4_D3DFORMAT@@@Z
0x00351F30,D3D::PixelJar::GetSurfaceFormat,func,,guess,cilmatch esc16,?GetSurfaceFormat@PixelJar@D3D@@YGKPAUD3DPixelContainer@@0@Z
0x00352040,D3D::PixelJar::GetDepthBufferScale,func,,likely,cilmatch esc16,?GetDepthBufferScale@PixelJar@D3D@@YGXPAUD3DPixelContainer@@PAM@Z
0x00352090,D3D::PixelJar::GetSize,func,,likely,cilmatch esc16,?GetSize@PixelJar@D3D@@YGXPAUD3DPixelContainer@@KPAK1111@Z
0x003521F0,D3D::PixelJar::Get2DSurfaceDesc,func,,likely,cilmatch esc16,?Get2DSurfaceDesc@PixelJar@D3D@@YGXPAUD3DPixelContainer@@IPAU_D3DSURFACE_DESC@@@Z
0x003524D0,D3D::PixelJar::Lock2DSurface,func,,likely,cilmatch esc16,?Lock2DSurface@PixelJar@D3D@@YGXPAUD3DPixelContainer@@W4_D3DCUBEMAP_FACES@@IPAU_D3DLOCKED_RECT@@PBUtagRECT@@K@Z
0x00352560,D3D::PixelJar::EncodeFormat,func,,likely,cilmatch esc16,?EncodeFormat@PixelJar@D3D@@YGKKKKKW4_D3DFORMAT@@KHHPAK1@Z
0x00352770,D3D::JBInvSqrt,func,,likely,cilmatch esc16,?JBInvSqrt@D3D@@YGMM@Z
0x003527D0,D3D::NormalizeVector3,func,,guess,cilmatch esc16,?NormalizeVector3@D3D@@YGXPAU_D3DVECTOR@@@Z
0x00352810,D3D::XformBy4x3,func,,likely,cilmatch esc16,?XformBy4x3@D3D@@YGXPAU_D3DVECTOR@@PBU2@MPBU_D3DMATRIX@@@Z
0x00352870,D3D::MatrixProduct4x4,func,,likely,cilmatch esc16,?MatrixProduct4x4@D3D@@YGXPAU_D3DMATRIX@@PBU2@1@Z
0x00352970,D3D::Inverse4x4,func,,likely,cilmatch esc16,?Inverse4x4@D3D@@YGHPAU_D3DMATRIX@@PBU2@H@Z
0x00352EA0,D3D::Explut,func,,likely,cilmatch esc16,?Explut@D3D@@YGXMPAM0@Z
0x00352F60,D3D::InitializeKelvin,func,,likely,cilmatch esc16,?InitializeKelvin@D3D@@YGXXZ
0x00353060,D3D::InitializeHardware,func,,likely,cilmatch esc16,?InitializeHardware@D3D@@YGXXZ
0x00353180,D3D::InitializeD3dState,func,,likely,cilmatch esc16,?InitializeD3dState@D3D@@YGXXZ
0x00353360,D3D::CDevice::Init,func,,likely,cilmatch esc16,?Init@CDevice@D3D@@QAEJPAU_D3DPRESENT_PARAMETERS_@@@Z
0x00353FB0,D3D::CDevice::UnInit,func,,likely,cilmatch esc16,?UnInit@CDevice@D3D@@QAEXXZ
0x003541A0,D3D::CDevice::FreeFrameBuffers,func,,likely,cilmatch esc16,?FreeFrameBuffers@CDevice@D3D@@QAEXXZ
0x003543B0,D3D::CDevice::InitializeFrameBuffers,func,,likely,cilmatch esc16,?InitializeFrameBuffers@CDevice@D3D@@QAEJPAU_D3DPRESENT_PARAMETERS_@@@Z
0x00354980,D3DDevice_SetRenderState_EdgeAntiAlias,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_EdgeAntiAlias@4
0x003549C0,D3DDevice_SetRenderState_ShadowFunc,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_ShadowFunc@4
0x00354A00,D3DDevice_SetRenderState_FogColor,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_FogColor@4
0x00354A60,D3DDevice_SetRenderState_CullMode,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_CullMode@4
0x00354AE0,D3DDevice_SetRenderState_FrontFace,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_FrontFace@4
0x00354B30,D3DDevice_SetRenderState_NormalizeNormals,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_NormalizeNormals@4
0x00354B80,D3DDevice_SetRenderState_ZEnable,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_ZEnable@4
0x00354C20,D3DDevice_SetRenderState_StencilEnable,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_StencilEnable@4
0x00354CD0,D3DDevice_SetRenderState_StencilFail,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_StencilFail@4
0x00354D50,D3DDevice_SetRenderState_TextureFactor,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_TextureFactor@4
0x00354DB0,D3DDevice_SetRenderState_LineWidth,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_LineWidth@4
0x00354E20,D3DDevice_SetRenderState_Dxt1NoiseEnable,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_Dxt1NoiseEnable@4
0x00354EA0,D3DDevice_SetRenderState_YuvEnable,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_YuvEnable@4
0x00354EE0,D3DDevice_SetRenderState_OcclusionCullEnable,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_OcclusionCullEnable@4
0x00354F50,D3DDevice_SetRenderState_StencilCullEnable,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_StencilCullEnable@4
0x00354FC0,D3DDevice_SetRenderState_RopZCmpAlwaysRead,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_RopZCmpAlwaysRead@4
0x00354FE0,D3DDevice_SetRenderState_RopZRead,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_RopZRead@4
0x00355000,D3DDevice_SetRenderState_DoNotCullUncompressed,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_DoNotCullUncompressed@4
0x00355020,D3DDevice_SetRenderState_ZBias,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_ZBias@4
0x003550D0,D3DDevice_SetRenderState_MultiSampleMode,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_MultiSampleMode@4
0x00355100,D3DDevice_SetRenderState_MultiSampleRenderTargetMode,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_MultiSampleRenderTargetMode@4
0x00355130,D3DDevice_SetRenderState_MultiSampleAntiAlias,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_MultiSampleAntiAlias@4
0x00355170,D3DDevice_SetRenderState_MultiSampleMask,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_MultiSampleMask@4
0x00355190,D3DDevice_SetRenderState_SampleAlpha,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_SampleAlpha@4
0x003551B0,D3DDevice_SetRenderState_LogicOp,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_LogicOp@4
0x00355210,D3DDevice_SetRenderState_FillMode,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_FillMode@4
0x00355260,D3DDevice_SetRenderState_BackFillMode,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_BackFillMode@4
0x00355280,D3DDevice_SetRenderState_TwoSidedLighting,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_TwoSidedLighting@4
0x003552E0,D3DDevice_SetRenderState_VertexBlend,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_VertexBlend@4
0x00355330,D3DDevice_SetRenderState_PSTextureModes,func,stdcall ret 4,likely,cilmatch esc16,_D3DDevice_SetRenderState_PSTextureModes@4
0x00355360,D3DDevice_SetRenderState_Simple,func,fastcall,likely,cilmatch esc16,@D3DDevice_SetRenderState_Simple@8
0x00355390,D3DDevice_SetRenderStateNotInline,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SetRenderStateNotInline@8
0x003553F0,D3DDevice_SetTextureState_TexCoordIndex,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SetTextureState_TexCoordIndex@8
0x00355500,D3DDevice_SetTextureState_BumpEnv,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_SetTextureState_BumpEnv@12
0x00355570,D3DDevice_SetTextureState_BorderColor,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SetTextureState_BorderColor@8
0x003555C0,D3DDevice_SetTextureState_ColorKeyColor,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_SetTextureState_ColorKeyColor@8
0x00355610,D3DDevice_SetTextureStageStateNotInline,func,stdcall ret 12,likely,cilmatch esc16,_D3DDevice_SetTextureStageStateNotInline@12
0x00355700,D3D::CommonSetTextureBumpEnv,func,,likely,cilmatch esc16,?CommonSetTextureBumpEnv@D3D@@YIPCKPAVCDevice@1@PCK@Z
0x00355770,D3DDevice_GetViewportOffsetAndScale,func,stdcall ret 8,likely,cilmatch esc16,_D3DDevice_GetViewportOffsetAndScale@8
0x003558A0,D3D::CommonSetViewport,func,,likely,cilmatch esc16,?CommonSetViewport@D3D@@YIPCKPAVCDevice@1@PCK@Z
0x00355AA0,D3D::CommonSetControl0,func,,likely,cilmatch esc16,?CommonSetControl0@D3D@@YIPCKPAVCDevice@1@PCK@Z
0x00355B00,D3D::CommonSetAntiAliasingControl,func,,likely,cilmatch esc16,?CommonSetAntiAliasingControl@D3D@@YIXPAVCDevice@1@@Z
0x00355B50,D3D::CommonSetDebugRegisters,func,,likely,cilmatch esc16,?CommonSetDebugRegisters@D3D@@YIXXZ
0x00355C30,D3D::CommonSetMultiSampleModeAndScale,func,,likely,cilmatch esc16,?CommonSetMultiSampleModeAndScale@D3D@@YIXPAVCDevice@1@PBU_D3DVIEWPORT8@@@Z
0x00355F50,D3D::UpdateProjectionViewportTransform,func,,likely,cilmatch esc16,?UpdateProjectionViewportTransform@D3D@@YGXXZ
0x00356090,D3D::CMiniport::InitHardware,func,,likely,cilmatch esc16,?InitHardware@CMiniport@D3D@@QAEHXZ
0x003561F0,D3D::CMiniport::MapRegisters,func,,likely,cilmatch esc16,?MapRegisters@CMiniport@D3D@@AAEHXZ
0x0035621B,D3D::CMiniport::GetGeneralInfo,func,,likely,cilmatch esc16,?GetGeneralInfo@CMiniport@D3D@@AAEHXZ
0x0035625E,D3D::CMiniport::InitEngines,func,,likely,cilmatch esc16,?InitEngines@CMiniport@D3D@@AAEHXZ
0x003562DF,D3D::CMiniport::LoadEngines,func,,likely,cilmatch esc16,?LoadEngines@CMiniport@D3D@@AAEHXZ
0x0035637E,D3D::CMiniport::InitGammaRamp,func,,likely,cilmatch esc16,?InitGammaRamp@CMiniport@D3D@@AAEXK@Z
0x003563B8,D3D::CMiniport::GetAddressInfo,func,,guess,cilmatch esc16,?GetAddressInfo@CMiniport@D3D@@AAEXPAXPAPAXPAKH@Z
0x003563FF,D3D::CMiniport::CreateCtxDmaObject,func,,likely,cilmatch esc16,?CreateCtxDmaObject@CMiniport@D3D@@QAEHKKPAXKPAUOBJECTINFO@12@@Z
0x003564C8,D3D::CMiniport::InitDMAChannel,func,,likely,cilmatch esc16,?InitDMAChannel@CMiniport@D3D@@QAEHKPAUOBJECTINFO@12@0KPAPAX@Z
0x00356526,D3D::CMiniport::ShutdownEngines,func,,likely,cilmatch esc16,?ShutdownEngines@CMiniport@D3D@@QAEXXZ
0x003566DA,D3D::CMiniport::CreateTile,func,,likely,cilmatch esc16,?CreateTile@CMiniport@D3D@@QAEHKKKKKKK@Z
0x00356982,D3D::CMiniport::TilingUpdateIdle,func,,likely,cilmatch esc16,?TilingUpdateIdle@CMiniport@D3D@@QAEXPAK@Z
0x003569E8,D3D::CMiniport::SetTimerAlarm,func,,likely,cilmatch esc16,?SetTimerAlarm@CMiniport@D3D@@AAEX_KH@Z
0x00356AC0,D3D::CMiniport::GetTime,func,,likely,cilmatch esc16,?GetTime@CMiniport@D3D@@QAEKXZ
0x00356AD0,D3D::CMiniport::Isr,func,,likely,cilmatch esc16,?Isr@CMiniport@D3D@@SGEPAU_KINTERRUPT@@PAX@Z
0x00356BF0,D3D::CMiniport::Dpc,func,,likely,cilmatch esc16,?Dpc@CMiniport@D3D@@SGXPAU_KDPC@@PAX11@Z
0x00356CD0,D3D::CMiniport::ServiceQueuedFlips,func,,likely,cilmatch esc16,?ServiceQueuedFlips@CMiniport@D3D@@AAEKXZ
0x00356DA0,D3D::CMiniport::VBlank,func,,likely,cilmatch esc16,?VBlank@CMiniport@D3D@@AAEKXZ
0x00356EB0,D3D::CMiniport::ServiceTimerInterrupt,func,,likely,cilmatch esc16,?ServiceTimerInterrupt@CMiniport@D3D@@AAEKXZ
0x00357000,D3D::CMiniport::ServiceGrInterrupt,func,,likely,cilmatch esc16,?ServiceGrInterrupt@CMiniport@D3D@@AAEKXZ
0x003570C0,D3D::CMiniport::ServiceFifoInterrupt,func,,likely,cilmatch esc16,?ServiceFifoInterrupt@CMiniport@D3D@@AAEKXZ
0x00357250,D3D::CMiniport::SoftwareMethod,func,,likely,cilmatch esc16,?SoftwareMethod@CMiniport@D3D@@AAEXK@Z
0x003574A0,D3D::CMiniport::ShutdownNotification,func,,likely,cilmatch esc16,?ShutdownNotification@CMiniport@D3D@@SGXPAU_HAL_SHUTDOWN_REGISTRATION@@@Z
0x00357510,D3D::ReportHardwareError,func,,likely,cilmatch esc16,?ReportHardwareError@D3D@@YGXKKKK@Z
0x00357558,D3D::CMiniport::DacProgramVideoStart,func,,likely,cilmatch esc16,?DacProgramVideoStart@CMiniport@D3D@@QAEXK@Z
0x003575D6,D3D::CMiniport::DacProgramGammaRamp,func,,likely,cilmatch esc16,?DacProgramGammaRamp@CMiniport@D3D@@QAEXPAU_D3DGAMMARAMP@@@Z
0x00357629,D3D::CMiniport::GetDisplayCapabilities,func,,likely,cilmatch esc16,?GetDisplayCapabilities@CMiniport@D3D@@SGKXZ
0x00357648,D3D::GetTableForCurrentAvInfo,func,,likely,cilmatch esc16,?GetTableForCurrentAvInfo@D3D@@YGPBUDISPLAYMODE@1@XZ
0x003576C1,D3D::CMiniport::SetVideoMode,func,,likely,cilmatch esc16,?SetVideoMode@CMiniport@D3D@@QAEJKKKKW4_D3DFORMAT@@KK@Z
0x00357930,D3D::LazySetPointParams,func,,likely,cilmatch esc16,?LazySetPointParams@D3D@@YGXPAVCDevice@1@@Z
0x00357A90,D3D::LazySetShaderStageProgram,func,,likely,cilmatch esc16,?LazySetShaderStageProgram@D3D@@YGXPAVCDevice@1@@Z
0x00357E10,D3D::LazySetTextureState,func,,likely,cilmatch esc16,?LazySetTextureState@D3D@@YGXPAVCDevice@1@K@Z
0x00358010,D3D::LazySetSpecFogCombiner,func,,likely,cilmatch esc16,?LazySetSpecFogCombiner@D3D@@YGXPAVCDevice@1@@Z
0x00358200,D3D::LazySetTextureTransform,func,,likely,cilmatch esc16,?LazySetTextureTransform@D3D@@YGXPAVCDevice@1@@Z
0x003585D0,D3D::GetColorMaterial,func,,likely,cilmatch esc16,?GetColorMaterial@D3D@@YGKXZ
0x00358670,D3D::SetLightColors,func,,likely,cilmatch esc16,?SetLightColors@D3D@@YGPCKPCKPBULight@1@KK@Z
0x00358760,D3D::SetSceneAmbientAndMaterialEmission,func,,likely,cilmatch esc16,?SetSceneAmbientAndMaterialEmission@D3D@@YGPCKPCKK@Z
0x00358910,D3D::SetSpecularParameters,func,,likely,cilmatch esc16,?SetSpecularParameters@D3D@@YGPCKPCK@Z
0x00358A30,D3D::LazySetLights,func,,likely,cilmatch esc16,?LazySetLights@D3D@@YGXPAVCDevice@1@K@Z
0x00358DA0,D3D::LazySetTransform,func,,likely,cilmatch esc16,?LazySetTransform@D3D@@YGXPAVCDevice@1@K@Z
0x00359040,D3D::CDevice::LazySetStateVB,func,,likely,cilmatch esc16,?LazySetStateVB@CDevice@D3D@@QAEXK@Z
0x003591F0,D3D::CDevice::LazySetStateUP,func,,likely,cilmatch esc16,?LazySetStateUP@CDevice@D3D@@QAEXXZ
0x00359340,D3D::InitSurfaceHeader,func,,likely,cilmatch esc16,?InitSurfaceHeader@D3D@@YGXIIW4_D3DFORMAT@@PAUD3DSurface@@II@Z
0x00359390,D3D::HandleMovieFrameIdle,func,,likely,cilmatch esc16,?HandleMovieFrameIdle@D3D@@YGXXZ
0x00359740,D3D::HandleShaderSnapshotPreSwap,func,,likely,cilmatch esc16,?HandleShaderSnapshotPreSwap@D3D@@YGXXZ
0x003597F0,D3D::HandleShaderSnapshotOpcode,func,,likely,cilmatch esc16,?HandleShaderSnapshotOpcode@D3D@@YGXXZ
0x00359D93,D3D::CMiniport::HalMcControlInit,func,,likely,cilmatch esc16,?HalMcControlInit@CMiniport@D3D@@AAEXXZ
0x00359EF6,D3D::CMiniport::HalFbControlInit,func,,likely,cilmatch esc16,?HalFbControlInit@CMiniport@D3D@@AAEXXZ
0x00359FF6,D3D::CMiniport::HalDacControlInit,func,,likely,cilmatch esc16,?HalDacControlInit@CMiniport@D3D@@AAEXXZ
0x0035A0C5,D3D::CMiniport::HalVideoControlInit,func,,likely,cilmatch esc16,?HalVideoControlInit@CMiniport@D3D@@AAEXXZ
0x0035A0FB,D3D::CMiniport::HalGrControlInit,func,,likely,cilmatch esc16,?HalGrControlInit@CMiniport@D3D@@AAEXXZ
0x0035A12B,D3D::CMiniport::HalFifoControlInit,func,,likely,cilmatch esc16,?HalFifoControlInit@CMiniport@D3D@@AAEXXZ
0x0035A19C,D3D::CMiniport::HalGrControlLoad,func,,likely,cilmatch esc16,?HalGrControlLoad@CMiniport@D3D@@AAEXXZ
0x0035A418,D3D::CMiniport::HalGrIdle,func,,likely,cilmatch esc16,?HalGrIdle@CMiniport@D3D@@AAEXXZ
0x0035A457,D3D::CMiniport::HalGrLoadChannelContext,func,,likely,cilmatch esc16,?HalGrLoadChannelContext@CMiniport@D3D@@AAEXK@Z
0x0035A578,D3D::CMiniport::HalGrUnloadChannelContext,func,,likely,cilmatch esc16,?HalGrUnloadChannelContext@CMiniport@D3D@@AAEXK@Z
0x0035A5B1,D3D::CMiniport::HalFifoControlLoad,func,,likely,cilmatch esc16,?HalFifoControlLoad@CMiniport@D3D@@AAEXXZ
0x0035A636,D3D::CMiniport::HalFifoContextSwitch,func,,likely,cilmatch esc16,?HalFifoContextSwitch@CMiniport@D3D@@AAEXK@Z
0x0035A82E,D3D::CMiniport::HalFifoAllocDMA,func,,likely,cilmatch esc16,?HalFifoAllocDMA@CMiniport@D3D@@AAEXKKKPAUOBJECTINFO@12@@Z
0x0035A9C8,D3D::CMiniport::HalGrInit3d,func,,likely,cilmatch esc16,?HalGrInit3d@CMiniport@D3D@@AAEXXZ
0x0035B3B0,D3D::FixupPushBuffer,func,,likely,cilmatch esc16,?FixupPushBuffer@D3D@@YGXPAUPushBufferFixup@1@@Z
0x0035B450,D3D::DBGPRINT,func,,likely,cilmatch esc16,?DBGPRINT@D3D@@YAXPADZZ
0x0035B490,D3D::CombinerInput,func,,likely,cilmatch esc16,?CombinerInput@D3D@@YGKKKK@Z
0x0035B530,D3D::LazySetCombiners,func,,likely,cilmatch esc16,?LazySetCombiners@D3D@@YGKPAVCDevice@1@K@Z
0x0035BB00,Direct3DCreate8,func,stdcall ret 4,likely,cilmatch esc16,_Direct3DCreate8@4
0x0035BB10,Direct3D_GetAdapterModeCount,func,stdcall ret 4,likely,cilmatch esc16,_Direct3D_GetAdapterModeCount@4
0x0035BBD0,Direct3D_EnumAdapterModes,func,stdcall ret 12,guess,cilmatch esc16,_Direct3D_EnumAdapterModes@12
0x00360A60,XGRAPHICS::IsCompressedD3DFORMAT,func,,likely,cilmatch esc16,?IsCompressedD3DFORMAT@XGRAPHICS@@YG_NK@Z
0x00360A75,XGRAPHICS::Log2,func,,likely,cilmatch esc16,?Log2@XGRAPHICS@@YIKK@Z
0x00360C2A,XGRAPHICS::EncodeTexture,func,,likely,cilmatch esc16,?EncodeTexture@XGRAPHICS@@YGKKKKKKW4_D3DFORMAT@@K_N1KPAUD3DBaseTexture@@@Z
0x00360C73,XGSetTextureHeader,func,stdcall ret 36,likely,cilmatch esc16,_XGSetTextureHeader@36
0x00360C9D,XGSetPaletteHeader,func,stdcall ret 12,likely,cilmatch esc16,_XGSetPaletteHeader@12
0x00360CBE,?0Swizzler,func,,likely,cilmatch esc16,??0Swizzler@@QAE@XZ
0x00360CDB,Swizzler::Init,func,,likely,cilmatch esc16,?Init@Swizzler@@QAEXKKK@Z
0x00360D3C,Swizzler::SwizzleU,func,,likely,cilmatch esc16,?SwizzleU@Swizzler@@QAEKK@Z
0x00360D65,Swizzler::SwizzleV,func,,likely,cilmatch esc16,?SwizzleV@Swizzler@@QAEKK@Z
0x00360D8E,XGRAPHICS::GetMasks2,func,,likely,cilmatch esc16,?GetMasks2@XGRAPHICS@@YGXHHPAK0@Z
0x00360DFE,XGRAPHICS::swiz2d_8bit,func,,likely,cilmatch esc16,?swiz2d_8bit@XGRAPHICS@@YGXPBXPAXHH@Z
0x00360EFE,XGRAPHICS::swiz2d_16bit,func,,likely,cilmatch esc16,?swiz2d_16bit@XGRAPHICS@@YGXPBXPAXHH@Z
0x00360FFC,XGRAPHICS::swiz2d_32bit,func,,likely,cilmatch esc16,?swiz2d_32bit@XGRAPHICS@@YGXPBXPAXHH@Z
0x003610F5,XGRAPHICS::unswiz2d_8bit,func,,likely,cilmatch esc16,?unswiz2d_8bit@XGRAPHICS@@YGXPBXPAXHH@Z
0x003611D8,XGRAPHICS::unswiz2d_16bit,func,,likely,cilmatch esc16,?unswiz2d_16bit@XGRAPHICS@@YGXPBXPAXHH@Z
0x003612EA,XGRAPHICS::unswiz2d_32bit,func,,likely,cilmatch esc16,?unswiz2d_32bit@XGRAPHICS@@YGXPBXPAXHH@Z
0x003613E0,XGBytesPerPixelFromFormat,func,stdcall ret 4,guess,cilmatch esc16,_XGBytesPerPixelFromFormat@4
0x00361454,XGSwizzleRect,func,stdcall ret 32,likely,cilmatch esc16,_XGSwizzleRect@32
0x00361BB4,XGUnswizzleRect,func,stdcall ret 32,likely,cilmatch esc16,_XGUnswizzleRect@32
0x003622DA,XGRAPHICS::XGInternalSwizzler<DWORD>::Swizzle1x1Column,func,,likely,cilmatch esc16,?Swizzle1x1Column@?$XGInternalSwizzler@K@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x00362355,XGRAPHICS::XGInternalSwizzler<DWORD>::Unswizzle1x1Column,func,,likely,cilmatch esc16,?Unswizzle1x1Column@?$XGInternalSwizzler@K@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x003623D0,XGRAPHICS::XGInternalSwizzler<DWORD>::Swizzle2x1,func,,likely,cilmatch esc16,?Swizzle2x1@?$XGInternalSwizzler@K@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x0036249E,XGRAPHICS::XGInternalSwizzler<DWORD>::Unswizzle2x1,func,,likely,cilmatch esc16,?Unswizzle2x1@?$XGInternalSwizzler@K@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x0036256C,XGRAPHICS::XGInternalSwizzler<WORD>::Swizzle1x1Column,func,,likely,cilmatch esc16,?Swizzle1x1Column@?$XGInternalSwizzler@G@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x003625E9,XGRAPHICS::XGInternalSwizzler<WORD>::Unswizzle1x1Column,func,,likely,cilmatch esc16,?Unswizzle1x1Column@?$XGInternalSwizzler@G@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x00362666,XGRAPHICS::XGInternalSwizzler<WORD>::Swizzle2x1,func,,likely,cilmatch esc16,?Swizzle2x1@?$XGInternalSwizzler@G@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x0036272C,XGRAPHICS::XGInternalSwizzler<WORD>::Unswizzle2x1,func,,likely,cilmatch esc16,?Unswizzle2x1@?$XGInternalSwizzler@G@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x003627F2,XGRAPHICS::XGInternalSwizzler<BYTE>::Swizzle1x1Column,func,,likely,cilmatch esc16,?Swizzle1x1Column@?$XGInternalSwizzler@E@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x00362867,XGRAPHICS::XGInternalSwizzler<BYTE>::Unswizzle1x1Column,func,,likely,cilmatch esc16,?Unswizzle1x1Column@?$XGInternalSwizzler@E@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x003628DC,XGRAPHICS::XGInternalSwizzler<__int64>::Swizzle2x1,func,,likely,cilmatch esc16,?Swizzle2x1@?$XGInternalSwizzler@_J@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z
0x003629B2,XGRAPHICS::XGInternalSwizzler<__int64>::Unswizzle2x1,func,,likely,cilmatch esc16,?Unswizzle2x1@?$XGInternalSwizzler@_J@XGRAPHICS@@SGXPAUXGINTERNALSWIZZLE@2@@Z

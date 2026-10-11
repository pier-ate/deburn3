p484_mix report

va | size | status | attempts | note
0x0017D1F0 | 0x596 | NONMATCHING (15 diff lines) | 5 | CModelFx2::Update in src/fx/C_vt_003B122C.cpp. Header, aligned frame (CONV_ALIGN16_OBJ), first three draws and all callees agree; only the 4th draw's set-up differs (game temp xmm3 vs ours xmm2, mode load / v0,v2 store interleave). Candidate for the permuter.
0x000134D0 | 0x5f4 | NONMATCHING (~300 diff lines) | 3 | CBootTask::Render (vtable slot 3) in src/app/boottask.cpp. New real source + harness stand-ins; body is the inlined arrow loops of CPhysicsBody::DrawOverlay (colours 255). Differs: matrix=EDI/body=ESI swapped, frame 0x1054 vs ours 0x1044, RwCameraBeginUpdate set-up.
0x001BCA20 | 0x679 | existing B3_MVP draft, not changed | 0 | LobbyTranslateError already exists (src/cg1/online/C_vt_003AC6F8.cpp ~2057, inside #if defined(B3_MVP), DISABLED-FUNCTION note: harness MATCH but the real body makes LobbyGameCallback 0x1BAF10 differ). I re-extracted the whole cmp tree from the XBE and checked the draft: 102 case values all agree (100 found by cmp/je parsing + 'uusr' -24 and 'uust' -1056 via the sub ecx chain at 0x1BD05E). Left as is (promoting it costs 0x1BAF10). TU count unchanged at 90/95.

TU counts (progress.py): boottask 18/18 -> 18/19 (Render added, NONMATCHING; no regression); C_vt_003B122C 13/19 -> 13/20 (CModelFx2::Update added NONMATCHING); C_vt_003AC6F8 90/95 unchanged.

Files changed:
- src/fx/C_vt_003B122C.cpp (added CModelFx2::Update + SModelFx2Data/Fx2Vert helper, include gamemodes/modes007.h for g_752D81, extern g_fxModel2Colour)
- harness/fx/C_vt_003B122C.fx1.cpp (g_fxModel2Colour 0x416010, g_752D81 0x752D81)
- harness/fx/C_vt_003B122C.drv.cpp (g_modelFx2 + call in HarnessEntry)
- src/app/boottask.cpp (includes, SBtArrow, CBootTask::Render, Bt* helpers)
- harness/app/boottask.drv.cpp (removed the empty CBootTask::Render stand-in; HarnessEntry calls t->Render())
- harness/app/boottask.render.cpp (new: view/graphics globals, opaque callees)
- harness/app/boottask.vctor.nogl.cpp (new: native vector-constructor-iterator caller, copy of render_006.vctor.nogl.cpp)
- no include/ changes. harness/vehicle/vehicle_009.drv.cpp still has its own CModelFx2::Update stand-in (does not include the src file).

New matching rules
- 0x17D1F0: a debug-draw function with a plain `SModelFxVert v[6]` array and no CVec4 local still has `and esp,-16`/ebp frame in the game; CONV_ALIGN16_OBJ() at the top reproduced frame size and prologue exactly (the callee CRGBA::Set is the aligned-frame callee).
- 0x17D1F0: reading `fx->m_target->m_mode` into a local before the stores brought the 4th draw from 22 to 15 diff lines; hoisting the common `v[3].u = 1.0f` out of the if/else made it far worse (78).
- 0x134D0: the arrow code is the same as the inlined loops of CPhysicsBody::DrawOverlay 0x131F60 (matrix = racer+0x10, body = racer+0x90, model = matrix+0x40); the same source works with colour 255.0 instead of 1.0.
- A local array whose element type has an empty out-of-line ctor (0x1A9C40) = `struct S : Base { S(); }; __declspec(noinline) S::S() {}` + a native vector-ctor-iterator caller in a .nogl.cpp harness file.

Split corrections: none found.

Merge items (header owners): none required. Note for physicsdebug.h owners: CDebugVertex/CDebugArrow have no user ctor; the game constructs CDebugArrow[20] with ctor 0x1A9C40 (SBtArrow in boottask.cpp stands for it; consider a shared owner for the empty ctor at 0x1A9C40).

Proposed symbols.csv rows (only if absent)
0x000134D0,CBootTask::Render,function,thiscall,medium,p484_mix,vtable slot 3 of C_vt_003A9154; clears screen and draws racer-0 debug overlay (CPhysicsBody::DrawOverlay or 20 arrows)
0x0017D1F0,CModelFx2::Update,function,custom this=EDI arg pushed ret 4,medium,p484_mix,debug draw of six corner points as 4 triangle groups with the shadow texture
0x00416010,g_fxModel2Colour,data,-,medium,p484_mix,CVec4 vertex colour of the second debug box (0.5 first dword)
0x0075DC74,g_rwXbRenderStateDirty_3D,data,-,low,p484_mix,dirty flag of render state 0x3D (g_rwXbRenderStateDirty + 0xF4)

Context pack gaps
- 0x17D1F0: pack did not say it is CModelFx2::Update (include/vehicle/vehiclemodelset.h:51) nor that vehicle_009.drv.cpp already has a stand-in; found by grepping the address.
- 0x1BCA20: pack said "already declared" but did not mention the existing B3_MVP draft and DISABLED-FUNCTION note in the src file; I found it by grepping.
- 0x134D0: pack did not point out that its body is the inlined arrow loops of CPhysicsBody::DrawOverlay (src/physics/physics_003.cpp), nor that CBootTask::Render (slot 3) and its empty harness stand-in already existed.
- ctxpack lists the stand-in "D3DDevice_SetVertexShaderConstant4: no decl" although xtl.h declares it.
- 0x134D0 callee CViewCamera::Update/CEntityMgr::BeginFrame conventions (this=EDI/ESI) are not shown with a ready stand-in shape; harness/app/worldtime.standins.cpp has them.

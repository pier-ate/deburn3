Batch p436_mix report

va | size | status | attempts | note
0x0017CBB0 | 0x2b5 | not-attempted | 0 | CModelFx1::Update (this=EBX, player pushed, ret 4): ~130-instruction SSE shadow-quad builder (6 x 0x20-byte vertices from CRGBA::Set + 24 dword constants from 0x415EC0-0x415EDC, then BeginDebugDraw, render-state push 0x3d, BindShadowTexture, SetVertexShaderConstant4(0x70), DrawPrimitive 0x1D7D50(5,6,verts,0x20), ResetAlphaBlend). Out of budget; no draft written.
0x000FDBA0 | 0x2e2 | NONMATCHING | 7 | HandleJoinInfo drafted in src/net/net_013.cpp (all fields/calls follow the disassembly). Diff left: slot count in ESI in the game vs EDI/EDX, the 4-constant in EDI (game ESI), Func_198250 stand-in this=EAX (game EDI), ApplyPendingProfile stand-in req=EAX/delta on stack (game EBX/EDI), game reloads g_session+0x1B8 per use in the tail.
0x00159750 | 0x32b | NONMATCHING | 7 | C_vt_003A93BC::V02 (bool V02(CCamOut*), ret 4) drafted in src/camera/C_vt_003A93BC.cpp. Diff left: this in EDI (game ESI) and zero const in ESI (game EDI), frame 0xB4 vs 0xF4, AddPoint arg in ECX (game EDX).

New matching rules / observations
- CVec4 `t.x/y/z = ...; CVec4 p = t;` (copy-construct) reproduces the game's x/y/z -> stack temp -> GPR shuffle with an uninitialised w (0x159750 AddPoint(path, &p) loop).
- `((CVec4*)&pad)->v = _mm_setzero_ps()` gives `xorps; movaps [this+0x10]`; `*(CVec4*)p = CVec4()` copies an uninitialised temp (movaps from a stale slot).
- A stand-in with a 3rd (EDX) register param must use that param before any shift-count use of ECX; using it late sends it to the stack (BreakerScale first attempt). Use the real bodies of small matched callees (BreakerKind/BreakerScale) as stand-ins.
- A stand-in with (EAX, ECX) params where ECX must be a shift count: `g = *(int*)m << (int)r;` in one expression keeps m=EAX, r=ECX (separate statements sent r to the stack or swapped them).
- VC 7.1 has no __thiscall keyword: model vtable-slot calls with a class of padded virtuals (CModeObj, 60 slots) instead.
- `#pragma inline_depth(0)` for GetQuat must not wrap the target when the target inlines other header helpers (Normalise, MaxF/MinF): put the target above the pragma and use HARNESS-LINK /d2:"-inlT56 -inlfcsw20" so GetQuat stays out of line.

Signature changes (updated everywhere)
- C_vt_003A93BC::V02 was `virtual void V02()`, now `virtual bool V02(CCamOut *out)` (include/camera/C_vt_003A93BC.h). Stand-ins updated: harness/camera/C_vt_003A93BC.drv.cpp, harness/camera/C_vt_003A93D0.drv.cpp (grep found no others).

Files added/changed
- src/camera/C_vt_003A93BC.cpp (V02 added above the inline_depth(0) pragma), include/camera/C_vt_003A93BC.h, harness/camera/C_vt_003A93BC.drv.cpp (stand-ins AddPoint, BuildTangents, FlowProjectCars, LookBasis; g_replayCameraBase; HarnessEntry calls V02; HARNESS-LINK d2 line), harness/camera/C_vt_003A93D0.drv.cpp.
- src/net/net_013.cpp (HandleJoinInfo, local views CNetMsgJoin/CModeObj/CNetPlayerNameView), harness/net/net_013.drv.cpp (g_joinHandler pointer), new harness/net/net_013.join.cpp and harness/net/net_013.strncpy.nogl.cpp.
- progress.py after: net_013 3/7 matched (3 earlier matches kept), C_vt_003A93D0 8/15, C_vt_003A93BC 0/2.

Split corrections: none.

Merge items for header owners
- include/camera/C_vt_003A93BC.h: V02 signature change (above). CAddPoint/FlowProjectCars are declared locally in the .cpp (FlowProjectCars as `void __fastcall FlowProjectCars(int, CCamPathObj*, CFlowRecord*, float*, float*)`; race_001.cpp defines it with CFlowPathV*/CFlowRecordV* types, so the mangled names differ: ltcgfull will need a single declaration).
- Globals inside racerPool[0] that net_013 now reads by name: g_73B924, g_73B92C, g_73B930, g_73B934 (0x73B924/0x73B92C/0x73B930/0x73B934; extern-declared in net_013.cpp, no header); MVP link will treat them as interior aliases of g_raceState.
- net_013.cpp declares `struct SPeerMsg; struct SPeerRec;` PackPeer/UnpackPeer opaque (real ones live in src/net/C_vt_003AC6E8.cpp, local struct types, same mangled names).

Proposed symbols.csv rows (addresses not yet present with these names)
0x0017CBB0,CModelFx1::Update,function,thiscall(ret 4),medium,p436_mix,"this=EBX, player pushed; shadow quad (6 verts) build + draw via BeginDebugDraw/BindShadowTexture/SetVertexShaderConstant4/DrawPrimitive; not decompiled"

Context pack gaps
- ctxpack did not say that the net_013 harness had no definitions for g_session/g_breakerState/g_frontEndRequest etc. (needed to add a stand-in file) and that CNetPlayer's vtable slot 2 / the mode object behind g_session+0x1B8 (slots 37, 59) have no class declarations anywhere.
- ctxpack printed PackPeer/UnpackPeer as "no decl; no stand-in" with src in C_vt_003AC6E8.cpp using file-local struct types: the (m, r) roles of the two EAX/ECX args are not recoverable from it.
- For 0x159750 it listed FlowProjectCars' stand-in in race_001.drv.cpp with CFlowPathV types, not usable from the camera TU.

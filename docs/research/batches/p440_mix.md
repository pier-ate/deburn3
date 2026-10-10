p440_mix report

va | size | status | attempts | note
0x001A1E10 | 0x2dd | NONMATCHING | 6 | TrafficReset_1A1E10 (CTrafficWorld::Release; stdcall free fn, traffic on the stack, ret 4). Promoted out of B3_MVP in src/world/trafficmodels.cpp (draft behaviour kept, B3_MVP block now ends before it; TW_AT redefined locally); drv calls it. Frame (and esp,-16 via CONV_ALIGN16_OBJ, push ecx pad), XMM0-5 constants, node loop, car loop and the store sets agree. Differs: register homes (game: ESI walks drivers as driver+0x5c = axle1, 254 counter spilled to [esp+0xc], EDI=0xFFFF, EBX=0xFF; ours: EDX+EAX double pointer walk, counter in EDI, ESI=0xFFFF) and the axle store order (game: path, point, driver, quad, floats d+4..d+0x18 then d+0, points hoisted). Tried: ResetCarFields store order from the disasm, index vs pointer-walk driver loop, node loop re-reading the stack param, CONV_ALIGN16_OBJ, leaf Reset stand-in clobbering XMM0-3.
0x001AFC90 | 0x2de | NONMATCHING | 1 | CShotTree::Cast in src/cg1/math/math_001.cpp (before WalkMesh 0x1AFF70). Walk logic copied from CCollMesh::Query (same kd-tree structs); leaf dispatch = CastSegmentMesh / CastSegmentFloatMesh(seg, cb, user=range). Flow matches; frame 0x348 vs 0x358, SlabClip arg set-up and XMM constant hoisting differ (callee SlabClip 0x1B0330 is itself NONMATCHING). Driver: math_001.drv.cpp case 21.
0x001ADA40 | 0x31c | not-attempted | 0 | Existing B3_MVP partial draft Mvp_RenderStreamCube_1ADA40 (src/debug/entitymgr.cpp ~1739, used by render/water.cpp) left untouched: it lacks the light-volume pass (gm+0x5A: CLightVolume::Setup 0x3A740 per g_streamIndex+0x38 record, DrawInstances 0x3A840 / DrawInstancesLit 0x3AAD0, from 0x1ADBC8 on) and the RwXb render/stage-state inlines would need new stand-ins; ran out of the 70-call budget before a harness version. Not promoted so the MVP build is unchanged.

Counts: matched 0 / attempted 2 / assigned 3.

Side effects (no regression seen: progress.py trafficmodels 29/63, was 28/63 before this batch; math_001 11/27 unchanged):
- src/world/trafficmodels.cpp ResetCarFields (shared by CTrafficCar::Reset 0x1A0940 and CTrafficWorld::ResetAll 0x1A10E0, both NONMATCHING) re-ordered to the original's store order (flags, mode, m_38, m_47, path, behind, ahead, m_2C, m_00, m_04, pathParam, m_34, m_20, m_1C, m_08, m_0C, m_4A, lateral, stopDistance, m_14, m_4D, m_18, m_owner, m_24, m_4C, m_48, m_42, m_43, m_3C, m_3E).
- harness/world/trafficmodels.reset.cpp: CTrafficDriver::Reset stand-in is now a leaf that clobbers EAX/ECX/EDX and XMM0-3 only (original is a leaf using xmm0-2/3), no longer calls through g_fpReset; callers keep XMM4+/ constants across it, as the game does.
- harness/world/trafficmodels.drv.cpp: added TrafficReset_1A1E10 call, g_trafficModelLocks[0x59], g_vehicleStats[8], CVehicleStats::Unregister stand-in (this=EAX, own g_unregFp). g_localOwnerId is already defined by src.

New matching rules
- A function reached only from an `and esp,-16` frame with no visible aligned local (0x1A1E10): CONV_ALIGN16_OBJ() reproduces the frame + `push ecx` pad.
- A callee stand-in that calls a volatile pointer forces the caller to rematerialise XMM constants after every call; a leaf stand-in that only touches the XMM registers the original touches (live loads of 4 volatile floats then stores) lets the caller hold zero/one in xmm4/xmm5 across the loop like the game.

Split corrections: none.

Merge items for header owners: none (no include/ changes; CShotTree::Cast declaration in include/camera/cameratuning.h unchanged; the harness stand-in in harness/camera/cameratuning.drv.cpp still defines it, math_001's harness uses the real one).

symbols.csv rows: none new (0x001AFC90 CShotTree_Cast and 0x001A1E10 CTrafficWorld::Release already present; notes could change from "not decompiled" to "NONMATCHING draft in src").

Context pack gaps
- Pack lists includes of trafficmodels.cpp (locks.h, vehiclestats.h, trafficaxle.h) that actually sit only inside the B3_MVP block; the promoted function needed them added outside it.
- Pack did not say that 0x1AFC90 is the callback twin of CCollMesh::Query (0x1AF980) already in math_001.cpp; nor that a B3_MVP draft of 0x1A1E10 existed (it did, named TrafficReset_1A1E10 in trafficmodels.cpp, declared in entitymgr.cpp).
- tryfn.py prints the whole TU's diffs for --only functions on stdout (5000+ lines); had to extract with a scratch script (build/agent_p440_mix/blk.py).
- FUNCTION line mangled name for a member taking a function-pointer param needs back-references (...PAM@Z2@Z); the symbol-not-found message does not show the map's actual name.

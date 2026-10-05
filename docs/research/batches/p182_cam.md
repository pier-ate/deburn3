p182_cam report
va | size | status | attempts | note
0x00163630 | 0x183 | NONMATCHING | 3 | CKey::Hermite written in src/camera/cameratuning.cpp. Structure, frame, 0x162070 basis call and TransformVec4 call match. Param regs differ (game this=ECX prev=ESI m1=EAX, m0 loaded to EDX; ours this=ESI prev=EDX m1=ECX, m0 to EAX); 1.0 hoisted to XMM5 in ours. Tried decl order (m1, prev), g=Basis(&g).
0x001634a0 | 0x18c | NONMATCHING | 3 | RoadWalk(float dist, float *frac, CRoadSeg **road, unsigned short *idx, int lane): dist XMM0, lane EDI, 3 ptrs on stack. Logic reconstructed (walk dist along lane, step node / wrap / cross to neighbour road via CRoadNode m_seg/m_next[lane]). Ours puts dist in XMM1 (game XMM0), shares road->m_track loads (game reloads), tried cached tr / per-use macro / seg local.
0x00159e80 | 0x1a8 | NONMATCHING | 5 | FlowShotSetup (sibling of CCamRig::Start). Body near identical, but ours has fov in XMM1 (game XMM0); game forms &m_90 in ECX (z stored through it) which only reproduces with a pointer local, and that local pushes fov to the stack. Params one1/one2 changed to bool (game reads bytes at +0x34/+0x38).
0x0015f0a0 | 0x1c4 | not-attempted | 0 | budget (70 calls) used up on the other four.
0x0015a790 | 0x1df | NONMATCHING | 4 | CCamRig::Refresh. ESI=&row[3] matches, callees match. Remaining: SnapToGround stand-in convention in this driver (hidden slot in ESI here), frame 0x38 vs 0x28, MinF spill pattern (need game's inline min through memory; intrinsic differs), idx spilled instead of EBX.

Matched 0 / attempted 4 / assigned 5.

New rules / observations
- A pointer local aliasing a stored-to member (CVec4 *dir = &rig->m_90) moved a float param from XMM to the stack (0x159E80); with direct member stores it stays in XMM1.
- ALIGN_PROVIDER in an extra HarnessEntry made no difference to SnapToGround's convention here (checked, removed).
- Passing p as per-use `&m_mat.row[3]` (no local) gives p in ESI like the game (0x15A790); a local p got EBX.
- Under the file-level #pragma inline_depth(0), MinF/ClampF helpers are out-of-line calls; use intrinsics.
- A FUNCTION annotation must be directly above the function: a struct/#define between them makes tryfn report "symbol not found".

Split corrections: none.

Merge items (include/ additions only)
- include/camera/cameratuning.h: added `CMatrix __stdcall HermiteBasis(const CMatrix *g, const float *k);` (0x162070 stand-in decl), `struct CRoadSeg;` and `void RoadWalk(float dist, float *frac, CRoadSeg **road, unsigned short *idx, int lane);` (0x1634A0) after TransformVec4.
- src/race/race_001.cpp and harness/race/race_001.standins.cpp: FlowShotSetup's last parameter changed int -> bool (matches the definition in src/camera/C_vt_003A93D0.cpp; mangled name now ...HH_N_N).
- harness stand-ins removed: CKey::Hermite and CCamRig::Refresh stand-ins (now real); added HermiteBasis, SubjectEye, FindVehicleIndex, g_tourEvent, g_camDropMax/Tour, g_hermiteK, g_roadSegs in the two cameratuning/C_vt_003A93D0 drivers.

Proposed symbols.csv rows
0x00162070,HermiteBasis,function,"g=EDX hidden ret=EAX k stack ret 4",medium,p182_cam,"4x4 product with the block at 0x414B00 (2.0); used by CKey::Hermite"
0x001634A0,RoadWalk,function,"dist=XMM0 lane=EDI frac/road/idx stack",medium,p182_cam,"walks dist along a lane of the road graph"
0x00414B00,g_hermiteK,data,float,medium,p182_cam,"2.0 passed to 0x162070"
0x003F7134,g_camDropMax,data,float,medium,p182_cam,"25.0 cap on the drop below the key line (Refresh mode 1)"
0x003F7138,g_camDropMaxTour,data,float,medium,p182_cam,"45.0 same cap when FindVehicleIndex(g_tourEvent)+1 == 100"

Pack gaps
- ctxpack for 0x1634A0 listed no callee/this type: it is a free function with xmm0 + EDI + 3 stack args; CRoadTrack +4 is a pointer to 8-byte distance entries (airoad.h says int m_04).
- 0x159E80 callers' placeholder signature in race_001 was the only declaration; param meaning (rig, owner, look basis) had to be derived from the asm.

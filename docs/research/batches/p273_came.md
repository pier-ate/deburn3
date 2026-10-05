p273_came report

va | size | status | attempts | note
0x0015B750 | 0x4ED (batch said 0x500; disassembly ends 0x15BC3D, jump table at 0x15BC40) | NONMATCHING | 8 | C_vt_003AA118::Update(CFlowPoseObj *obj, float dt). Frame (0x124), pushes, this=EBX, clock if/else, switch, wave calls, LeaveSubState tail agree. Remaining: (1) stack slots of the six wave locals (game 0x14..0x28 with rx written back over the first and ry at 0x2c; ours 0x18..0x2c); (2) Rotation stand-in convention (see below), which shifts everything after the first rotation. Permuter candidate.
TU result: C_vt_003AA118 4/5 matched (the other 4 unchanged: Reset, Start, Begin, BlendWaveValue).

New matching rules
- Stand-in with this=ESI and index=EDI (CPlayerFlow::LeaveSubState 0x167C90) in a driver: give `this` MORE uses than `index` (4 vs 3); with equal counts they came out swapped (this=EDI) and the caller's EBX/ESI/EDI homes and frame size (0x118 vs 0x124) were all wrong. Fixing that alone made the frame, prologue and this=EBX match.
- `if (c == 0) {X} else if (c == 1) {dt = ..; X}` (X duplicated) reproduces the game's single test + shared add tail; `if (c == 0 || c == 1) { if (c == 1) ..}` gives a second cmp.
- The out-of-line CMatrix::Rotation from src/core/vec4.cpp (+ inline_depth(0)) does NOT take EAX=axis/stack ret slot in this harness: it inlines Normalise and comes out ECX=axis, EAX=ret slot (the existing Rotation is NONMATCHING for that reason). Callers' diffs after the first Rotation call are therefore partly stand-in noise. Needs a proper stand-in (non-inlined Normalise) before the callers can be judged.

Split corrections: none (0x15B750 size is 0x4ED; 0x15BC40-0x15BC50 is the 4-entry jump table).

Merge items
- include/camera/flowblend.h (TU-local, edited): CFlowBlend/C_vt_003AA118::Update signature changed from (float t, int a) to (CFlowPoseObj *obj, float dt) [Ghidra: first stack arg is a pointer, second a float; ret 8]; added `#include "core/matrix.h"`, struct CFlowPoseObj {m_10 float at +0x10, CQuatPos m_pose at +0x20}, extern CBlendWave g_blendWaves[8] (0x3F7140, stride 0x18) and g_blendWavesB[3] (0x4A1DDC). Only the driver used the old signature (updated). g_blendFrom1 (0x3F7174) and g_blendFrom3 (0x3F71D4) defined in src are actually g_blendWaves[2].m_duration and [6].m_duration: datadefs should replace them with the wave arrays when this lands.
- The 0x4A1DDC wave array is probably inside the g_ambientFlag4A1DD0 block named in the pack; check naming.
- src/camera/C_vt_003AA118.cpp now includes audio/soundmgr.h and race/playerflow.h; harness: new stand-ins in harness/camera/C_vt_003AA118.drv.cpp (waves, g_audio4D53AC/4AE1FC, g_vec*, LeaveSubState) and new harness/camera/C_vt_003AA118.vec4.cpp (vec4.cpp + app_001.cpp, inline_depth(0)).

Proposed symbols.csv rows
0x003F7140,g_blendWaves,data,none,medium,p273_came,CBlendWave[8] stride 0x18 (0x3F7140..0x3F7200); read by C_vt_003AA118::Update
0x004A1DDC,g_blendWavesB,data,none,medium,p273_came,CBlendWave[3] stride 0x18; read by C_vt_003AA118::Update case 0

Pack gaps
- Pack named Update(float t,int a) from the stale header; real args are (ptr, float).
- Globals 0x3F7188..0x3F71E8 listed as "?": they are g_blendWaves[3..7] (stride 0x18 from 0x3F7140).
- Pack did not list the existing LeaveSubState stand-in in harness/camera/C_vt_003AA0C4.drv.cpp:23.

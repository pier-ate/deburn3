Report esc1 (Opus escalation): physics_002 0x14ECB0 callers + camera ESI/ToMatrix group.
Harness MATCH is per-function evidence only.

va | size | status | attempts | note
0x0012AC70 | 0x42 | MATCH | 3 | root cause: aligned HarnessEntry (CVec4 PartPos temp) put 0x14ECB0 in stack-alignment mode -> pos re-homed on the stack. Fix in driver (CallPartPos noinline helper) + 0x14ECB0 is CTrackAudio::Func_14ECB0 member
0x0012ACC0 | 0x48 | MATCH | 3 | same; also passes `a` (not t) to 0x14ECB0 (the movss xmm0,[esp+8] reload is the first stack arg)
0x0012AD10 | 0x42 | MATCH | 3 | same
0x00162EF0 | 0x6b | MATCH | 12 | CCamCtl::Select: Emit (0x162F60) arg order is (ctl=ESI, s, pos); one Emit call after inline SubjectPos() returning CVec4 (compiler tail-duplicates it). Two source calls make `this` arrive in ECX and be copied (R3a)
0x00162A30 | 0x5a | MATCH | 6 | Place: CQuatPos::ToMatrix made a plain (non-inline) function (0x13E50, src/app/app_001.cpp); PlaceAt stand-in p=EAX pos=ECX; `CMatrix m; m = ...ToMatrix();` (assignment) reads rows through EAX
0x001633F0 | 0x4d | NONMATCHING | 14 | stand-ins fixed (KeyLookup pinned __fastcall EDX id; KeyApply f=XMM3 h=EAX; idx is unsigned short -> xor/mov cx now matches). Remaining: arg direct EBX vs game stack+push ecx slot; aligned callers move arg to stack but pack idx into its slot
0x00163440 | 0x58 | not-attempted | 0 | BlendKeys (left as n1_cam)
0x00163D60 | 0x88 | not-attempted | 0 | CKey::Tangent (left)
0x0015B100 | 0x58 | not-attempted | 0 | CCamRig::Export (left)
0x0015A710 | 0x78 | not-attempted | 0 | CCamRig::UpdateLookPoint (left)
0x001C8A60 | 0x? | NONMATCHING | 2 | (side effect, not assigned) movieplayer CViewCamera::Update now calls 0x13E50 out of line like the game; `(fov * 0.5f) * DEG_TO_RAD` keeps the two mulss (65 -> 55 diff lines); this in ESI vs EDI remains

Counts: matched 5 / attempted 6 / assigned 10 (3 physics + 7 camera NONMATCHING).

Root causes (each documented in docs/research/ltcg-conventions.md R7a/R3a, ltcg-matching.md, docs/RULES.md)
1. Stack-alignment mode reaches DOWN the call chain (R7a). Any aligned frame above a function
   (HarnessEntry with a CVec4 temporary, a direct caller, a noinline wrapper; even a dead unescaped
   __m128 local) puts it in alignment mode; if its pushes leave esp misaligned at its calls, LTCG
   re-homes a direct callee-saved register param on the stack (push ebx; mov ebx,[esp+8]) instead of
   adding a dead push ecx. Isolated in build/agent_esc1/e1 (drvB vs drvC/D/E/F, callee.cpp two
   pushes vs callee3.cpp one push). In the game the 0x14ECB0 chain is not aligned (14ECB0's frame
   parity is off), so the harness must not align it. Recipe: wrap CVec4-returning calls of the driver
   in a static noinline helper. Probably also explains the wave-3 open question (0x44EF0 rewrite
   moving 0x44E10 Alloc's type from EBX to the stack) and maybe 0x3A740 rotate DL vs BL.
2. A register-forwarded param at two call sites is copied (R3a): two Emit calls -> this=ECX + mov
   esi,ecx; one call -> this arrives in ESI. The game's two identical tails are one call after an
   inlined CVec4-returning helper (tail duplication). Experiments build/agent_esc1/e2/t4.cpp,t5.cpp.
   Scan: no game function forwards ESI at two real call sites (scan_fwd.py).
3. CQuatPos::ToMatrix (0x13E50) is a plain function, not a header inline: all 17 game call sites call
   it; header-inline it was inlined into small callers (0x162A30, 0x1C8A60). CQuat::ToMatrix (0x13D10)
   is never inlined in the game either (SQRT2 0x3A34B8 only read by 0x11D90/0x11E50/0x13D10 and 2
   unrelated functions) but making it plain cost the 0x13E50 match (this moves EAX->EDX because our
   NONMATCHING 0x13D10 clobbers less, R6), so it stays inline for now.
4. Stand-in recipes: float in XMM3 = copy the original's vector shape (0x1632E0); callee-pop with only
   EDX + stack args (ECX unread) = pinned __fastcall with dummy first param (0x175570); last pushed
   arg = first stack param (0x162F60 order (ctl, s, pos)).

New matching rules (one line each in docs/RULES.md)
- Aligned frame anywhere up the chain -> alignment mode -> direct EBX param re-homed on the stack; keep CVec4 temps out of HarnessEntry.
- Param forwarded from two call sites arrives in ECX/EAX and is copied; two identical tails = one call tail-duplicated.
- A helper with no inlined copy anywhere in the game was a plain function (CQuatPos::ToMatrix).
- `CMatrix m; m = f();` reads the returned EAX; `CMatrix m = f();` reads the local.
- XMM3 float stand-in shape; pinned __fastcall for EDX-only callee-pop; push order gives arg order.

Shared header / file changes (no match lost, see comparison at the end)
- include/core/matrix.h: CQuatPos::ToMatrix is now a declaration; body in src/app/app_001.cpp (under
  its FUNCTION annotation). New harness files linking it: harness/camera/cameratuning.app001.cpp,
  harness/assets/assets_004.app001.cpp, harness/assets/assets_005.app001.cpp,
  harness/cg1/render2d/movieplayer.app001.cpp. Any NEW harness whose target calls CQuatPos::ToMatrix
  needs the same one-line file (or an unresolved external).
- include/audio/trackaudio.h: added CTrackAudio::Func_14ECB0(const CVec4 *pos, float t) (this=EAX,
  pos=EBX, t=XMM0). include/physics/partfx.h: removed the free TrackAudioPlayAt declaration.
- include/camera/cameratuning.h: Emit(ctl, s, pos) order; KeyLookup(unsigned short hint, unsigned id,
  unsigned short *idx, ctx); KeyApply(..., unsigned short idx, float f).
- Drivers: harness/physics/physics_002.driver CallPartPos helper; harness/physics/physics_002.standins.cpp
  member stand-in; harness/camera/cameratuning.drv.cpp (CallVecs helper, PlaceAt/KeyLookup/KeyApply
  stand-ins).

Split corrections: none.

Merge items for header owners
- config/symbols.csv row 0x14ECB0 "TrackAudioPlayAt" should be renamed CTrackAudio::Func_14ECB0
  ("this=eax pos=ebx t=xmm0"); 0x162EF0/0x162A30 rows: status matched.
- CQuat::ToMatrix (0x13D10) should become a plain function too once 0x13D10 matches (re-test 0x13E50).
- audio_015 0x14C880's note ("game calls CQuat::ToMatrix out of line") is the same cause as item 3.
- assets_004 0x156D50 / assets_005 0x156F20 now call 0x13E50 out of line, like the game.

Proposed config/symbols.csv rows
0x00162F60,Emit,func,"ctl=esi s,pos=stack caller-pop",likely,disasm,camera shot emit; writes a CMatrix at ctl (rows from 0x3F8110..); placeholder name
0x00162A90,PlaceAt,func,"p=eax pos=ecx a,b=stack caller-pop",likely,disasm,calls 0x13E50; placeholder name
0x00175570,KeyLookup,func,"id=edx idx(ushort*),ctx=stack ret 8; ecx unread",likely,disasm,reads/writes *idx as a word; placeholder name
0x00173790,CKeyHandle::Score,func,"this=ecx idx=eax(ushort) ctx=stack ret 4",likely,disasm,returns float xmm0; placeholder name
0x001632E0,KeyApply,func,"h=eax f=xmm3 arg,ctx,idx(ushort)=stack caller-pop",likely,disasm,two lerps between g_pickupState[4] points; aligned frame; placeholder name

Regression check (full progress.py, build/esc1_before_full.json vs build/esc1_after_full.json)
- Before: 1293 matched / 1732 attempted; after: 1306 / 1747 (other agents worked concurrently).
- No match lost to esc1. The only "lost" entries are net/net_014.cpp, absent from the after JSON because
  another agent was rewriting it mid-run (src/net/net_014.cpp touched 16:12); re-run alone: 9/12 (was 6/8).
- Gained from esc1: camera 0x162A30 (after the before-snapshot; 0x162EF0 and the three physics
  functions were already in the snapshot): physics_002 4/7 -> 7/7, cameratuning 4/9 -> 6/9 vs the
  n2_phys/n1_cam text baselines (build/esc1_before_phys.txt, build/esc1_before_cam.txt).
- Checked TUs touched by the matrix.h change: app_001 6/7, assets_004 0/1, assets_005 0/1,
  movieplayer 0/2, ai_018 1/3, audio_015 9/15, race_002 2/2 (all unchanged).
- ltcgfull: runs; 3 compile failures are other agents' untracked files (common/conv.h include).

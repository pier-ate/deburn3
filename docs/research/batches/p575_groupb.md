p575_groupb: final-link group B, another round

Links: build/finallink_p575 (baseline, tree at start) and build/finallink_p575b (after the three edits below). Classification by
tools/finalclass.py (tsv: build/agent_p575_fc.tsv, build/agent_p575b_fc.tsv). Per-function comparison: build/agent_p575/cmplink.py.

COUNTS (finalclass, whole link)
  before: A 679 fns / 174,672 B ; B 195 fns / 60,208 B (B0 3 / 1,072 B)
  after : A 679 fns / 174,672 B ; B 193 fns / 59,536 B (B0 2 /   608 B)
  per function (finaldiff.json states, p575 -> p575b): 2 better, 0 worse.
  crosstab MATCH: identical 506 -> 507, masked-equal 1200 -> 1202, differs 874 -> 872.

FIXES (one new rule, 3 examples; no function body changed)
  RULE p575 "static inline helper left out of line by the whole-program inliner": a `static inline` helper that the
  original has inlined at every call site stays a real function in the final link (LTCG budget; in a harness the module is
  small and it is inlined, esc59 group 3). Symptom in the diff: ours has `mov eax,edi / mov ecx,imm / push esi / call ext X`
  (or `lea edi,[..]; call X`) where the original has the body inline; X is a static function of the same TU that is NOT
  in src_va.csv (build/agent_p575/helpers.py lists the 1303 survivors of the map; helpercalls.py lists which differing
  functions call one). Fix: `static __forceinline`. Check the TU harness count (unchanged in all three).
  1. 0x15D170 CFlowTimer::Apply (src/camera/C_vt_003AA0C4.cpp, CopyPose: first two of four calls inlined, the +0xB0 and
     +0x100 copies were calls). B0 root: differs -> IDENTICAL in the link. TU 5/7 MATCH before and after.
  2. 0x14CDF0 CTrackAudio::Func_14CDF0 (src/audio/audio_015.cpp, ReleaseStream, called twice). differs -> masked-equal.
     TU audio_015 20/48 before and after.
  3. src/assets/assets_010.cpp CourseOf (0x1579A0 IsOnCourse, 0x157A60 GetCourse): the original inlines it, ours called
     it. Both functions are class A (callees 0x1AEAA0/0x1AECC0 are blob-code-called), so their state did not change in the
     link; the edit removes the out-of-line call. TU 3/4 before and after.
  Not applied (no evidence in a differing function): other `static inline` survivors (FeReleaseVoice, EventCarClass,
  InVehicleList, AutosaveBackToAsk, CopyResourceImage, CarLengthParam, FrameHold, SidePlane, BlendKeysInline, RegisterInt);
  list from build/agent_p575/inlinehelpers.py. Each is worth a look when its callers show up as B/A with a `call` where
  the game has an inline body.

NEW RECURRING CAUSES FOUND, NOT FIXED (with evidence)
  a) EBX parameter of FindState 0x1B4260 (ret 8 + this in EBX in the game; all-stack ret 0xC in ours) takes 10+ B functions
     with it (0x18810 0x18880 0x189C0 0x18AC0 0x22660 0x22EF0 0x24800 0x268D0 0x2D270 0x2DB60 0x1A4260 ... diffnb=0x1B4260).
     Bisect (build/agent_esc57/objbisect.py FindState ebx cg1__fs__statemachine.obj): minimal set loadscreen.obj +
     statemachine.obj + feloadtask.obj. Cause (esc57): CFeObject::Func_636D0 (src/frontend/loadscreen.cpp:710, the fade
     update, this=g_feFade) holds `CVec2 scale(sx, sy)`; it calls CStateMachine::SetState (feloadtask.cpp, line 820 of
     loadscreen.cpp) which calls FindState, so FindState's EBX goes to the stack. The game's 636D0 has the aligned frame
     too, so the aligned object there is probably a double (CONV_ALIGN_NEED) plus plain float stores, or the SetState
     call needs an esc44 `static __forceinline` wrapper. NOT TRIED: src/frontend/loadscreen.cpp had uncommitted edits by
     another agent (esc62, mtime 05:06), so I left it. Highest-value next fix (about 10 functions). Same loop also holds
     0x63590 (Func_63590, line ~1149, CVec2 scale).
  b) SetRaceResult 0x197750 keeps stdcall (ret 8, both on stack) in the link; the game has result=EAX, progress on the
     stack (ret 4). It is a B function and takes OnRacerResult 0x24940/0x27CC0/0x2BFE0 with it (and 0x27250 = draft). Its
     six call sites are all in src functions, and an all-src ltcgfull link (stale objs, 01:50) DOES give EAX
     (objbisect did not reproduce), so the cause is link-only: something in the real link (blob/data context or a
     recently edited TU) blocks LTCG's convention change. Not found.
  c) BreakerScale 0x17DCA0 / BreakerKind 0x17DC40 / BreakerPlayedCount 0x17DEB0 (C_vt_003B122C.cpp): game has 3 register
     params (EAX ECX EDX), ours EAX ECX + one stack. All callers are drafts (HandleJoinInfo 0xFDBA0, ProgressReplayHook
     0x198390, FeFindRowSprite 0xE5B90 - harness differs), none shows an aligned frame; ltcgfull all-src does not
     reproduce. Probably a draft's call-site shape (R11/esc58 group 2): try esc44 wrappers in the drafts.
  d) Slot0 virtuals with `and esp,-8; push ecx` (0x79320 C_vt_003AC0F8, 0x8CDB0 C_vt_003ABF1C, 0xB2820 C_vt_003ABE84,
     0xB0A30 C_vt_003ABF9C, also 0x2D9F0/0x2DAB0 CTournament): the frame is gone in the link (ours starts with
     `cmp [g_feScreenPhase],5`), harness MATCH. In the harness the frame comes from stand-in callees with ALIGN_NEED
     (provider rule R7b: >= 4 W among itself + callees); the real callees in the link are not W. The original's W
     callees are the real bodies below, so the real bodies need a W somewhere (CONV_ALIGN_NEED in the real callee
     TUs), or the Slot0 needs CONV_ALIGN_OBJ. Not tried (it risks the callees' own matches; do it with a full link).
  e) Hoisted global loads (p573 rule) remain for 0x1A3970 (g 0x5D1759, trafficmodels.cpp, M by another agent), 0x1A9040
     EnterLink (traffic_004: g_trafficRandom Int: ours loads word [+2] first, game loads [+0] first - scheduling, not a
     store/reload escape), 0x1BD420, 0x536C0, 0x87BA0, 0xAA240 (need a harness that defines the global).
  f) Data operands (literal vs const object, other globals; esc62's list): 0x1585A0 IsBonusEvent, 0x158AA0 GetCarId,
     0xCDF80/0xCDFC0/0xCE000/0xCE040 (C_vt_003AB5A8: orig reads 0x3973C4.. consts through ECX; ours another object).
  g) 0x1E180 Func_1E180 `ret 4` (game) vs `ret` (ours): the link drops the unused stdcall stack parameter of an __stdcall
     function whose callee 0x1E050 is a draft; not investigated.
  The remaining majority is register-allocation / push order (`push ebx` vs `push esi`), diffnb mostly 0x1B4260 (a) or
  drafts: those are not link causes of their own.

TU COUNTS (build/progress.json, harness --force, before == after)
  camera/C_vt_003AA0C4 5 MATCH of 7 ; audio/audio_015 20/48 ; assets/assets_010 3/4 ; whole tree 2603 matched / 4245 attempted
  (unchanged).

FILES CHANGED (only these)
  src/camera/C_vt_003AA0C4.cpp   (CopyPose: static inline -> static __forceinline)
  src/audio/audio_015.cpp        (ReleaseStream: static inline -> static __forceinline)
  src/assets/assets_010.cpp      (CourseOf: static inline -> static __forceinline)
  build/reports/p575_groupb.txt  (scratch tools/outputs: build/agent_p575/*.py, build/agent_p575*.log/tsv)

Merge items: none (no shared header touched). Proposed symbols.csv rows: none.
Tool notes: finalclass could print "ours calls a non-game static helper" (helpercalls.py does it by matching call targets
against map symbols that are not in src_va.csv; ours VA = map section offset + 0x11000). objbisect.py works on the stale
build/ltcgfull objs, so it does not reproduce link-only causes (SetRaceResult, Breaker*): a fresh `ltcgfull.py` first.
Suggested RULES line: "(p575) A `static inline` helper that the game inlines everywhere but the final link calls (ours
`call ext X` with X a static helper not in src_va.csv; harness MATCH hides it): make it `static __forceinline` (0x15D170
CopyPose -> identical, 0x14CDF0 ReleaseStream, CourseOf)."

p449_mix report (3 functions assigned, 0 matched, 3 attempted, all left as real harness-visible NONMATCHING source)

va | size | status | attempts | note
0x000AF090 | 0x2ea | NONMATCHING | 4 | COnlineScreen3AC094::Func_AF090 (src/frontend/online/C_vt_003AC094.cpp). Frame (sub esp,0x38), loops, ECB60/ED140/UpdateList call order, cell/row stores in game shape. Differs: the three function-scope CVec2 (v0 -1,-1 then 560,240; v1; v2) are scalar-replaced here, the game keeps them in slots +0x18/+0x20/+0x28 and copies v0 into the list via the stack; XMM hoist order (56F230/56F228); zero register.
0x000ECB60 | 0x2ff | NONMATCHING | 3 | C_vt_003AB4A8::Func_ECB60 (src/frontend/widgets/widgets_007.cpp). Convention, frame 0x54, loop body (copy of ECE60's else arm, from index 0 or 1), CarArrow SetImage tail all in game shape. Differs: push esi position (lazy saves), loop-invariant hoisting (k*19, k*38, white, zero), SetImage position temp slots. Return type changed void -> bool (game: mov al,1).
0x00198390 | 0x306 | NONMATCHING | 5 | ProgressReplayHook (src/score/score.cpp). Only the register set-up ORDER of the BreakerKind (game: b,a,state) and BreakerScale (game: mode,a,b) calls differs (ours: state first / b,mode,a); everything else (block layout, hoisted constants, EBX for the PlayedCount state, ECX=ESI reuse) matches. Fix would be reordering the declarations of BreakerKind/BreakerScale (all 4+4 game call sites agree) but that moves their registers; needs pinning by first use. Not done to avoid regressing matched 0x17DC40/0x17DCA0.

New matching rules / observations
- Two inlined copies of a matched helper in one function (BreakerKind with partner 0 -> SoloBreakerKind, BreakerScale -> ScaleInline) are hand-written static __forceinline copies; the called copies stay plain. Mode-from-kind switch: arms in order default, 6, 5, 4 reproduce the game's layout.
- A tail call block shared by two arms (`if (!g_fe) goto swap;` into the else-arm's `{ swap: call }`) reproduces the game's single shared call block; plain per-arm call duplicated the push.
- A stand-in whose single call passes a constant this/state (AwardTotal(this=ECX)) gives `mov ecx,imm`; routing the same address through a `CBreakerState *st = &g_breakerState` local used for both calls gives the game's `mov ecx,esi`.
- EBX param for a stand-in: give the other two locals (loaded from volatile globals) several uses each and the param two; then the param lands in EBX (BreakerPlayedCount).
- harness/tryfn prints the whole TU; the target's diff is the block above its "differs" status line.

Split corrections: none.

Merge items (header owners)
- include/frontend/widgetmgr.h line 80: C_vt_003AB4A8::Func_ECB60 now returns bool (was void). Updated all stand-ins: harness/frontend/screens/{C_vt_003ABF04,screens_021,screens_030}.drv.cpp, harness/frontend/online/C_vt_003AC094.drv.cpp (all return true); callers ignore the result.
- include/frontend/online/screens_C_vt_003AC094.h (owned by this TU): class re-laid out (m_other[7], m_text[7], new CListCell/CListState/m_cellA/m_cellB/m_list/m_c1c/m_440, size 0xC20 unchanged; CheckSize asserts added); added Func_AF090, g_fe_56F228, g_fontSmall decls. The earlier merge item (screenmgr.h: typedef COnlineScreen3AC094 C_vt_003AC094) still stands.
- src/score/score.cpp ISessionReplay: V39 renamed IsLinked() and made bool (file-local class).
- New harness file harness/score/score.p449.cpp (stand-ins for BreakerSlotShare, CBreakerState::AwardTotal, BreakerKind, BreakerScale, BreakerPlayedCount, g_breakerState, g_fe_5A3759); ProgressReplayHook stand-in removed from harness/score/score.drv.cpp (a TARGET driver call k==86 added). harness/gamemodes/gamemodes_007.drv.cpp keeps its own ProgressReplayHook stand-in (that TU does not include score.cpp).
- harness/frontend/widgets/widgets_007.drv.cpp: EcbCaller/EcbCaller2 + the 0x4A1D70/0x4A34Cx/0x4085xx globals added; harness/frontend/online/C_vt_003AC094.drv.cpp rewritten (widget mgr storage, stand-ins for ED140/ECB60/DrawFeCellFitB/FeDrawCellText).

Proposed config/symbols.csv rows
0x000AF090,COnlineScreen3AC094::Func_AF090,function,thiscall-esi,medium,p449_mix,builds the 7-row list layout (CListState at +0xAB0) and shows it; calls ED140/ECB60/UpdateList
0x000ECB60,C_vt_003AB4A8::Func_ECB60,function,stdcall-this-stack,medium,p449_mix,list text box with bar sprites per line and optional CarArrow arrows; a=EAX(arrows) size=ECX; returns true
0x004A1D70,g_fe_4A1D70,data,,medium,p449_mix,int: arrows wanted by the last Func_ECB60
0x0056F228,g_fe_56F228,data,,medium,p449_mix,float: text cell height of the online list rows
0x004D6188,g_fontSmall,data,,medium,p449_mix,CFont* small font (already named in several src files)
0x004085A8,g_fe_4085A8,data,,medium,p449_mix,CVec2 (24,12) arrow size
0x004085C0,g_fe_4085C0,data,,medium,p449_mix,CVec2 (0.3125,0) arrow uv1 (also 0x4085B0)
(0x4A34C0 pivot, 0x4A34C8 uv0, 0x4085A0 pivot, 0x4085B8 uv0 are CVec2 zeros used by the ECB60 arrows)

Context pack gaps
- Pack gave no disassembly beyond ~60 lines; had to run xbedis for 0xAF1C1.. and 0x198390's tail (fine) and for ECB60's loop (0xECC48+).
- ctxpack listed ECB60 params by register only; the SetupAnchoredRect arg mapping (size=EAX, pivot=ECX, data, anchor, colour) had to be read from include/frontend/feicons.h.
- tryfn prints the whole TU's diffs, not just the requested function; a "symbol not found" appears when the FUNCTION line's mangled name is wrong (real names are in build/harness/<tu>/case.map, e.g. the bool-returning ECB60 mangles as ...QAE_NHPAX00_NPBX2@Z).
- gamemodes_007 harness keeps a separate ProgressReplayHook stand-in (not affected).

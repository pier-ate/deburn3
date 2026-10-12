p551_promote report

va       | draft                         | outcome
0x1A7600 | Mvp_TrafficPlace_1A7600       | DONE: the real CTrafficDriver::InitalisePosition (MATCH, same file, line ~127) is the one definition; the unused static MVP copy was deleted (it had no callers). TU 3/8 before and after.
0x041480 | FeViewPassA                   | kept B3_MVP. Re-tested harness-visible with the harness stand-in removed: water 7/20 -> 6/20, costs FeViewDrawPasses 0x42AD0 (call ext 0x41480 differs: the draft takes the record in ECX, the game EBX; loop form vs the game's unrolled frame 0x2d8). Not tuned further. Reverted (files unchanged).
0x18C940 | Func_18C940                   | kept B3_MVP. Not re-run; the existing in-source note (10 diff lines when enabled, costs 0x18E2A0 FindFreeRoadNode/IsRacerIdFree EBX id) is still the evidence. vehiclemodel 21/34 unchanged.
0x0F96F0 | DrawFeQuad                    | kept B3_MVP, costs DrawFeQuadIcon90/92 (0xF9650/0xF96A0). Harness-visible with a Draw2DColouredVerts stand-in the body reached frame 0x90 and the same instruction mix (CVec4 scale locals) but takes quad=ECX / ctx=EAX (game: quad=EAX, ctx=ECX). Tried (4 runs): original shape, CVec4 scale locals (1,1,1,ctx[4/5]) multiplied in, quad loads before ctx loads, colour copy instead of reference (worse, frame 0x9c). TU 2/3 -> 2/3 after revert.
0x1839E0 | FxUpdate_1839E0              | harness-visible NONMATCHING (corona 13/54 before and after). Moved out of B3_MVP: the struct/extern decls and a FxCarEffects185360 forward declaration now sit above the #ifdef; the other drafts (0x185360, 0x187E40, 0x1871E0) stay MVP. Harness: stand-in FxCarEffects185360 (car=EBX via a volatile-pair trick, fx and player on the stack), globals g_fxCueSlots/g_fxCueSlotCount/g_fxHitSlots/g_fxHitSlotCount/g_fxBurstReqs, and a FxUpdate_1839E0(&g_fx) call in HarnessEntry. Differs: register homes (game keeps fx only in its stack argument slot, count in a stack slot, car=EBX loaded per case, hit slot pointer in EBP; ours holds fx in a volatile local, count and car in registers) and the jump-table/branch displacements. Tried: fx register param, CONV_STACK(fx), volatile fx local (kept; a `CCoronaFx *volatile fx` parameter changes the mangled name and breaks linking).
0x19F1C0 | CTrafficCar::Advance          | kept B3_MVP, NOT retried: RULES (match_m14) records that any body here moves UpdateLaneLink 0x1A0B00's registers (offset=EDX/car=ESI -> stack/ECX), costing its match. trafficmodels 31/66 unchanged.
0x1AA720 | CEntityMgr::Func_1AA720       | kept B3_MVP, NOT attempted: it needs ~14 stand-ins for undecompiled callees (TrafficUpdate_1A20F0, EntityBankUpdate_110AF0, ContactTableUpdate_17AAC0, EntityBankPost_111850, UpdateRaceResults, CWorldEnv::Update, CTexAnimator::Update, CEnvironment::Update, GetPads, CFlowRecord::Func_164FB0, FxCrashUpdate, ...) and sits in a larger MVP block with the 0x1AE340/0x1891F0 drafts. entitymgr 24/39 unchanged.
0x052AB0 | CHud::Setup                   | kept B3_MVP, NOT re-run (the in-source note records it, esc28/m10): any Setup body, even dead, makes LTCG put `player` of the CHudWidget3AB32C/CCrashBreakerWidget/CStrikeWidget::Init stand-ins on the stack, and ResetView 0x538B0 loses its `and esp,-8`: costs 0x53300, 0x53420, 0x538B0. hud_009 12/16 unchanged.
0x0C3E90 | C_vt_003AB518::Func_C3E90     | kept B3_MVP, costs FeCentreNodes 0xC40C0 (re-tested: removed the guards and the harness `#ifndef B3_MVP` stand-in, added stand-ins for g_feFade, g_feIconUVs, g_textBank, g_fe_46465C, g_feCameraTarget, g_c518Colours, fe_setimage.h SetImage + a Draw2DSprite stand-in; it built, TU 4/9 -> 3/9 with DRIFT on 0xC40C0). Reverted to 4/9. Note for a future try: the stand-in set above builds; the unsolved part is FeCentreNodes' `and esp,-8`.
0x0F6B40 | BuildFeTextRects              | harness-visible NONMATCHING (frontend/render/render_004: 0/6 before and after; render/render_004 4/5 unchanged). Moved out of B3_MVP (block closed before it and reopened after it; FeFindGlyph moved above the block). CONVENTION CORRECTION: both params are on the stack (convprobe stack[+4,+8], caller-pop), not spr=EAX; CONV_STACK on both. Harness: g_2dCorners/g_2dUVs[508] definitions and a CallRects noinline caller in render_004.drv.cpp. Differs: game has no `and esp,-8` (frame 0x44; ours 0x2c + realign), spr in EBX and the glyph/loop floats in stack slots, ours in XMM registers; the font-scale CVec2 prologue (`CVec2 sc; CVec2 sc2 = sc;`) has the game's shape. Tried 3.
0x0FC710 | CNetSession::Func_FC710       | kept B3_MVP, NOT attempted: the MVP "draft" is only the phase test plus a trap (NetSession_FC710_InGame); the 0x278-byte real body (XNet/voice calls 0x242740/0x242770/0x242760/0x242750, clock-sync wrap compares, 0x1B7EF0, 0x2159B0, 0x101C90, vtable slot +8 of +0x937C, 0x212910/0x211690) was beyond the budget. netsession 14/24 unchanged.

TU counts (before / after): traffic_003 3/8 / 3/8; water 7/20 / 7/20; vehiclemodel 21/34 / 21/34; frontend render_008 2/3 / 2/3 (render/render_008 3/3); corona 13/54 / 13/54; trafficmodels 31/66 / 31/66; entitymgr 24/39 / 24/39; hud_009 12/16 / 12/16; C_vt_003AB518 4/9 / 4/9; frontend render_004 0/6 / 0/6 (render/render_004 4/5); netsession 14/24 / 14/24. All re-run with --force at the end; no DRIFT.

Files changed:
 src/traffic/traffic_003.cpp (MVP copy of 0x1A7600 deleted)
 src/physics/corona.cpp (FxUpdate_1839E0 harness-visible; decls above #ifdef)
 harness/physics/corona.drv.cpp (stand-in, globals, FxUpdate call)
 src/frontend/render/render_004.cpp (BuildFeTextRects harness-visible)
 harness/frontend/render/render_004.drv.cpp (g_2dCorners/g_2dUVs, CallRects)
 Tried and reverted to the original state (net unchanged): src/render/water.cpp, harness/render/water.drv.cpp, src/frontend/render/render_008.cpp, harness/frontend/render/render_008.drv.cpp (include lines added to the drv: core/conv.h, cg1/twod.h; harmless), src/frontend/widgets/C_vt_003AB518.cpp, harness/frontend/widgets/C_vt_003AB518.drv.cpp (comment added).

New rules:
 - A `T *volatile p` PARAMETER changes the mangled name of the function in VC 7.1 (the driver's declaration then fails to link); use a volatile local alias of an unvolatile parameter.
 - An EBX-direct stand-in (car=EBX): keep two volatile-loaded ints live across the call plus the parameter itself used after the call; a plain `g = (int)car; g_fp();` takes the parameter in EAX.
 - ctxpack/mvp_drafts note "spr=EAX" can be wrong: BuildFeTextRects's annotation said spr=EAX; convprobe says both on the stack.

Split corrections: none.
Merge items: none (no shared header touched).
symbols.csv rows: none new.
Pack gaps: no ctxpack existed for this batch; each draft's callee list and the harness driver's targets had to be found by hand (grep + convprobe).

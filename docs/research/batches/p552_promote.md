p552_promote report

va       | draft                          | outcome
0x068620 | C_vt_003AC1C0::OnMessage       | harness-visible NONMATCHING (new TU frontend/flow/C_vt_003AC1C0: no .text -> 0/1). New harness/frontend/flow/C_vt_003AC1C0.drv.cpp (+ stand-ins for FeProfile* callees, g_saveFlow/g_menuFlow/g_screenMgr/g_widgetMgr storage, flow_013.state.cpp for SetState). Body restructured as switch(msg){RESULT, UPDATE, ENTER} and the key cases as one call each in the game's layout order: dispatch, SetState, state-0x31 cases all match; the only diff left is the argument load order of FeProfileMenuKey (game: mov eax,K then mov ecx,screen; ours ecx first; the header declares (key, screen) and I may not change it). 4 runs.
0x076740 | C_vt_003ABE1C::Slot0           | MATCH (new TU frontend/screens/cheats: no .text -> 1/1). New harness/frontend/screens/cheats.drv.cpp (screen_standins.h SS_GLOBALS/FADE/PLAY/F1160 + the real game_001/002/app_006 input bodies, as C_vt_003ABE2C's driver). Source changes: `char en = cond ? true : false; enabled = en != 0;` (gives mov al,1 / test al,al / setne al) and m_b38 stored before `int pos = m_list.pos` load. 4 runs. B3_MVP gate removed (Slot1 empty body too).
0x077DC0 | Func_77DC0                     | harness-visible NONMATCHING (new TU frontend/screens/screens_011: 0/1). New harness/frontend/screens/screens_011.drv.cpp + screens_011.music.cpp (includes ../flow/flow_013.music.cpp). Source: CONV_STACK(mgr) (game keeps mgr in the stack slot), straight-line item/help stores with g_textBank reloaded each time (macro MAIN_MENU_ITEM), driver escape array for g_textBank/g_feCurrentScreen/flags. Left: register allocation (game keeps a shared zero in EBX and mgr in EAX/reloads; ours keeps mgr in EBX). 4 runs.
0x0F29B0 | DrawFeMenuText (render_003)    | harness-visible NONMATCHING (new TU frontend/render/render_003: 0/1, 270 diff lines, not tuned). The draft file holds only this function. New harness/frontend/render/render_003.drv.cpp (render_007-style stand-ins: Draw2DPoly, FeTextRectsA spr=EAX/ctx stack, Set2DTextureOutOfLine ESI, Flush2D, g_2d* globals, g_feMenuPulseColour). 1 run.
0x0F0EA0 | C_vt_003AB558::Setup           | harness-visible NONMATCHING (widgets/C_vt_003AB558: 4/8 before and after). B3_MVP block now starts after Setup (it still holds the slide/fade helpers and Slot0 0xF1410). Driver: removed the Setup stand-in, added stand-ins CFeNode::AddChild (this=EDX), CFeTexDict::Alloc (layer=EAX, parent stack), g_feTextureId, include cg1/fenode.h. ~70 diff lines, not tuned. 2 runs.
0x044170 | DrawSparkList                  | kept B3_MVP, NOT retried: the existing in-source notes (render_020.cpp) record that it cannot link next to the real d3d8ltcg.lib without regressing DrawSparks 0x43020 (D3DDevice_BeginPush inlined; frame 0x84 vs 0x98). render_020 2/4 unchanged.
0x120BA0 | InitCrashRecord                | harness-visible NONMATCHING (vehicle/surfaces: 15/36 before and after). Source: B3_MVP gate removed, struct decls kept. Driver: replaced the InitCrashRecord stand-in with stand-ins CopySnapshot (src=EAX,dst=ECX), CVehicle::Func_109BB0 (this=EAX), CVehicle::Func_122830 (this=ESI, stack args, ALIGN_NEED), SetTrafficAudioParams (car=EAX, params=ECX), g_vehicleStatsBytes[0xB0*40]. ~46 diff lines, not tuned. 1 run.
0x01AF70 | Profile_1AF70                  | harness-visible NONMATCHING (profile_001: 35/47 before and after). Gate removed; driver stand-in `Profile_1AF70` deleted, added CTextBank *g_textBank + escape. 60 diff lines: the game clears 0x330-0x380 and 0x433-0x451 with unrolled dword stores from one zero register; ours memset/rep stos. 1 run.
0x16E5E0 | CB3AIAvoidanceMap::AddBox      | kept B3_MVP. Harness-visible (stand-in removed, CONV_STACK on the six args) it builds and differs only by frame size (0x68 vs 0x58) but costs CheckTraffic 0x16EA40 its match (loop counter ESI instead of EDI; ai_014 8/20 -> 7/20). Reverted to 8/20; the stand-in comment and the source annotation record it.

TU counts (before / after):
 frontend/flow/C_vt_003AC1C0   no .text / 0/1
 frontend/screens/cheats       no .text / 1/1
 frontend/screens/screens_011  no .text / 0/1
 frontend/render/render_003    no .text / 0/1
 widgets/C_vt_003AB558         4/8 / 4/8
 vehicle/surfaces              15/36 / 15/36
 profile/profile_001           35/47 / 35/47
 ai/ai_014                     8/20 / 8/20
 render/render_020             2/4 / 2/4

Files changed:
 src/frontend/flow/C_vt_003AC1C0.cpp, src/frontend/screens/cheats.cpp, src/frontend/screens/screens_011.cpp, src/frontend/render/render_003.cpp,
 src/frontend/widgets/C_vt_003AB558.cpp, src/vehicle/surfaces.cpp, src/profile/profile_001.cpp, src/ai/ai_014.cpp (annotation + #if restored)
 harness/vehicle/surfaces.drv.cpp, harness/profile/profile_001.drv.cpp, harness/frontend/widgets/C_vt_003AB558.drv.cpp, harness/ai/ai_014.drv.cpp (comment only)
 NEW: harness/frontend/flow/C_vt_003AC1C0.drv.cpp, harness/frontend/screens/cheats.drv.cpp, harness/frontend/screens/screens_011.drv.cpp,
      harness/frontend/screens/screens_011.music.cpp, harness/frontend/render/render_003.drv.cpp
 scratch: build/batch_p552a.json, build/ctxpack_p552a.md

New matching rules:
 - A zero-extended bool store `enabled = (a || b) ? 1 : 0` that the game builds as `mov al,1 / xor al,al / test al,al / setne al / mov [m],al` = `char en = cond ? true : false; item.enabled = en != 0;` (0x76740).
 - A load of a field the game does AFTER a byte store to a global (`mov [g_b38],al` then `mov eax,[this+list]`) = write the store first in source (0x76740).
 - A callee's text-bank pointer reloaded for every string (`mov esi,[g_textBank]; mov esi,[esi+0xC]; ...` straight-line) = no local `strings` pointer plus a driver escape entry for g_textBank (0x77DC0).
 - A function whose own stack parameter the game keeps in [ebp+8] (no register home) needs CONV_STACK on it in the harness: a free __stdcall function called from the driver otherwise gets the argument in EAX (0x77DC0).
 - Registered messages dispatched as `sub eax,3 / je / dec eax / je / dec eax / jne` = `switch (msg)` with case order RESULT, UPDATE, ENTER; the layout of case bodies follows source order (0x68620).
 - A real AddBox body (0x16E5E0) moves CheckTraffic 0x16EA40's loop counter EDI->ESI: any promotion needs a way to keep the callee's clobber set like the stand-in.

Split corrections: none.

Merge items: none (no shared header changed).

Proposed symbols.csv rows: none.

Pack gaps:
 - tools/harness.py takes a case file, not a TU name (the pack's "whole TU" run: line prints `harness.py frontend/flow/C_vt_003AC1C0 harness/...drv.cpp` which fails; tools/tryfn.py <va> is what works).
 - the pack gave a batch-listed size for 0x68620 (0x360) that differs from the real one (0x2a3); sizes in my batch json were guesses.
 - for a no-harness TU the pack does not suggest the sibling drivers to copy (C_vt_003AC1EC for flows, C_vt_003ABE2C for screens, render_007 for draw callbacks); I found them by grep.

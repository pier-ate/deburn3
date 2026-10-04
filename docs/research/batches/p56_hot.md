p56_hot report
va | size | status | attempts | note
0x000B03B0 | 0xab | NONMATCHING | 3 | State3. Only diff: orig has no alignment pad (no push ecx; edi popped right after Poll, ecx = imm for CCC90); ours pads because the shared W CCC90 stand-in makes it NEED. Making CCC90 non-W fixes State3's pad but breaks Slot0/OnlineSetLeavePrompt (the orig needs it W there). Stand-in State3 removed from drv; TU still 5/6.
0x001A0600 | 0xee | NONMATCHING | 3 | CTrafficRoute::Clear (now bool, returns true). this arrives in ECX instead of EAX so all regs differ; orig hoists g_laneCars into EBP at entry. Tried CTrafficRoute/CTrafficCar field views, peeled last-slot loop, result used/unused. Header changed void->bool; the two stand-ins (traffic_003/004 drv) updated.
0x0008A940 | 0xf5 | MATCH | 4 | COnlineScreen3ABF84::PollPrompts (decl added to screens_C_vt_003ABF84.h). Pointer locals c,d,b declared in that order fixed the lea registers. TU 7/10 (was 6/9).
0x00088380 | 0x108 | NONMATCHING | 4 | CMaskScreenView::PromptCountdown. Only diff: tail-call block scheduling (orig `mov eax,0x550da0` before `pop edi`). Tried branch order, prompt pointer local. Candidate for the permuter.
0x00021790 | 0x10c | not-attempted | 0 | Out of tool budget. this=EBX is the game-state object (+0x706c CInput, +0x7bfc dvd device ptr, +0x2E1F8 state, +0x2E1E8); needs an owner struct, g_dvdDevice/files/g_soundMgr decls, stand-ins for 0x1F56A0/0x1F56B0/0x2423E0 (non-LTCG), CInput::InitDevices/ResetMenus, CDvdDevice::Init, CFileDevice::Init, CSoundMgr::Init (real callees are includable).

New rules
- A shared stand-in that is W (aligned CVec2 local) for a callee decides NEED for every caller: if the orig caller has no pad, the stand-in is not W in that call chain, but another matching function may require it (State3 vs PollPrompt/OnlineSetLeavePrompt).
- Local pointer variables declared in the order c,d,b (Func_ECB60 args) set the lea register allocation for stack-arg pushes (0x8A940).
- tryfn.py prints a diff block BEFORE the function's header line "0x... name: differs"; the diff above a line belongs to the next header.

Split corrections: none.

Merge items
- include/traffic/trafficcar.h: CTrafficRoute::Clear changed void -> bool (stand-ins in harness/traffic/traffic_003.drv.cpp and traffic_004.drv.cpp updated).
- include/frontend/online/screens_C_vt_003ABF84.h: added COnlineScreen3ABF84::PollPrompts().
- include/frontend/screens_026.h: added CMaskScreenView::PromptCountdown().
- include/frontend/widgetmgr.h: added C_vt_003AB5A0::Func_CD190(const unsigned short*) (0xCD190, this=EAX, text=EDX, not decompiled).
- src/frontend/screens/screens_026.cpp now includes audio/soundmgr.h and frontend/online/screens_C_vt_003ABF04.h.

symbols.csv rows
0x0008A940,COnlineScreen3ABF84::PollPrompts,function,custom(eax=this),medium,p56_hot,polls the widget prompt; answer 5 restores mask, 4 leaves
0x00088380,CMaskScreenView::PromptCountdown,function,custom(eax=this),medium,p56_hot,countdown prompt
0x000CD190,C_vt_003AB5A0::Func_CD190,function,custom(eax=this edx=text),low,p56_hot,prompt text update (not decompiled)

Pack gaps: none of the callee-symbol decls for 0xCD190/0x1F56A0/0x1F56B0/0x2423E0 existed; the pack did not say which class owns 0x88380 and 0x8A940 (found by reading the TU headers).

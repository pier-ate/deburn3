p59_hot report
va | size | status | attempts | note
0x0007E960 | 0xb2 | MATCH | 1 | C_vt_003ABE5C::Activate, now bool (mov al,1); header + flow stand-in (harness/frontend/flow/C_vt_003AC114.drv.cpp) updated
0x0008AFF0 | 0xb7 | NONMATCHING | 6 | BoardShow2: game places the host==local compare block after the common tail (cmp/je to shared Mark call, else jmp); ours inline with sete-free layout but different block order
0x0008AA40 | 0x10c | MATCH | 1 | COnlineScreen3ABF84::PollPromptsReady (new name)
0x0008AB50 | 0x113 | NONMATCHING | 5 | COnlineScreen3ABF84::PollCountdown; only lea of this+8 goes via ECX not EDX (same as ResetDetail 0x8B180); permuter candidate
0x00086C60 | 0xf9 | MATCH | 4 | C_vt_003ABEEC::Slot0 (jump table; harness window may stop at the table). Cases in label order 6,1,0,2/3,4,5

New matching rules
- Switch cases whose blocks sit in the order 6,1,0,2,3,4,5 in the binary: write the labels in that order (jump table index order irrelevant).
- Stand-in for an ESI `this` callee: use `this` twice after two opaque calls and no other local (a pointer local steals ESI and `this` goes to EDI).
- Several screens inline the (Func_ECB60 reset block) with lea eax/edx/ecx ordering that we cannot reproduce in 0x8AB50/0x8B180; PollPrompts 0x8A940 and 0x8AA40 match with the same code.

Split corrections: 0x86C60 is 0xf9 bytes (ends 0x86D59), as ctxpack said; the jump table at 0x86D5C follows.

Merge items (include/)
- include/frontend/screenmgr.h: C_vt_003ABE5C::Activate changed void -> bool (every definer updated: flow/C_vt_003AC114.drv.cpp); added C_vt_003ABEEC::Func_86800/Func_86910/Func_86A20 and free Func_863F0(COnlinePlayerInput*, C_vt_003ABEEC*) + forward decls.
- include/frontend/online/screens_C_vt_003ABF84.h: added COnlineScreen3ABF84::PollPromptsReady (0x8AA40) and PollCountdown (0x8AB50).
- BoardShow2 stand-in removed from harness/frontend/screens/C_vt_003ABF04.drv.cpp (defined in src now); added stand-ins MarkPlayersPending/4, Func_CD190, g_audio4AE1FC, SS_SETPROMPT there.

symbols.csv rows
0x0008AA40,COnlineScreen3ABF84::PollPromptsReady,function,custom(this=EAX),medium,p59_hot,answer 4 starts the 20 s countdown prompt
0x0008AB50,COnlineScreen3ABF84::PollCountdown,function,custom(this=EAX),medium,p59_hot,countdown prompt; tail-jumps MarkPlayersPending4/BoardShow2/Func_CD190
0x00086800,C_vt_003ABEEC::Func_86800,function,stdcall(this on stack),low,p59_hot,Slot0 case 1 (undecompiled)
0x00086910,C_vt_003ABEEC::Func_86910,function,stdcall(this on stack),low,p59_hot,Slot0 case 0 (undecompiled)
0x00086A20,C_vt_003ABEEC::Func_86A20,function,custom(this=ESI),low,p59_hot,Slot0 cases 2/3 (undecompiled)
0x000863F0,Func_863F0,function,custom(player=EAX screen=ECX),low,p59_hot,Slot0 case 6 (undecompiled)

Context pack gaps
- g_fe_4D537C was listed as "no decl" but include/game/raceobj.h has g_race.feLocalPlayer.
- g_onlineActivePlayer is an array indexed by player (decl is a scalar); pack didn't say.
- OnlineIsController() inline exists but the game's BoardShow2 is an open-coded variant (no sete).
- tools/variants.py needs the TU as frontend/screens/<name> (not bare name).

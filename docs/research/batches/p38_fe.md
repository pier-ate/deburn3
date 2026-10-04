Batch p38_fe report

va | size | status | attempts | note
0x00085440 | 0x147 | NONMATCHING | 9 | C_vt_003ABFE4::Activate (screens_023). Body and tail identical; only the head differs: game keeps constant 2 in EAX and the cursor word in DX; ours EDX/DI. Declared bool now (returns true).
0x000714a0 | 0x14f | NONMATCHING | 3 | C_vt_003ABFF4::Slot0 (moviegains). 2-byte diff: 64-bit mask hi dword (+0x14) loaded up front into EDI + copied to EAX before push; game loads it after the m_active byte and pushes EDI.
0x00084e20 | 0x165 | NONMATCHING | 5 | C_vt_003AC04C::Func_84E20. Only the two header word stores (+4 then +6 in game, +6 first in ours).
0x000715f0 | 0x19e (batch said 0x1b4) | MATCH | 4 | C_vt_003ABFF4::Slot1. Needs a local SetMode variant (see rules).
0x00084f90 | 0x1d2 | NONMATCHING | 3 | C_vt_003AC04C::Slot0. Layout: toggle block placed last (done), m_backStarted check duplicated per arm but Play body shared (not reproduced).
Counts: 1 matched / 5 attempted / 5 assigned.

New rules
- CMusicPlayer::SetMode (include/audio/musicplayer.h) as written does not match 0x715F0: the game's jump-table default (old mode 0 or > 5) leaves at once, and StopTrack's `m_state == 1` early-out also leaves SetMode entirely (skips the later `m_mode == 4` block). Write: case 1..5: `if (!StopTrack(restarted)) return;` default: return. (local copy SetMusicMode/StopMusicTrack in src/frontend/screens/moviegains.cpp). This may fix the NONMATCHING SetMode users (flow_013, C_vt_003ABEFC, C_vt_003ABED4 Slot1) - untested.
- Pool Free (0x1CE180) is inlined into screen code: hand-write the loop in the caller (matches).
- A widget method passing a flag as `xor edx,edx; cmp al,bl; setne dl; push edx` is the int overload fed `(int)(*(char*)&g_hudShowIcon != 0)`; g_hudShowIcon is read as a non-bool byte there.
- `mov eax,0 / je / test eax,eax / je` around a flags test = 64-bit `(mask & bits) != bits` with bits = 0x10 (hi half folds to 0).

Split corrections
- 0x715F0 ends at 0x7178E (size 0x19E), not 0x1B4; the jump table (5 identical entries) follows at 0x71790.
- 0x84E20..0x85170 range: 0x85170 starts the next screen (C_vt_003AC0E0-like Activate; push ebp / and esp,-8), correct as is. 0x85440 (Activate) was assigned to screens_023, though its class C_vt_003ABFE4's Slot0 is in screens_024 (0x85590).

Merge items for header owners
- include/frontend/screenmgr.h: C_vt_003ABFE4::Activate changed void -> bool (returns true); C_vt_003AC04C::Func_84E20 void -> bool. Stand-ins updated: harness/frontend/flow/flow_013.drv.cpp, harness/frontend/flow/C_vt_003AC174.drv.cpp (both TUs re-checked: flow_013 2/2, C_vt_003AC174 1/1).
- include/audio/musicplayer.h: SetMode: add the default/early-return structure (see rules) once verified on other users.
- screen classes: C_vt_003ABFF4 +4/+8 are CAudioStream * (m_stream4/m_stream8); C_vt_003AC04C +4 CFeListPos/SMenuHeader, +8 and +0x1C SMenuBody; C_vt_003ABFE4 +4 selection word, +8 CFeListPos, +0xC/+0x14 CMenuItem.
- Externs declared locally (no header): g_fe_56C238 (float, menu width 0x56C238), g_fe_3EAFE4 / g_fe_3EAFEC (int tables .data 0x3EAFE4/0x3EAFEC, item records of the 04C menus; need a definition when the data is decompiled), g_fe_572104 already declared elsewhere locally.
- SGameOptions has an unnamed byte at +0x3B (0x4AE1DB, toggled by the 04C screen's first item; accessed via raw offset).

Proposed symbols.csv rows
0x000714A0,C_vt_003ABFF4::Slot0,function,thiscall,medium,p38_fe,movie gains screen idle: resumes/stops the two streams then accept handling
0x000715F0,C_vt_003ABFF4::Slot1,function,thiscall,medium,p38_fe,stops and frees both streams then SetMode(1)
0x00084E20,C_vt_003AC04C::Func_84E20,function,fastcall-eax,medium,p38_fe,options screen activation (this in EAX); returns true
0x00084F90,C_vt_003AC04C::Slot0,function,thiscall,medium,p38_fe,options screen idle input: up/down/toggle/accept/back
0x00085440,C_vt_003ABFE4::Activate,function,fastcall-eax,medium,p38_fe,pick-list screen activation (this in EAX); returns true
0x0056C238,g_fe_56C238,data,float,medium,p38_fe,front-end menu width used by pick-list Setup
0x003EAFE4,g_fe_3EAFE4,data,int[],low,p38_fe,item records of 0x84E20 menu 1 (first dword 0x18B)
0x003EAFEC,g_fe_3EAFEC,data,int[],low,p38_fe,item records of 0x84E20 menu 2 (first dword 0x981)

(Check the first five against config/symbols.csv; the pack says some may already exist.)

Pack corrections / gaps
- Pack gave "src: MISSING" for all three TUs; created screens_023.cpp, moviegains.cpp (+ harness drv and moviegains.music.cpp), C_vt_003AC04C.cpp (+ drv).
- Pack's callee list for 0x84F90 lacked the inlined 0x1B4230-style OnEvent (g_netEventSink vcall slot 0 with 4 args, declared in net/netsession_min.h); had to grep.
- Pack did not say that the two SetItem call sites use different overloads (int via movsx / int via setne), nor that Func_EF170's header is a CFeListPos-shaped pair.
- Pack for 0x714A0 lacked the pointer to SetMode / the 64-bit widget mask idiom; needed reading src/frontend/screens/C_vt_003ABF04.cpp:SetMask.

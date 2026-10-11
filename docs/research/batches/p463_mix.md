Batch p463_mix report

va | size | status | attempts | note
0x0002A720 | 0x451 | NONMATCHING | 3 | Func_2A720 now real source in src/gamemodes/gamemodes_013.cpp (was a stand-in only). Prologue, player stamp loop, Func_198250 block, slot searches and the kind switch agree in shape; the scaling tail (v/a/b register homes EDI/EBP/EBX, early-exit layout, cmov forms) and the ProfileAdd stand-in registers differ. Tried: old=g_73B938 first, per-arm slot->m_34 stores. TU stays 61/75.
0x0005EC40 | 0x457 | not-compiling-in-harness (kept B3_MVP) | 1 | The B3_MVP draft (NONMATCHING, frame 0x2F0 vs 0x300) was enabled in the harness (driver stub removed): SetupMultiRace 0x5F4A0 regressed MATCH -> differs (TU 5/10 -> 4/11 counting PickEventCar), exactly the esc28 symptom. Reverted: still #if B3_MVP, driver stub kept. MVP behaviour unchanged.
0x001891F0 | 0x46f | NONMATCHING | 3 | CEnvironment::PrepareView() (this=EAX), real source in src/world/environment.cpp, built from the MVP draft in src/debug/entitymgr.cpp (Mvp_EnvPrepareView_1891F0). Differs: band loop (game strength-reduces it with EDI=k and two base pointers; ours indexes), frame 0x1ec vs 0x1e8, esi/edi pushes. TU stays 9/17 (was 9/16).

Files changed
- src/gamemodes/gamemodes_013.cpp (Func_2A720 + helpers GmLink/POOL0/GmBreakerKind/GmBreakerScale, class CGmLinkView)
- harness/gamemodes/gamemodes_013.drv.cpp (stand-ins PackPeer, CRacerEndBlock::Func_198250, ProfileAdd, ApplyProfile, RefreshMenuLists, g_breakerState, g_profile, g_localPeerRef; g_frontEndRequest enlarged from 8 to 0x100 ints; Func_2A720 call in HarnessEntry; #define HAVE_REAL_2A720)
- harness/gamemodes/modec.v02.standins.h (Func_2A720 stand-in under #ifndef HAVE_REAL_2A720; 009 and 011 drivers keep it)
- src/world/environment.cpp (PrepareView)
- include/world/environment.h (ADDED declaration void PrepareView();)
- harness/world/environment.drv.cpp (stand-ins PushEffectTarget, HudBeginBatch/EndBatch, Flush2D, Set2DStateA/Mode (ESI), Draw2DRects, pinned D3D stand-ins, globals g_effectSaved*, g_envSkyBandV*, g_pickupState, g_2d*, call in HarnessEntry)
- src/game/eventrecords.cpp (only a comment line added in the disabled PickEventCar block), harness/game/eventrecords.drv.cpp (net no change)

New matching rules / notes
- Func_2A720 always returns true (every exit is `mov al,1`); the harness stand-in `return g_v02s != 0` was a guess. It dereferences a null slot when the local player's id is not in g_netSession.m_slots (original does too: xor esi,esi then [esi+0x44]).
- Func_2A720 inlines BreakerKind, BreakerScale (incl. the cmov on g_breakerState.m_override) and 0x61E00-style pending-profile code (ProfileAdd, ApplyProfile, RefreshMenuLists).
- 0x1891F0: EnvDirToAngle's `angle` shares the stack slot of u1 (u0+1) in the game: scope `angle` in its own block. Draw2DRects corners/uvs are locals (esp+0x50, esp+0x120), not g_2dCorners.
- 0x1891F0 writes g_2dBoundTexture (0x75DB70) only (the MVP draft used g_rwXbStageTexture[0], a different global; the real function uses the twod.h one).

Merge items for header owners
- include/world/environment.h: added CEnvironment::PrepareView() (done).
- src/debug/entitymgr.cpp (not in my edit list): Mvp_EnvPrepareView_1891F0 and Prep_1891F0 can now call g_environment.PrepareView(); that draft uses g_rwXbStageTexture[0] where the game writes g_2dBoundTexture (0x75DB70). Possible MVP bug (sun texture binding) worth a look. PrepareView declares g_effectSavedTarget/Depth (0x4A1D08/0C) and g_envSkyBandVLo/Hi (0x60E1C0/C4) as externs like the draft; the MVP link needs them defined once (draft already relies on that).
- include/gamemodes/modec.h still declares `bool Func_2A720();` unchanged.

Split corrections: none.

Proposed symbols.csv rows (only addresses not in the file; check before applying)
0x0074C258,g_localPeerRef,data,-,medium,p463_mix,pointer to a record whose +8 is the local player's id (searched in g_netSession.m_slots by Func_2A720)
0x001891F0,CEnvironment::PrepareView,function,thiscall-eax,medium,p463_mix,sky-gradient picture for the view (NONMATCHING)

Context pack gaps
- tryfn.py prints the diff of the whole TU, not just the requested function, and --only is not honoured by harness.py (I grepped by line).
- The pack listed no stand-ins for Func_2A720's callees PackPeer/Func_198250/ProfileAdd/ApplyProfile/RefreshMenuLists in this driver; harness/net/net_013.join.cpp has a model for the first two.
- The pack said PickEventCar was "unattempted" although a full B3_MVP draft and its measured harness cost (SetupMultiRace) already exist in the file.
- The 0x1891F0 pack missed the existing MVP draft in src/debug/entitymgr.cpp and the 0x1C7430 argument registers (eax=corners, ecx=colour).

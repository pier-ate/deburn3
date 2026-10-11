Batch p465_mix report

va | size | status | attempts | note
0x001ADD60 | 0x497 | not-attempted | 0 | RenderStreamDecals: out of the 70-call budget (Show and A86D0 took it); needs stand-ins for D3DDevice_SetStreamSource, CLightVolume::DrawInstances/Lit and DrawCrashProps (water.cpp has them)
0x00071000 | 0x487 | NONMATCHING | 3 | CCarUnlockScreen::Show (see below). Real body in src/frontend/screens/moviegains.cpp, harness-visible
0x000A86D0 | 0x4a2 | NONMATCHING | 1 | COnlineScreen3ABDF4::Func_A86D0, real body in src/frontend/online/online_004.cpp; the stand-in in the driver is gone

== 0x71000 and bug 12 ==
- 0x71000 IS CCarUnlockScreen::Show (the symbol the MVP link trapped at). It is not a caller or set-up of a separate Show:
  flow_003.cpp FlowStepA's `unlock:` label calls ((CCarUnlockScreen *)((char *)&g_screenMgr + 0x37D0))->Show(GetCarId(..), colourByte, kind),
  which is `mov eax,0x55CB60; call 0x71000` with 4 stack dwords (CgsID lo, hi, colour, kind), ret 0x10. The object is the C_vt_003ABFF4 screen
  (the movie/music-gain screen whose Slot0 0x714A0 and Slot1 0x715F0 were already in moviegains.cpp). Show is NOT a vtable slot.
- So no separate unwritten Show exists. The body that was a trap now runs: registers "Intro Gain"/"Movie Gain" once (flag 0x4A1D45), sets music
  mode 3 and stops it (CMusicPlayer::Stop 0x153310), allocates two audio streams (this+4, this+8; sentinel 999 at this+0xC), spins
  Service()+Play(bank, 1, 0) and Play(bank, 0x21, 0) until both start, sets the front-end screen globals, looks up the car (FindCarIndex 0x158A60,
  name table 0x3A03F8, description table 0x3A0508, default 0x4EA), opens the showroom view m_w60C0 (Func_BFCB0(true,0)), stores the car id / colour byte
  / zeroes, Setup(7, idx) on m_w6868, SetText(kind, description) on m_w0A98, sets the fader, writes the name help line (g_fe_46889C, 80.0f), Func_D4700(0,0,3),
  Refresh, and returns true (mov al,1).
- NOTE the return type: the original returns bool (true); the old draft prototype said void. I changed the prototype in src/frontend/flow/flow_003.cpp
  (struct CCarUnlockScreen, one line) to `bool Show(CgsID car, int colour, int kind)` and the definition in moviegains.cpp has the same type, so the
  mangled name is ?Show@CCarUnlockScreen@@QAE_N_KHH@Z (was ...QAEX_KHH@Z). The MVP link must now resolve that name to 0x71000: the mvp alias/trap
  table (if it lists the old ?Show@CCarUnlockScreen@@QAEX_KHH@Z) needs the new name, and Show must be removed from the trap list.
- Likely bug-12 mechanism: with the trap, the unlock screen never started its streams, never set the fader or the car view, so the post-race flow black-screened.
  Things to check when running the MVP link: (1) streams: Play polls until the 2 CAudioStreams start, so a stuck Play (bank path "ovid\movie.xwb" read
  from 0x3A8470, data copied verbatim from the XBE) would hang with a black screen; (2) the three tables g_carNameIds 0x3A03F8 / description 0x3A0508 must
  be the real .rdata (the second is declared extern const int g_carDescIds[NUM_CARS] with `// 0x003A0508` in moviegains.cpp: the MVP image copy of .rdata
  provides it); (3) SetText/Setup/Func_BFCB0/FadeTo/Func_BA1C0 are other drafts, check they are not still traps.
- Behaviour deviations: the game calls CVec4::operator= (0x116A0) out of line for `m_w0000+0x10 = g_feCameraTarget`; we copy inline (same effect).
- Why NONMATCHING (3 runs): harness diff shows the first ~60% (gain registration, music mode switch + Stop with this=EBX, stream sentinel/allocation, Service,
  Play) equal except relative jump displacements; the tail differs because (a) the game's frame is `sub esp,0x14` (hidden temp of the out-of-line
  CVec4::operator=), ours `push ecx`; (b) harness stand-ins for C_vt_003AB4E8::Func_BFCB0 (this=EBX, AL, CL) and C_vt_003AB478::Setup (mode=ECX, arg=EDX)
  do not reproduce the game conventions (this lands in EDX, mode on the stack), shifting everything after them. Tried: CopyVec4 forceinline helper,
  direct At<CVec4> assignment, this-used-twice stand-in, shift-count stand-in for Setup. Slot1 0x715F0 still MATCHes, Slot0 0x714A0 unchanged (NONMATCHING).
- RegisterFloat call: game computes `valueDB+0x10` (add ecx,0x10) before pushing &var, ours after (schedule only).

== 0xA86D0 ==
- Table-filling init called from Open 0xA6EE0: this+0x74 = m_454; m_58 = CVec2(-1,-1) (via stack temp); m_60 = 9; m_64 = 1; column tables {a,b,flag}
  (0xC each) at +0x78 (9 entries: {8,26,0} then {0,26,0}) and +0xE4 ({8,216,0}); callback table {DrawFeCellFitB 0x1C3750, FeDrawCellText 0x1C4750,
  &style} x9 at +0xF0 (m_70 points to it, m_68 to +0x78, m_6C to +0xE4); nine 0x50-byte styles from +0x160: +0x20 colour = g_feFade.colour, +0x30 CVec2(0,0.5),
  +0x40 = 26.0, +0x44 = g_fontSmall, +0x48 = m_rows[i], +0x4C = 0. (m_rows is +0x430, so styles overlap the header's m_pad58/m_styles region: the
  header's `m_styles[0x430-0x180]` really starts at +0x160 with the colour 0x20 into the record.)
- NONMATCHING: ours gets this in EDX (game EAX), frame 0x14 (game 8); the interleaving of the nine records differs. Not retried.
- The driver's old Func_A86D0 stand-in is removed; the driver now defines stand-ins for DrawFeCellFitB, FeDrawCellText (used only for their addresses) and g_fontSmall.
  Open 0xA6EE0 stays NONMATCHING (it was before); the TU still shows 15/26 matched (same as before my change).

== Files changed ==
src/frontend/screens/moviegains.cpp (Show added, helpers FreeStream/StopMusicTrack/SetMusicMode moved above Slot0 so Show can use them, includes added)
harness/frontend/screens/moviegains.drv.cpp (defines SS_R7B/SS_FADE/SS_SETTEXT/SS_REFRESH/SS_CA090, stand-ins and globals for Show's callees, CallShow)
src/frontend/flow/flow_003.cpp (struct CCarUnlockScreen: Show returns bool; comment)
src/frontend/online/online_004.cpp (Func_A86D0 body + helper structs, FUNCTION line)
harness/frontend/online/online_004.drv.cpp (stand-in removed; callbacks and g_fontSmall stand-ins)

== New rules / observations ==
- A frame `sub esp,0x14` + `lea eax,[esp+0x14]` before `call 0x116A0` = the out-of-line CVec4::operator= (hidden return temp). A forceinline call-free helper for the copy
  does not reproduce it; there is no way found to force the out-of-line copy inside a function that also needs other header inlines (inline_depth(0) would stop Service too).
- The Show tail is the same fader setup as C_vt_003ABFB4::Slot0 (m_w0000: m_64, m_active, m_0B, m_style 0xB, fade -1, heap layers [layer+2]=0x10, [layer+1]=8, m_handle=0,
  m_10 = g_feCameraTarget, FadeTo(-1), Func_BA1C0(-1)), just with different tail calls.
- g_feHeapLayers entries use `.mode` (feheap.h), not the m_kind placeholder in C_vt_003ABFB4.cpp.

== Split corrections ==
none. 0x71000 size is 0x487 (ends 0x71487, jump table 0x71488, 5 entries all to 0x710C8); the batch said 0x49c.

== Merge items ==
- flow_003.cpp / any header owner of CCarUnlockScreen: declare it once (e.g. in include/frontend/screenmgr.h next to C_vt_003ABFF4) instead of the same one-method struct in flow_003.cpp and moviegains.cpp.
- 0x4A1D45 (g_feGainsRegistered) and s_itemArg (0x3EAF44..0x3EAF54) are defined in moviegains.cpp; if another TU owns 0x4A1D44, move the definition.
- DrawFeCellFitB 0x1C3750 / FeDrawCellText 0x1C4750 now declared with their real signatures in online_004.cpp; include/frontend/online/screens_C_vt_003ABE74.h and ...ABE7C.h still declare `void FeDrawCellText();` (a different overload).
- mvp aliases/trap list: new mangled name ?Show@CCarUnlockScreen@@QAE_N_KHH@Z for 0x71000.

== symbols.csv proposals (addresses not already in the file) ==
0x004A1D45,g_feGainsRegistered,data,,medium,p465_mix,"set once after RegisterFloat Intro Gain / Movie Gain in 0x71000"
0x003EAF44,s_itemArg,data,,medium,p465_mix,"movie gain data: bank path ptr, introGain 0.5, movieGain 0.5, cfg ptr, group ptr (0x3EAF44..0x3EAF54)"
0x003A0508,g_carDescIds,data,,medium,p465_mix,"per car text bank id of the description (second table after g_carNameIds 0x3A03F8)"
0x000A86D0,Func_A86D0,func,"this=eax",medium,p465_mix,"fills the online menu's 9 row styles (+0x160, 0x50 each), cell callback table (+0xF0) and column tables (+0x78, +0xE4)"

== Context pack gaps ==
- The pack calls the 0x71000 callee list's CVec4::operator= "HEADER INLINE: needs inline_depth(0)" but does not say that doing it in src is impossible next to other inlines.
- RenderStreamDecals pack had no declaration for CLightVolume::DrawInstances/Lit (stand-ins exist in harness/debug/entitymgr.water.cpp).
- The pack did not list that `g_carDescIds` (0x3A0508) and the 0x3EAF44 gain data need driver definitions with `extern` (a plain `const int a[]` in a driver is internal).

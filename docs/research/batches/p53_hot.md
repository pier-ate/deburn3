Batch p53_hot report

va | size | status | attempts | note
0x000F1DB0 | 0x1df | NONMATCHING | 7 | C_vt_003AB558::Release (slot 1; the old placeholder Func_F1DB0). Everything matches except the loop counter (game counts up with `cmp eax,9`, ours dec/jne) and an ecx/edx swap in the 2nd (layer) free. First free matches.
0x0009F7D0 | 0x1e2 | NONMATCHING | 9 | COnlineScreen3ABF34::Func_9F7D0 (this=EAX). Only the block layout of the shared Play tail differs (game puts it right after the CE080 call; the m_1C arm jumps back).
0x000CA700 | 0x1e9 | MATCH | 3 | C_vt_003AB4C0::Func_CA700(int value, bool last)
0x0014ECB0 | 0x1ed | NONMATCHING | 9 | CTrackAudio::Func_14ECB0. Convention (this=EAX pos=EBX t=XMM0), replay loop and calls match; x87 pitch is kept in ST0 across our noinline ctor helper (game stores it to a stack slot before the out-of-line CSoundParams ctor call).
0x001AA720 | 0x1fd | not-attempted | 0 | out of tool-call budget; needs ~16 callee stand-ins (see notes)
0x000CF0D0 | 0x209 | not-attempted | 0 | out of tool-call budget

New matching rules
- A header-inline ctor the game calls out of line (CSoundParams 0x1CD180) can be called through `static __declspec(noinline) void Helper(CSoundParams *p){ p->CSoundParams::CSoundParams(); }` (this=EAX like the game) but LTCG then knows the helper leaves x87 alone and keeps ST0 live across it; the game's copy is opaque. #pragma inline_depth(0) in src kills At<> inlining (do not use). /d2:-inlT45..60 in the driver did not out-line it and cost another function.
- Money/HUD text sprite: `CVec4 base; base = g_hudColourLo; CVec4 colour = Lerp(g_hudColourLo, g_hudColourHi, 0.75f); sprite->SetText(&pos,&base,&colour,30,1.25,1,FLT_MAX,&pivotStatic,text)` matches (0xCA700). Pivots are `static CVec2` .data objects (0x407308 = (0,0.5), 0x407310 = (1,0.5)).
- Stand-in for a free function (out=EAX, value=EDX): `void __fastcall Sink(int a,int b); PIN_FUNC(Sink); void F(T*out,int v){ Sink(0,v); g_out=out; g_clob(); }` (as UtfSink) gave the game's registers; a plain stand-in put value in ECX.
- A virtual Release forwarder for the old placeholder name must call `C_vt_003AB558::Release()` (qualified) or callers that call 0xF1DB0 directly turn into vtable calls (regressed Func_9ED10 until fixed).
- `found = found || Call()` (not `if (!found && Call()) found = true`) frees EBX: with it pos kept EBX in 0x14ECB0.
- Calling a target that has EBX pos from a noinline CVec-free helper in the driver did not by itself fix the re-homed EBX; the loop's `found` flag in BL did.

Split corrections
- none

Merge items (header owners)
- include/frontend/widgetmgr.h: Func_F1DB0() is now an inline forwarder `{ C_vt_003AB558::Release(); }` (was declared only). 0xF1DB0 is Release (slot 1). Consider replacing Func_F1DB0 callers (src/frontend/online/C_vt_003ABF34.cpp:249,613) by a qualified Release call.
- harness/frontend/online/C_vt_003ABF34.stubs.cpp: stub renamed to C_vt_003AB558::Release.
- include/frontend/C_vt_003AB5A8.h: added Func_CDF80, Func_CE080, Func_CE140, Func_CE200, Func_CE250 (this=EAX; placeholder names). Defined only as harness stand-ins in harness/frontend/online/C_vt_003ABF34.pages.cpp (new file, also stands in SelectPage2/SelectPage4/Func_CF2E0, CSfxPlayer::PlayKbMove/PlayKbSelect).
- include/frontend/online/screens_C_vt_003ABF34.h: added COnlineScreen3ABF34::Func_9F7D0().
- src/frontend/online/C_vt_003ABF34.cpp has a local struct COnlineButtons (shorts at +0x10,+0x1C,+0x28,+0x34,+0x58,+0xA0,+0xAC of COnlinePlayerInput); fold into COnlinePlayerInput.
- src/frontend/widgets/C_vt_003AB558.cpp: C558Data gained m_60 (+0x60) and root (+0xA8) instead of the char pad.
- src/frontend/widgets/C_vt_003AB4C0.cpp: new extern float g_snd_40E12C (0x0040E12C = g_soundMgr+0x2E1C, placeholder; belongs inside g_soundMgr), harness defines it. Needs a real member in CSoundMgr later.
- src/audio/audio_015.cpp: extern float g_trackAudioConeCos (0x003EC414, .data float 0.1737) placeholder; helper ConstructSoundParams (invented, see rule above). The driver defines g_numLocalRacers there as well (also defined in other drivers, separate TUs).
- Driver harness/frontend/widgets/C_vt_003AB558.drv.cpp now includes widget_standins.h with FE_REAL_FREEROOT and defines g_feTexDict/g_feHeapLayers/Free.

Proposed symbols.csv rows
0x000F1DB0,C_vt_003AB558::Release,func,thiscall ecx (virtual slot 1),likely,p53_hot,frees 18 item sprites + bar + root; was Func_F1DB0
0x0009F7D0,COnlineScreen3ABF34::Func_9F7D0,func,this=eax,likely,p53_hot,lobby menu buttons (back/nav/select)
0x000CA700,C_vt_003AB4C0::Func_CA700,func,this+value+last on stack ret 0xC,confirmed,p53_hot,money box text (MATCH in harness)
0x000CDF80,C_vt_003AB5A8::Func_CDF80,func,this=eax,guess,p53_hot,page selector
0x000CE080,C_vt_003AB5A8::Func_CE080,func,this=eax,guess,p53_hot,page selector
0x000CE140,C_vt_003AB5A8::Func_CE140,func,this=eax,guess,p53_hot,page selector
0x000CE200,C_vt_003AB5A8::Func_CE200,func,this=eax,guess,p53_hot,page selector
0x000CE250,C_vt_003AB5A8::Func_CE250,func,this=eax,guess,p53_hot,page selector
0x0040E12C,g_snd_40E12C,data,float,likely,p53_hot,g_soundMgr+0x2E1C: next time the count cue may retrigger (worldTime+10)
0x003EC414,g_trackAudioConeCos,data,float,likely,p53_hot,replay listener cone cosine (0.1737)
0x00407308,g_fe_pivotLeft,data,CVec2 (0,0.5),likely,p53_hot,static pivot in 0xCA700
0x00407310,g_fe_pivotRight,data,CVec2 (1,0.5),likely,p53_hot,static pivot in 0xCA700

Pack gaps
- 0x14ECB0 pack did not say it already has a src declaration (Func_14ECB0) and a stand-in in harness/physics/physics_002.standins.cpp.
- The pack listed 0xF1DB0 as Func_F1DB0 but it is the virtual Release; the harness stubs for it live in two places (C_vt_003AB558.drv.cpp, C_vt_003ABF34.stubs.cpp).
- Callee list for 0x9F7D0 labels 0xCE080 etc. "?" with no decl; no hint that they are widget page selectors (this=EAX).
- inlsweep.py reports "build failed" for every T when the driver already carries a HARNESS-LINK /d2:-inlT line (audio_015).
- tools/tryfn.py output for a TU prints other functions' diffs first; the target's diff is the last block.

Notes for the unattempted
- 0x1AA720 (CEntityMgr::Func_1AA720, this on stack = g_entityMgr, ret 4) calls ~16 undeclared callees (0x18E890 stdcall(1 ptr), 0x1A20F0 ebx, 0x110AF0 stdcall(ptr,float), 0x17F290 esi, 0x1803C0 esi+stack, 0x180520 eax+esi, 0x1839E0 stack, 0x17F360 esi, 0x164FB0 eax+float, 0x111850 esi) and needs stand-ins for each; first branch (replay/pause flags +0x144330/+0x144331) uses CInput::GetPads twice with the 4-pad loop writing g_audioTime into pad+0x184.
- 0x0CF0D0 (C_vt_003AB5A8::Func_CF0D0) has an EBP frame with `and esp,-16` and large CVec4 colour stores into this+0x620.. / 0x3000..; not started.

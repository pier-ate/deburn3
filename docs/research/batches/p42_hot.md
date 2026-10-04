p42_hot report
va | size | status | attempts | note
0x001C1B20 | 0xc8  | NONMATCHING | 8 | CFeSpriteDef::SetupFontText real body in src/cg1/render2d/render2d_005.cpp (stand-in removed from driver; HudFontTextWidth stand-in now global in driver). Best variant: 17 instr diffs (1/w store scheduled after font/text stores in the game; CVec2 temporaries 8 bytes lower). TU 12/13, no regression.
0x001CD8D0 | 0x11a | MATCH | 6 | src/cg1/audio/audioengine.cpp: free function PlayVoice(params, player) + member CSoundPlayer::Play forwarder. TU 31/33 (FindSound/Unload preexisting NONMATCHING).
0x001AE340 | 0x3ae | NONMATCHING (not compiled by default) | 1 | Full body written in src/debug/entitymgr.cpp under #ifdef B3_ENTITYMGR_PREPARE_BODY. Compiled for real it compiles/links with address-named stubs (scratch: build/agent_p42_hot/entitymgr.prepare.cpp.txt) but then BeginFrame/BeginReplayFrame regress (flag lands in EDI not EBX) because stubs lack ESI/EDI `this` inputs. Not diffed itself.

New rules
- Play (0x1CD8D0): a free function (params, player) did NOT change ESI/EDI; param use weight decides. Copying the listener position through a local CVec3f (int-move temps) and subtracting INTO the position CVec4 (p.v = _mm_sub_ps(p.v, q.v); LengthSq(p)) gave the game's frame (0x3c) and registers.
- Stand-in for ECX+EDX args: `g_sink <<= (int)pos;` then pass id through a PIN_FUNC'd __fastcall sink gives pos=ECX, id=EDX (a direct later use leaves id on the stack).
- Stack-arg stdcall stand-ins need CONV_STACK on every param or LTCG re-homes them to EAX/ECX.
- CListener name is taken by audio/trackaudio.h; the audio-engine listener is CListenerRef (added to cg1/audioengine.h).

Split corrections: none.

Merge items (include/ additions)
- include/cg1/audioengine.h: added CListenerData, CListenerRef, FindListener(0x1CA270), __stdcall StartVoice(0x1CC910), PlayVoice(params, player).
- CHudSprite::SetFontText (hud/hudwidget.h, wchar_t text) and CFeSpriteDef::SetupFontText are the same function 0x1C1B20; hud harness stand-in (harness/hud/hud_text_standins.h) still defines the CHudSprite name. A forwarder in render2d_005.cpp could not include hud/hudwidget.h (CFont redefinition vs render/eatrax.h); ltcgfull needs a CHudSprite::SetFontText forwarder elsewhere.
- harness/audio/audio_022.engine.cpp defines FindListener/StartVoice with other signatures (own DLL; fine) and its own CSoundPlayer::Play stand-in.

symbols.csv rows
0x001CA270,FindListener,function,ecx_edx,low,p42_hot,pos=ECX id=EDX; returns CListenerRef* (+8 -> data, +0x30 position)
0x001CC910,StartVoice,function,stdcall,low,p42_hot,voice slot pointer + params; ret 8
0x001CD8D0,PlayVoice,function,esi_edi,medium,p42_hot,CSoundPlayer::Play body (params=EDI player=ESI)
0x001AE340,EntityMgr_Prepare,function,stdcall_ebx,medium,p42_hot,mgr on stack flag=EBX; one view's frame (Prep_* callees by address)

Pack gaps: 0x1AE340 pack's disassembly truncated at 0x1AE423 (mid-instruction restart); callee 0x34C2E0 is D3D Clear (6 args); several callees show "noreturn?" (0x3E520, 0x461C0) wrongly; CHudSprite/CFeSpriteDef duplicate name for 0x1C1B20 not flagged; CListener name clash not flagged.

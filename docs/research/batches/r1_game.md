# r1_game (Opus small batch): gameobj 11/11 matched (0x16E00 needed the false start 0x16E40 removed)
Rules:
- The dead push ecx slot comes from an aligned callee local, plus two aligned callers and an aligned driver frame (0x17060).
- CVec2 d=a-b gives an EBP frame; `and esp,-8` needs two callers with named aligned CVec2 locals (0x171A0).
- Compare CVec2s through `static inline bool Differs(a,b)`; open-coded compares load in the wrong order.
- Constant-argument branches go as separate calls (Init(40.f,0.f) / Init(33.3f,0.f)), not through a float local (0x16E00).
- Re-read this->current; caching it changes register homing.
- CONV_STACK_THIS() keeps ret 4 with an unused this (0x173B0).
- Per-case locals plus a common store tail (0x173D0).
- Stand-ins need distinct bodies or the linker folds them.
- A global of a class with virtuals needs raw storage plus /ALTERNATENAME (the STORAGE macro in gameobj.drv.cpp).
Merge items:
- CStageBase::V01 returns bool.
- gamemode.h slot 36 returns int (6 means replay).
- CFrameTimer at g_race+0x2E198 (0x4D5338) should be a CRaceObj member.
- g_screenOffset (0x4D6198) is the same storage as options.h's g_screenOffsetX/Y.
0x00015510,CRandomGen::Next,func,"this=eax ret eax",matched,src/game/gameobj.cpp,"two-word RNG step"
0x00015530,CViewSlot::SetName,func,"this=eax src=ecx",matched,src/game/gameobj.cpp,"inlined WStrNCpy(name,src,9); slots at 0x4CFAD0 stride 0x24"
0x00015750,RwXbSetRenderStateOOL,func,"state=eax value=edx",matched,src/game/gameobj.cpp,"out-of-line copy of the rwcore.h inline"
0x00016E00,CRaceObj::StartTask,func,"this=edi ret al",matched,src/game/gameobj.cpp,"0xEB bytes; 0x16E40 is not a function"
0x00017060,CRaceObj::UpdateCurrent,func,"this on stack ret 4",matched,src/game/gameobj.cpp,
0x000171A0,CRaceObj::RenderCurrent,func,"this on stack ret 4",matched,src/game/gameobj.cpp,
0x00017250,CRaceObj::BeginTask,func,"this=eax ret al",matched,src/game/gameobj.cpp,
0x000173B0,CRaceObj::SetUsLanguage,func,"this on stack ret 4",matched,src/game/gameobj.cpp,"Data/GlobalUs.bin Data/HeadUs.bin"
0x00017310,CRaceObj::IsShowingReplay,func,"this=eax ret al",matched,src/game/gameobj.cpp,"mode slot36==6 or slot37 in 3..5"
0x000FC710,CNetSession::Func_FC710,func,"this=esi",guess,disasm,
0x000636D0,CFeObject::Func_636D0,func,"this=esi",guess,disasm,
0x001AA720,CEntityMgr::Func_1AA720,func,"this on stack ret 4",guess,disasm,
0x004D6198,g_screenOffset,data,CVec2,likely,src/game/gameobj.cpp,"= g_screenOffsetX/Y"
0x004D61A0,g_screenLast,data,CVec2,likely,src/game/gameobj.cpp,
0x004D618C,g_screenAccumX,data,float,likely,src/game/gameobj.cpp,"Y at 0x4D6190"
0x00649B9B,g_taskFlag649B9B,data,char,guess,src/game/gameobj.cpp,"copy of current task byte +0x1B4"

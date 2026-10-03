p19_fe report
va | size | status | attempts | note
0x0007B730 | 0x8c | MATCH | 4 | C_vt_003ABE24::Activate; needs R7b stand-ins (ALIGN_NEED in every callee, SS_R7B) to get the realign8 frame
0x0007B8D0 | 0x92 | MATCH | 4 | static ShowPromptBar (called once, stays out of line); prompt 7 style 5 flag true
0x00077B20 | 0x93 | MATCH | 4 | C_vt_003AC014::Slot0; CONV_STACK_THIS reproduces the dead [esp+4]=ecx; separate float statements; 4 NEED callees make it a provider (and esp)
0x00080FF0 | 0x94 | MATCH | 3 | C_vt_003ABF5C::Func_80FF0 (this=ESI)
0x0006FCF0 | 0xa4 | NONMATCHING | 8 | Activate (this=ESI); only SetText text arg register allocation differs (orig: EAX=0xE set before the branch, string in EDX, flag in AL; ours string in EAX, flag CL)

New rules
- Stand-in for a virtual-slot-1 Release called directly with this=ECX: ((CSsPinned*)this)->Touch() (screen_standins.h) gives ECX; two Release stand-ins need distinct bodies (g_ssSink[n]=1) or ICF folds them.
- A stand-in taking this=ECX for a struct-returning (EDX:EAX) method: `g_ssSink[5] <<= (int)this;` before the clobber, compose the 64-bit result from sinks after it.
- A callee with help in EBX and this in EAX: two locals x,y (g_ssSink[12]+1/+2) live across two g_ssClob calls take ESI/EDI so the pointer param takes EBX (stand-in for 0xCA090 SetHelp).
- Provider rule confirmed: a virtual/rooted function with >=4 distinct ALIGN_NEED direct callees gets `and esp,-8` (0x77B20, 0x7B730); ALIGN_PROVIDER() in HarnessEntry gives callees an aligned entry.

Split corrections: none.

Merge items (headers; additions only, already applied)
- include/frontend/screenmgr.h: extern bool g_feFlag_55927C; C_vt_003ABF5C::Func_80FF0(); C_vt_003ABE4C::Activate(), Func_709E0().
- include/game/eventrequest.h: CCarSlots::Func_62EE0() (0x62EE0, this=EDI, returns bool; defined in loadscreen.cpp).
- include/frontend/felobby.h: CFeLobby::SlotCar(int) (0xBEA70, this=ECX slot=EAX, returns EDX:EAX CgsID).
- include/camera/cartables.h: extern const int g_carNameIds[NUM_CARS] (0x3A03F8); needs a definition in camera_005.cpp owner (rdata).
- Name SGameOptions::pad3F as flag3F; name C_vt_003ABF5C +0x10 (bool m_shown) and C_vt_003ABE4C +0xC (unsigned short *m_text).
- 0x55927C is declared but not defined anywhere in src (g_feFlag_55927C).

symbols.csv rows (new)
0x0007B8D0,ShowPromptBar,function,custom,medium,p19_fe,C_vt_003ABE24 helper; no args
0x00080FF0,C_vt_003ABF5C::Func_80FF0,function,custom this=ESI,medium,p19_fe,shows selected car name as help text
0x00062EE0,CCarSlots::Func_62EE0,function,custom this=EDI,low,p19_fe,returns bool (loadscreen.cpp; not decompiled)
0x000BEA70,CFeLobby::SlotCar,function,custom this=ECX slot=EAX,medium,p19_fe,returns CgsID in EDX:EAX
0x003A03F8,g_carNameIds,data,int[67],medium,p19_fe,text bank id of each car name
0x0055927C,g_feFlag_55927C,data,bool,low,p19_fe,car slots pending flag

Context pack issues
- 0x80FF0 caller is 0x80DE0 (realign8); pack did not say the screen's +0x10 flag is part of m_data.
- Pack did not identify 0xBEA70 (CgsID-returning lobby method) or 0x62EE0 as class methods.
- 0x559f8c is g_screenMgr.m_s0BFC (existing code uses it) but the pack said "no decl".

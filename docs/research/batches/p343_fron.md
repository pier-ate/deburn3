p343_fron report
================
va | size | status | attempts | note
0x000819A0 | 0x208 | MATCH | 2 | C_vt_003ABEB4::Slot0 (goal list input). SetArrows(0) out of line, the two end cases inlined by hand (CVec4 on/dim + g_feArrowsEnabled); SetArrows stand-in needs this=ECX via CSsPinned::Touch.
0x000CD350 | 0x208 | NONMATCHING | 8 | C_vt_003AB580::Setup. Head through the Alloc loop and the LayoutTexts call convention match; after the loop the game hoists 1.0/0/(R-L)*32 into XMM0/XMM2/XMM6 before the text-heap bumps and has frame 0x18 (ours 0x28).
0x000D1E10 | 0x20E | NONMATCHING | 7 | C_vt_003AB538::Func_D1E10. Convention (this=EDI, text=ECX, hidden CVec2 + n on stack, ret 8), frame, all calls match; only float-tail scheduling differs (cvtsi2ss/ecx load order in case 6/default).
0x000D1440 | 0x211 | NONMATCHING | 3 | C_vt_003AB538::Release (slot 1). Everything matches except push edi (game pushes at entry, ours shrink-wraps into the first inlined free block).
0x000D1440/D1E10/CD350 not-attempted: none.

Counts: assigned 4, attempted 4, MATCH 1.

New matching rules
- Free-block inline after out-of-line Frees: item sprites freed with FreeInline(p, m_layer + 1) (the +0x14 in `lea edx,[ecx+edx+0x14]` is layer+1, 16-byte layers + blocks at +4). A for-loop over the offsets gets rolled (ours); write the five blocks out.
- Struct-copy of rect: `v->origin = *a; v->extent = *b;` (CVec2f members) gives the game's dword mov pairs + later movss reads; separate float stores give movss.
- CONV_STACK_THIS() on a callee that LTCG gave this=EDI (LayoutTexts 0xCD5E0) makes the caller push esi like the game (call 0xCD5E0 with this on the stack).
- Stand-in sums over many stack params (`a + b + c ...`) write ESI and make `this` arrive in EAX; use separate sink stores so `this` stays in ESI (SetupTextBox 0x1C2790 stand-in).
- Hidden CVec2 return: member `CVec2 F(const ushort *text, int n)` gives [ebp+8]=slot, text=ECX; needs CONV_STACK(n) for ret 8.

Split corrections: none.

Merge items (include/)
- include/frontend/C_vt_003AB580.h: `void Setup` -> `bool Setup` (original returns mov al,1; caller screens_012 ignores it; stand-in in harness/frontend/screens/screen_standins.h updated).
- include/frontend/widgetmgr.h: added `CVec2 Func_D1E10(const unsigned short *text, int n);` to C_vt_003AB538.

Other file changes
- src/frontend/widgets/C_vt_003AB580.cpp: struct CTallyTextView moved above Setup (fields left/top/width/height now unions with CVec2f origin/extent); LayoutTexts got CONV_STACK_THIS() (was already NONMATCHING).
- src/frontend/widgets/C_vt_003AB538.cpp: new externs g_fe_55490A, g_fe_407C58, g_fe_571074, g_fe_5710B0, g_fe_5710B8.
- harness: new harness/frontend/widgets/C_vt_003AB580.setup.cpp; drivers C_vt_003AB538.drv.cpp (dropped the Release stand-in, added Free/ED140/SetupTextBox stand-ins, widget storage), C_vt_003AB580.drv.cpp, screens_021.drv.cpp (SS_PLAY, MenuBack/Up/Down, Func_141400, SetArrows stand-ins).

symbols.csv rows
0x00407C58,g_fe_407C58,data,float,low,p343_fe,"513.0; read by C_vt_003AB538::Func_D1E10 (box x)"
0x00571074,g_fe_571074,data,float,low,p343_fe,"= g_fe_407C58 - 32.0 (XCU init 0x2AC250); text box height"
0x005710B0,g_fe_5710B0,data,int,low,p343_fe,"row count scaled *5 in Func_D1E10 mode 6"
0x005710B8,g_fe_5710B8,data,float,low,p343_fe,"XCU init 0x2AC270 from 0x3980F8; box padding"
0x000D1E10,C_vt_003AB538::Func_D1E10,function,thiscall,medium,p343_fe,"this=EDI text=ECX hidden CVec2 + n stack ret 8"
0x000819A0,C_vt_003ABEB4::Slot0,function,thiscall,medium,p343_fe,"goal list input slot 0"
0x000CD350,C_vt_003AB580::Setup,function,thiscall,medium,p343_fe,"this=ESI a=EAX b=ECX returns true"

Context pack gaps
- Pack did not say g_feArrowsEnabled is 0x4A1D70 (found via widgets_009.cpp).
- 0xD1E10 pack missed that SetupTextBox's `fade` param is really a zero CVec4 colour and that 0x5710xx/0x407C58 are float globals set by XCU inits (found by scanning 0x2ABD00-0x2AC300).
- Pack lists LayoutTexts (0xCD5E0) callee stand-in as layout.cpp but that file only stands in LayoutTexts' own callees.

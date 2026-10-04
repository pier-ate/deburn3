Batch p33_fe report

va | size | status | attempts | note
0x000C2360 | 0x178 | NONMATCHING | 5 | C_vt_003AB5B8::Init. Only scheduling differs: game does `add [g_feNextLayer],2` right after the word store of the layer and links g_feWidgets before the colour stores; we load/add via a register later. tried: Register(2), open-coded Register, local layer int, unescaped globals (worse), SetColour forceinline helper (kept)
0x000B50C0 | 0x1e0 | MATCH | 5 | C_vt_003AC1B0::OnMessage
0x000C9F10 | 0x32 | MATCH | 4 | C_vt_003AB4C0::SetHelpOne(text=EAX, int b=CL, width=XMM0, this on stack)
0x000CAE20 | 0x47 | MATCH | 1 | C_vt_003AB4C0::UpdateBounds (this=EAX)
0x000CAD00 | 0x8d | MATCH | 3 | C_vt_003AB4C0::SetText
0x000C9870 | 0x111 | NONMATCHING | 8 | CFeHelpBox::Setup; everything matches except the order of the pos temporaries (game stores 14.0 = r.y first and loads 0x570868 after it; we do r.x first). tried: center-half, anchor-pivot*size (kept), named off, manual off.y first

Matched 4 / attempted 6 / assigned 6. TUs: AB4C0 4/5, AC1B0 1/1, AB5B8 0/1 (progress.py filters).

New matching rules
- A text-sprite helper called with `this` in ESI and 4 stack args and callee-pop (0xC9870) is a MEMBER (CFeHelpBox::Setup) of a local struct view over the sprite, with CONV_STACK(text) and CONV_STACK(c) (float on the stack); a static free function gets text in a register and a caller-pop ret.
- `pos = anchor - pivot * size` with pivot (0.5,0.5): the game's "14.0 constant" is 0.5*28 folded; a size local `CVec2 size(g57087C, 28)` is read as size.x elsewhere (use size.x, not the global, in later expressions).
- A stand-in whose float param must stay in XMM0: store it to a volatile float global (`g_sf[11] = width;`), not `(int)width`: the cast made the width go to the stack in the caller.
- A bool stack param passed on to an int callee param gives `movzx ecx,cl`; declaring the param `int` (even though the caller does `xor cl,cl`) gives the original `push ecx` (0xC9F10).
- SetText a/b are bool (SetText 0xCAD00 only matches with bool a, bool b; the dword push comes from the pass-through).
- Chain of `if (Check(code, k))` where an inline helper re-stores flags and compares an already loaded int (LobbyResultIs): reproduces the 4x repeated byte stores before each jcc (0xB50C0) with the code in EAX.
- Show stand-in (0x75DB0): put W4A_NEEDS_ALIGNED() AFTER the first use of the EAX param, otherwise the param moves to ECX.
- Stand-in for non-LTCG XLaunchNewImageA needs PIN_FUNC(...) to keep the pushes (else LTCG passes args in registers).
- Case-body default order: `text = 0x8A; prompt = 9;` (EBX then EAX) in the shared default block.

Split corrections: none.

Merge items (header owners)
- include/frontend/C_vt_003AB4C0.h: ADDED SetHelpOne(const unsigned short*, int b, float) and UpdateBounds(); CHANGED SetText(text, bool a, bool b, float width) from int a, int b (needed for the match; callers pass literals).
- include/frontend/widgetmgr.h: ADDED `public: void Init();` to C_vt_003AB5B8 (0xC2360).
- New named-by-offset members still use Raw<> (C_vt_003AB4C0 +0x50 width, +0x5C..+0x6C bounds, +0x6D flag, +0xC/+0x10 list/help pointers).
- Globals declared locally in src/frontend/widgets/C_vt_003AB4C0.cpp (extern): g_fe_46889C (CFeHelpText), g_fe_570848/570868/57087C (float), g_fe_5578B0 (CVec4 = g_feColourHighlight+0x10), DrawHelpBox (0xC9990, address-taken callback, not yet decompiled). Driver defines them.

Proposed symbols.csv rows
0x000C9F10,C_vt_003AB4C0::SetHelpOne,func,text=eax b=cl width=xmm0 this+stack ret 4,likely,p33_fe,sets g_fe_46889C one-entry help then SetHelp
0x000CAE20,C_vt_003AB4C0::UpdateBounds,func,this=eax,likely,p33_fe,hit rect from the 4 sprites
0x000C9870,CFeHelpBox::Setup,func,this=esi 4 stack ret 0x10,likely,p33_fe,help box text sprite setup (NONMATCHING temporaries order)
0x000C9990,DrawHelpBox,func,cdecl,tentative,p33_fe,draw callback stored at box+0x3C
0x000C2360,C_vt_003AB5B8::Init,func,this=eax,likely,p33_fe,registers 2 layers and sets colours/id tables
0x000B50C0,C_vt_003AC1B0::OnMessage,func,this=ecx ret 0x10,likely,p33_fe,lobby failure state: picks flow state or error prompt or launches dashboard (reason 6)
0x00570848,g_fe_570848,data,float,tentative,p33_fe,help box layout y
0x00570868,g_fe_570868,data,float,tentative,p33_fe,help box layout x
0x0057087C,g_fe_57087C,data,float,tentative,p33_fe,help box width
0x0046889C,g_fe_46889C,data,CFeHelpText,likely,p33_fe,single help entry (text, list pos/count at +4)
0x005578B0,g_fe_5578B0,data,CVec4,tentative,p33_fe,g_feColourHighlight+0x10

Context pack notes
- It labelled 0xC9F10 "convention regs[eax] maybe[ecx]": the ecx param is real (an int pushed raw as SetHelp's b).
- Pack gave no hint that 0xC9870 is a member of a text-sprite view (this=ESI) rather than a free function; "member with callee-pop ret" rule needed.
- Pack did not list that 0x55A29C = g_screenMgr+0xF0C (C_vt_003ABDE4 m_s0F0C); found by arithmetic from 0x559390.
- LAUNCH_DATA/XLaunchNewImageA usage example had to be found in src/frontend/online/C_vt_003ABE34.cpp; pack's callee entry had stand-in only.
- Drivers for the flow-state template (SetState stand-in: harness/frontend/flow/flow_013.state.cpp) were not named in the pack.

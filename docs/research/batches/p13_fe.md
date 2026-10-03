p13_fe report (8/12 MATCH)

va | size | status | attempts | note
0x000B69A0 | 0x35 | MATCH | 2 | C_vt_003AB488::ResetTally; stand-in for 0xB8410 needs this=ECX: leaf with `g_x = g_y << (int)this`
0x0008CDB0 | 0x36 | NONMATCHING | 8 | C_vt_003ABF1C::Slot0; game has `and esp,-8; push ecx` frame + non-tail calls; ours frameless with tail jmp
0x000B6E20 | 0x32 | MATCH | 1 | FeTallyPoints (pack said 0x50 bytes; function ends 0xB6E52)
0x000B6DC0 | 0x41 | MATCH | 1 | C_vt_003AB488::GetCount (pack said 0x60)
0x000B6E70 | 0x4E | MATCH | 2 | C_vt_003AB488::AddPoints; case blocks must be written 2,3,then 1/4 (block order = source order of labels)
0x000B84C0 | 0x82 | MATCH | 1 | CFeTallyObj::ShowCentre
0x000B79A0 | 0x86 | NONMATCHING | 8 | CFeTallyObj::Init; body same, game has `push ebp; mov ebp,esp; and esp,-8` frame with no local
0x000B8550 | 0x92 | MATCH | 2 | CFeTallyObj::ShowLeft; needs CONV_STACK(text) (text stays on the stack, ebx loads it)
0x000B85F0 | 0x92 | MATCH | 1 | CFeTallyObj::ShowRight (same CONV_STACK(text))
0x0008D590 | 0x94 | NONMATCHING | 7 | C_vt_003ABF1C::ShowMenu; everything incl. push ecx/pop ecx frame matches except the final SetItem arg: game pushes dword [edi+0x6bc], ours loads a byte (SetItem declares bool on)
0x000B8690 | 0x9B | NONMATCHING | 9 | CFeTallyObj::Rebuild; remaining diff is the 0xB6ED0 stand-in (this arrives on the stack in the stand-in, EAX in the game), so call set-up/constant order differ
0x000B8360 | 0xA9 | MATCH | 1 | CFeTallyObj::FreeSprites, a loop over 2 sprite slots with CFeTexDict::FreeInline (matched as a loop)

Matched 8 / attempted 12 / assigned 12.
Regression check: progress.py widgets_002 8/10, C_vt_003AB4C8 4/5, C_vt_003ABF04 6/9, C_vt_003AC0D0 1/2 (all as before; C_vt_003AB488 0/1 as before).

New matching rules
- A method that receives a text pointer used once after a call stays on the stack only if CONV_STACK(text) is written (ShowLeft/ShowRight); the unguarded sibling ShowCentre needs none.
- The first CFeTexDict::Alloc-then-test pattern `if (m_extra[0]) { Free(...)}` reloaded the sprite pointer in the game; reproducing it needed a volatile read of the test: `if (*(CFeSpriteDef * volatile *)&m_extra[0])` (otherwise the compiler reuses the test register and loads dict into ECX instead of EAX).
- Stack local slot order: the FIRST-declared of several CVec2 locals gets the LOWEST address in this build when they escape by pointer in one call (anchor, pivot, size declared in that order gave size at the highest address, matching the game); a CVec2[3] block instead spills the struct copies.
- Stand-in for a callee whose `this` is the callee-saved EDI: only loads/stores through `this` (no `(int)this + 1`, it writes the register), and a local used 5+ times after the clobbering call (this took ESI otherwise).
- Stand-in for a sprite-setup helper declared (anchor, pivot, size) as a member gets anchor=ESI, pivot=EDX, size=ECX (as 0xF9C00); declared (size, pivot, anchor) the compiler hands out ECX/ESI/EDX differently.
- A virtual Slot0 whose callees hold aligned locals (without realigning) gets `and esp,-8`; stand-ins that hold their own named aligned local realign themselves and do not reproduce it (unsolved).
- Constructing with a named CVec2 local copied into fields spills (sub esp,0xc); field-wise copies from a named local scalar-replace away entirely (no frame). Neither gives `and esp,-8` with no local.
- Pushing an int field as a `bool` argument: the compiler reads a byte (xor ecx,ecx; mov cl,[m]); the game's dword push means SetItem's `on` is really an int. The `*(bool*)&intLocal` trick only works for register values.

Split corrections
- None. The batch sizes for 0xB6E20 (0x32), 0xB6DC0 (0x41), 0xB6E70 (0x4E) are the real sizes (pack already said so). 0xB8690 is 0x9B and ends at 0xB872B.

Merge items (header owners)
- include/frontend/C_vt_003AB488.h: added ResetTally (0xB69A0), GetCount (0xB6DC0), AddPoints (0xB6E70) to class C_vt_003AB488. New include/frontend/fetally.h defines CFeTallyObj (layout of the CFeTally sub-object at widget+0x10, 0x6C bytes) and CFeTallySprite::Setup (0xB6ED0), FeTallyPoints (0xB6E20); fold CFeTallyObj into CFeTally (m_data[0x6c]).
- include/frontend/C_vt_003AB4C8.h: added Func_EF170 (0xEF170; this=ESI, header=EAX, centreX=XMM1, body on stack, ret 4). New include/frontend/menudesc.h (SMenuHeader, SMenuBody).
- include/frontend/screenmgr.h (class C_vt_003ABF1C): added Func_8CDF0 (this=EDI), Func_8D020 (this on stack, ret 4), ShowMenu (0x8D590).
- C_vt_003AB4C8::SetItem's `on` parameter is probably int (0x8D590 pushes a dword from memory); changing it would fix ShowMenu.
- g_feColourOne (0x4064F0, white CVec4) is declared in fetally.h and defined in the harness only: needs an owner/definition.
- src/frontend/widgets/widgets_002.cpp and src/frontend/screens/C_vt_003ABF1C.cpp are new; harness drivers harness/frontend/widgets/widgets_002.drv.cpp and harness/frontend/screens/C_vt_003ABF1C.drv.cpp.

Proposed symbols.csv rows
0x000B69A0,C_vt_003AB488::ResetTally,func,"this=eax",likely,p13_fe,"frees tally sprites, tail jmp 0xB8410"
0x000B6DC0,C_vt_003AB488::GetCount,func,"mode=eax this=ecx",likely,p13_fe,"switch 1-7 over +0xA4..+0xBC"
0x000B6E20,FeTallyPoints,func,"mode=eax",likely,p13_fe,"points step per mode"
0x000B6E70,C_vt_003AB488::AddPoints,func,"idx=eax this=ecx mode=edx",likely,p13_fe,"adds points to +0xCC[idx]"
0x000B79A0,CFeTallyObj::Init,func,"this=eax stack3 ret 0xC",likely,p13_fe,"tally sub-object init (widget+0x10)"
0x000B8360,CFeTallyObj::FreeSprites,func,"this=ecx",likely,p13_fe,"frees the two row sprites"
0x000B84C0,CFeTallyObj::ShowCentre,func,"this=esi parent=ecx flag=dl text stack ret 4",likely,p13_fe,"prompt text, pos (0,55)"
0x000B8550,CFeTallyObj::ShowLeft,func,"this=esi parent=ecx flag=dl text stack ret 4",likely,p13_fe,"prompt text, pos (-120,55)"
0x000B85F0,CFeTallyObj::ShowRight,func,"this=esi parent=ecx flag=dl text stack ret 4",likely,p13_fe,"slot +0x14, pos (120,55)"
0x000B8690,CFeTallyObj::Rebuild,func,"this=eax stack2 ret 8",likely,p13_fe,"frees +0x18 sprite, allocs a 70x70 one via 0xB6ED0"
0x000B6ED0,CFeTallySprite::Setup,func,"this=eax size=ecx pivot=edx anchor=esi stack2 ret 8",guess,p13_fe,"sprite rect+inv size, draw cb 0xB6F90 (not decompiled)"
0x000B8410,CFeTallyObj::FreeAll,func,"this=ecx",guess,p13_fe,"frees +0x18.. sprites (not decompiled)"
0x0008CDB0,C_vt_003ABF1C::Slot0,func,"this=ecx virtual",likely,p13_fe,"phase 5 update: state 0 -> 0x8CDF0, 1 -> 0x8D020"
0x0008D590,C_vt_003ABF1C::ShowMenu,func,"this=edi count stack ret 4",likely,p13_fe,"sets up menu widget g_widgetMgr+0xB9C"
0x000EF170,C_vt_003AB4C8::Func_EF170,func,"this=esi header=eax centreX=xmm1 body stack ret 4",guess,p13_fe,"menu setup (not decompiled)"
0x004064F0,g_feColourOne,data,,likely,p13_fe,"CVec4 1,1,1,1 in .data used as prompt colour"

Context pack issues
- The pack's SetPromptText convention (font=EAX, text=ECX, this=EDI) was right but gave no hint that the sprite slots are CFeSpriteDef* from Alloc and need a CHudSprite* cast.
- 0xB69A0's "callee" 0xB8410 was listed with no body: needed to disassemble it to see it is a ECX-this method; 0xB6ED0 likewise (its real body mirrors CFeSpriteDef::SetupText, a hint of "similar existing function" would help).
- No struct or class was found for the object at widget+0x10 (CFeTally is only m_data[0x6c]); the layout had to be derived from five functions.
- The pack gave 0x4064F0 as ".data dword 0x3f800000" with no name; it is a white CVec4 (1,1,1,1).

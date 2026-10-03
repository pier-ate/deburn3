p11_fe report

va | size | status | attempts | note
0x00062B00 | 0x31 | MATCH | 3 | FormatWithText(text=EAX ptr-to-ptr, fmt=ECX, dst stack via CONV_STACK); local {UTF16 empty[0x1E]; const UTF16 *str;}, str only ever = *text; pass `str ? str : empty` (do not write back)
0x00074640 | 0x31 | MATCH | 3 | GetPickedVehicle(SVehiclePick*=EAX) -> CgsID; use picker->m_index directly (no local) or the bool lands in DL instead of CL; layout needs `if (random) {...}` first
0x00062D60 | 0x32 | MATCH | 2 | LoadFeSlotTextures, slots=EAX; g_feTextures must be address-taken (escape) in the driver so Find's this reloads inside the loop
0x00062DA0 | 0x36 | MATCH | 2 | LoadHudSlotTextures __stdcall (stack arg): PIN_FUNC in driver; escape g_hudTextures
0x00061E00 | 0x38 | NONMATCHING | 6 | only scheduling: orig pushes b, stores m_dirty=0, loads g_profile into ESI, pushes a; ours loads ESI first. Conventions all match (req=EBX, delta=EDI, ret 8)
0x00062830 | 0x48 | NONMATCHING | 8 | only the plain-case `jl` targets the final ret rather than the ret right after its own `or eax,-1`
0x00062880 | 0x48 | NONMATCHING | 8 | same
0x000628D0 | 0x48 | NONMATCHING | 8 | same
0x00062920 | 0x48 | NONMATCHING | 8 | same
0x00062970 | 0x48 | NONMATCHING | 8 | same
0x000629C0 | 0x48 | NONMATCHING | 8 | same
0x00062A10 | 0x48 | NONMATCHING | 8 | same (variants tried on NextList0/all: for loop, do-while with n local, Ghidra single-return shape, early n<=0 return, ternary, __forceinline step helper)
Matched 4 / attempted 12 / assigned 12.

New rules
- A bool read then an int read from the same object into ECX: reading `p->m_index` at each use (no local) keeps the bool in CL like the original (0x74640).
- Stack arg of a free function that LTCG would move to a register: CONV_STACK(dst) (0x62B00).
- Callee-pop stand-ins for 0x1B760 / 0x62470 must be __stdcall + CONV_STACK on stack params; otherwise the caller gets cdecl `ret` instead of `ret 8`.

Split corrections: none.

Merge items (headers; additions only)
- NEW include/frontend/loadscreen.h (CFrontEndRequest placeholder struct at 0x463C78 with the 7 list/count fields, SCarSlotTextures at 0x464018 (+0x400 fe textures x143, +0x63C hud x30), name tables 0x38A280 / 0x38A4C0, decls). Note other TUs forward-declare `struct CFrontEndRequest;` only; compatible. src/game/eventrecords.cpp etc. could include this header.
- NEW include/frontend/vehiclepick.h (SVehiclePick view of C_vt_003ABEBC's first fields: +4 index, +8 bool).
- g_carSlots (CCarSlots in eventrequest.h) is really the SCarSlotTextures block: 0x62D60/0x62DA0 fill its texture tables; CCarSlots should gain these fields.
- Open item: 0x1B760 (profile=ESI, delta=EDI, 2 stack args, ret 8) and 0x62470 (ret 4, rebuilds menu lists) are still undecompiled; declared in loadscreen.h as ProfileAdd(delta, profile, a, b) / RefreshMenuLists(req).

Files: src/frontend/loadscreen.cpp, harness/frontend/loadscreen.drv.cpp, harness/frontend/loadscreen.wstring.cpp (real WStrFormat + CTexDict::Find + _stricmp stub; run with all three), src/frontend/screens/C_vt_003ABEBC.cpp, harness/frontend/screens/C_vt_003ABEBC.drv.cpp.
Run: python tools/harness.py src/frontend/loadscreen.cpp harness/frontend/loadscreen.drv.cpp harness/frontend/loadscreen.wstring.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show
Note: tools/progress.py loadscreen reports 3/11 (counts only 3 of the 4 matches shown by the harness? it listed 3 matched: 0x62B00, 0x62D60, 0x62DA0; the 4th is in the other TU).

symbols.csv rows
0x00061E00,ApplyPendingProfile,func,"stdcall ret 8; this=ebx delta=edi",likely,p11_fe,"loadscreen: applies pending profile change (req+0x39C)"
0x00062830,NextList0,func,"req=esi plain=al cur=edi",likely,p11_fe,"menu list 0 (thresholds, +0x138)"
0x00062880,NextList1,func,"req=esi plain=al cur=edi",likely,p11_fe,"menu list 1 (+0x14C)"
0x000628D0,NextList2,func,"req=esi plain=al cur=edi",likely,p11_fe,"menu list 2 (+0x1A0)"
0x00062920,NextList3,func,"req=esi plain=al cur=edi",likely,p11_fe,"menu list 3 (+0x1CC)"
0x00062970,NextList6,func,"req=esi plain=al cur=edi",likely,p11_fe,"menu list 6 (+0x34C)"
0x000629C0,NextList4,func,"req=esi plain=al cur=edi",likely,p11_fe,"menu list 4 (+0x308)"
0x00062A10,NextList5,func,"req=esi plain=al cur=edi",likely,p11_fe,"menu list 5 (+0x334)"
0x00062B00,FormatWithText,func,"text=eax fmt=ecx dst=stack",likely,p11_fe,"WStrFormat with one string arg"
0x00062D60,LoadFeSlotTextures,func,"slots=eax",likely,p11_fe,"fills g_carSlots+0x400 from g_feTextures"
0x00062DA0,LoadHudSlotTextures,func,"stdcall ret 4",likely,p11_fe,"fills g_carSlots+0x63C from g_hudTextures"
0x00074640,GetPickedVehicle,func,"picker=eax ret edx:eax",likely,p11_fe,"C_vt_003ABEBC picked vehicle id"
0x0001B760,ProfileAdd,func,"profile=esi delta=edi stack2 ret 8",low,p11_fe,"not decompiled"
0x00062470,RefreshMenuLists,func,"stdcall ret 4",low,p11_fe,"not decompiled"

Pack gaps: none needed searching except: g_463C78's type (CFrontEndRequest, only incomplete-declared in src/), and that 0x62D60/0x62DA0 `this` is g_carSlots (pack showed it only in caller text).

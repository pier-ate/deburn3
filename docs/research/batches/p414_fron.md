p414_fron report (4 assigned, 0 MATCH, 3 attempted NONMATCHING, 1 not attempted)

va        | size | status         | attempts | note
0x000B9180| 0x410| NONMATCHING    | 2 | C_vt_003AB478::Layout. Control flow, jump table, Play/_ftol2 calls, ebx=1 const, per-iteration sprite re-reads match. Differs: XMM numbering (game 1.0 in XMM1, inv in XMM2), frame 0xa8 vs 0x88 (more distinct CVec2 temp / ClampF slots), following stack offsets. Real body now replaces the driver stand-in; Slot0 0xB89E0 still MATCH.
0x000AAD00| 0x425| NONMATCHING    | 1 | OnlineInitTable(COnlineScreen3ABE74*) this=EAX. Convention + frame 0x34 match; game loads 238/-1/24/11 into XMM up front, keeps 8-entry column loop rolled (ours unrolled), k in EDX with 0 in EBX. Permuter candidate.
0x000E5570| 0x425| NONMATCHING    | 4 | Func_E5570(w,row,slot,racer) stdcall 4 stack args. Needs CONV_STACK on all four params (else w=ESI, ret 0xc). Frame 0x24 + call sequence match; homes differ (game w=EBX, item=ESI, parent=EDI, row reloaded; ours w=ESI,item=EDI,row=EBX). Permuter candidate.
0x000A9D10| 0x4d1| not-attempted  | 0 | Budget: ~12 callees, ~15 unnamed globals (0x56f018/0x56eff8/0x56efbc/0x56efd8/0x56eff0/0x56f050, 0x554900.. widget members) and a 0x50-stride table sort/refill loop; needs a new harness driver call + stand-ins (0xED090 has none, 0x2434C0 qsort exists in the TU's driver family). Disassembly read: if m_1920(+0x1920)==0 path (frees widgets, builds join box with Alloc/SetupPanelEx/SetFontText, Func_D4700(3,..)) else sorts m_entries with qsort(CompareGameEntries 0xAA1F0), fills rows via Utf8ToUnicode/SetRowHeader/SetRowLabel/SetRowCount, clears rest, sel clamp, colour rows, Func_D4700 state 0x141/0x145.

New matching rules
- (0xE5570) A stdcall free function whose only callers are visible gets w in ESI + ret 0xc unless every param is pinned: CONV_STACK on all 4 params reproduced the game's 4-stack-arg frame (sub esp,0x24).
- (0xB9180) A switch inside a counted loop whose per-iteration sprite is re-read from the array each use (v->spr[i] not a local) keeps the constant 1 in EBX (game `mov ebx,1`); caching the sprite in a local loses it.
- (0xAAD00) `int` counted loop of 8 stores unrolls here; the game's is rolled (need char counter / do-while) -- untested.

Split corrections
- none. Note 0xB9180 size: pack said 0x424, disassembly ends at 0xB9590 (0x410 bytes, followed by the jump table 0xB9590-0xB95A4).

Merge items (header owners)
- include/frontend/C_vt_003AB500.h: Func_E5570 parameter names are (w,row,index,slot) but real order is (w,row,slot,racer): arg3 indexes the per-item +0x1c0/+0x180/+0x1a0 arrays, arg4 is the racer id (g_playerScore[], g_netSession.m_players[]). Caller 0xE59A0 passes (w, m_138, i, racer). Types unchanged.
- C_vt_003AB500 needs fields: int m_180[8] (+0x180), int m_1a0[8] (+0x1a0), unsigned char m_1c0[8] (+0x1c0); currently m_140[34] covers them (src uses RowInt/RowByte helpers).
- C_vt_003AB478: members used by Layout (+0x0C spr[5], +0x20 played[5], +0x28 pos[2], +0x38 size[2], +0x48 start[5], +0x5C end[5], +0x70 time) are in a local view struct SLayout478 in src/.
- COnlineScreen3ABE74 (online header): +0x1520 text-slot array, +0x1548 second text array, +0x1570 text ptr, +0x1578 CVec2 (-1,-1), +0x1580/+0x1584 = 10/5, +0x1588/+0x158C/+0x1590/+0x1594 pointers, column records {float a,b; bool} at +0x1598 (10) and +0x1610 (5), row records 0x40 stride at +0x12A0 (j=1..9; overlap with Label(45..49) region noted, left as read).
- Harness: removed the Func_E5570 stand-in from harness/frontend/widgets/C_vt_003AB500.e59.cpp (real body now in src) and the Layout stand-in from harness/frontend/widgets/C_vt_003AB478.drv.cpp. Added harness/frontend/widgets/C_vt_003AB478.layout.cpp (+ .ftol2.nogl.cpp) and harness/frontend/online/C_vt_003ABE74.table.cpp; added Utf8ToUnicode stand-in to the e59.cpp; TableCaller in C_vt_003ABE74.drv.cpp.
- New externs declared locally in src (no header): g_fe_56FCA0 (0x56FCA0 float), g_fe_557740 (CVec4 0x557740), g_fontSmall (CFont* 0x4D6188), g_46469C (int, already in hud/awardswidget.h), kLayoutFadeTime[5]/kLayoutLayer[5] (.rdata 0x3956E0/0x395708).

Proposed config/symbols.csv rows
0x000AAD00,OnlineInitTable,function,usercall_eax,medium,p414_fron,COnlineScreen3ABE74 table column geometry + 10x5 label/cell grid init (this=EAX; caller 0xA9590)
0x0056FCA0,g_fe_56FCA0,data,float,low,p414_fron,front-end Layout (0xB9180) cue scale read by elements 0 and 3
0x00557740,g_fe_557740,data,CVec4,low,p414_fron,second cell colour of the online table rows
0x004D6188,g_fontSmall,data,CFont*,medium,p414_fron,small font used by the online table labels (g_graphicsManager+0x18 per pack)
0x003956E0,kLayoutFadeTime,data,float[5],medium,p414_fron,per-element fade duration for C_vt_003AB478::Layout
0x00395708,kLayoutLayer,data,uchar[5],medium,p414_fron,per-element heap layer offset for C_vt_003AB478::Layout

Pack gaps / errors
- 0xB9180 size listed 0x424 vs 0x410; jump-table dwords at 0xB9590 (5 entries) were not named in the pack.
- Pack listed no stand-in for CSfxPlayer::Play / Func_1423F0 / Func_142420 for the AB478 driver (had to write); _ftol2 nogl stand-in not offered for the TU (copied from harness/ai).
- No pack entry for tables 0x3956E0/0x395708 (as arrays) or 0x394184 (= g_onlineRowTexts+11).
- Func_E5570's pack decl had param names shifted vs real roles (see merge items).
- tryfn.py prints a function's diff rows BEFORE its header line; easy to misread as the previous function.

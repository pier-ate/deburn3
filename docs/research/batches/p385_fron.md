Report p385_fron (assigned 4, attempted 2, matched 0)

va | size | status | attempts | note
0x00098050 | 0x319 | NONMATCHING | 9 | COnlineScreen3ABE54::Activate written (this on stack, ret 4). Everything matches except the four menu-body stores: game keeps `mov word [ebp+0x42],4` immediate and loads `mov al,4` at body 2; ours hoists 4 into a register early and orders title/items loads differently.
0x0006B920 | 0x2db (pack: 0x31e, disasm ends 0x6bbfb) | NONMATCHING | 4 | C_vt_003AC1C4::OnMessage. All case bodies/jump tables right; layout differs: game has the case-7 end-of-sequence code once (non-1c case 8 jumps back into it), ours duplicates it (helper) or moves the block (goto).
0x000CBA80 | 0x30e | not-attempted | 0 | C_vt_003AB5C0::Slot0 (float dt on stack, this=ECX, and esp,-16). Out of tool budget. Notes: state byte m_30 (4-entry jump table 0xCBD90), timer m_28/m_2c, fades colour.w of sprites m_10/m_14 via movaps, calls CVec4::operator= (0x116a0) out of line; .data float globals 0x570B10/1C/20/3C/44 are runtime-set screen constants (0.0 in the XBE).
0x000CB5F0 | 0x3d2 | not-attempted | 0 | C_vt_003AB5C0::Func_CB5F0 (this=EBX, arg on stack). Out of tool budget.

TU progress after: C_vt_003ABE54 2/9, flow_018 7/9, C_vt_003AB5C0 3/3 (no regressions).

New matching rules / observations
- g_feTextHeap is a UTF-16 pointer: `+= n` units = 2n bytes; the game's `add eax,0x40` is `+= 0x20`.
- Text-heap allocs need the temp form (`t = heap; heap += n; field = t;`) plus escaped g_fe globals in the driver to get the game's `mov ecx,eax; add eax,n; store heap; ... store field=ecx` shape.
- A local `unsigned short *range = &m_94` declared right before its use at the last body reproduced the game's ESI=&m_94 / EDI=&m_cc homes; declaring it with the early store swapped them.
- Out-of-line header-style stand-in for Restart (undo=AL, this=EDX): `g_sink = undo; RestartSink(0,(int)this)` with a pinned __fastcall sink; using undo after the sink call moves it to the stack.

Split corrections
- 0x6B920 ends at 0x6BBFB (jump tables follow at 0x6BBFC/0x6BC20/0x6BC34), size 0x2DC not 0x31E.
- 0xCBA80 ends 0xCBD8D (table at 0xCBD90), size 0x30E not 0x320.

Merge items (headers; additions / padding replaced)
- include/frontend/online/screens_C_vt_003ABE54.h: includes frontend/menudesc.h; fields m_04,m_08,m_0c,m_20 (caller-set inputs), m_a0,m_a4, m_42, SMenuBody m_44[4] replace padding (size check kept, 0xF0).
- include/frontend/menuflow.h: C_vt_003AC1C4 m_data[8] -> m_18 (const unsigned char *), m_1c (bool), m_data[3]; size unchanged.
- include/frontend/p17_fe.h: CSeriesNextView::Restart(bool undo) added (0x2D4B0; this=EDX, undo=AL). Final link needs it mapped to CSeries::Restart like Slot5.
- harness/frontend/online/C_vt_003ABE54.copy.cpp: Utf8ToUnicode real body renamed Utf8ToUnicode_realBody via #define; stand-in with the game convention (dst=EAX, src=EDX, size on stack) defined there.
- src/frontend/flow/flow_018.cpp declares g_fe_463D4C, g_fe_463D52 (bytes at 0x463D4C/0x463D52) and static kSeq* arrays standing for rdata 0x38D4EC..0x38D508.

symbols.csv rows
0x00098050,COnlineScreen3ABE54::Activate,func,this=stack ret 4,likely,p385_fron,keyboard screen activation; NONMATCHING
0x0006B920,C_vt_003AC1C4::OnMessage,func,thiscall this=ecx ret 0x10,likely,p385_fron,message sequence state at g_menuFlow+0x240; NONMATCHING layout
0x00463D4C,g_fe_463D4C,data,,likely,p385_fron,byte read by C_vt_003AC1C4::OnMessage
0x00463D52,g_fe_463D52,data,,likely,p385_fron,byte read by C_vt_003AC1C4::OnMessage ENTER
0x0038D4EC,kSeq4EC,data,,likely,p385_fron,screen code sequence ending with 3 (also 0x38D4F0..0x38D508 dwords)

ctxpack gaps
- Pack gave no field names for [this+4/8/0xc/0x20] of the keyboard screen (caller-set inputs) or the body array layout; had to read callers 0x6D100 and SMenuBody by hand.
- Pack lists the Utf8ToUnicode stand-ins of other TUs but not that ABE54.copy.cpp already compiles the real (wrong-convention) body.
- g_menuFlow member m_state228 is private; ENTER's compare needed `(char*)&g_menuFlow + 0x228`.

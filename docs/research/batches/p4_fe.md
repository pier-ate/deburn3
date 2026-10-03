p4_fe report

va | size | status | attempts | note
0x0008D760 | 0x24 | MATCH | 2 | int return (callers test al); free fn XNetLinkTakePending(CXNetLink*), this=EAX
0x000D5DA0 | 0x25 | MATCH | 1 | C_vt_003AB5D0::Func_D5DA0(a,b,c): if (m_active) Release(); Func_D4700(a,b,c)
0x000D44D0 | 0x108 | MATCH | ~6 | BuildPromptLabelFlag(w, bool flag), this=EDI, flag=AL
0x000D42E0 | 0xED | MATCH | ~3 | BuildPromptLabelLeft(w)
0x000D4080 | 0xF8 | NONMATCHING | 8+ | BuildPromptLabelAlt: only xmm assignment of the anchor x (game xmm1 + copy xmm6; ours xmm6 + copy xmm0) and anchor local stores
0x000D43D0 | 0xFF | MATCH | ~3 | BuildPromptLabelRight(w)

New matching rules
- A callee's XMM clobber set is part of its interface: the game keeps the 0.5f constant in xmm4 across Alloc/SetupFontText/SetupButton because the real SetupFontText (0x1C1B20) uses xmm0-xmm3. The stand-in must clobber xmm3 too: add `__asm xorps xmm3, xmm3` at its end (keeps height in xmm2). Do not use extra float arithmetic (moves height to xmm3) or CONV_STACK on the stand-in at this call site.
- Order locals as the game's loads appear: layer = w->m_layer first, then texId = g_feTextureId (the first-declared int goes to EBX; texId then spills at [ebp-4]); then x computed before the lazy Alloc; build `CVec2 pivot` before `CVec2 textPos(x,y)` (store order).
- Two additions in a chain: `x = size*0.5f + 5.0f; x += anchor.x;` as separate statements (single expression reassociates and reads the constants in the wrong order).
- A struct copy `CVec2 a = g_global;` becomes integer moves; load `float ax, ay` separately and `CVec2 anchor(ax, ay)` right before the call.
- Draw callback 0x1C51A0 = g_2dTextDrawB[0]; passed as immediate.

Split corrections
- 0xD44D0: start list has a false start at 0xD4500 (inside the function; real extent 0xD44D0-0xD45D8, size 0x108 not 0x2F). The harness matched the whole function anyway. Remove 0x000D4500 from config/function_starts_vtable_agent.csv.

Merge items (header owners)
- include/frontend/widgetmgr.h: added `void Func_D5DA0(int a, int b, int c);` to class C_vt_003AB5D0 (declaration only).
- The four prompt-label builders are free functions BuildPromptLabelAlt/Left/Right/Flag(C_vt_003AB5D0 *w[, bool]) defined in src/frontend/widgets/C_vt_003AB5D0.cpp; they reach members by CFeWidget::Raw<>(offset) (offsets 0x28/0x54, 0x7C/0x90, 0x84/0x98, 0x80/0x94). Replace by named members when C_vt_003AB5D0's layout is filled in.
- externs declared locally in the .cpp: g_feLayoutPos[] (0x00407EB0, CVec2 pairs; used indexes 2,3,4,6), g_feFadeColour2 (CVec4 0x00557950 = g_feFade+0xD0), DrawFeTextCB (0x001C51A0 text draw callback = g_2dTextDrawB[0]). Move to a header (feicons.h / screenmgr.h) when their owners are known.
- g_xnetLink extern (CXNetLink, 0x0057BC28) is used by harness only through alternatename.

Harness files created
- harness/frontend/screens/C_vt_003ABF14.drv.cpp, harness/frontend/widgets/C_vt_003AB5D0.drv.cpp (includes the real src/frontend/render/render_001.cpp for SetupButton).

Proposed symbols.csv rows
0x0008D760,XNetLinkTakePending,function,custom(this=EAX),likely,p4_fe,reads and clears CXNetLink+0xC6; returns (+0xC5 && old +0xC6) as int
0x000D5DA0,C_vt_003AB5D0::Func_D5DA0,function,member ret 0xC this=ESI,likely,p4_fe,Release if active then Func_D4700
0x000D4080,BuildPromptLabelAlt,function,custom(this=EDI),likely,p4_fe,prompt label text 0xBFA + button 3 at g_feLayoutPos[6]
0x000D42E0,BuildPromptLabelLeft,function,custom(this=EDI),likely,p4_fe,prompt label text 0x147 + button 3 at g_feLayoutPos[2]
0x000D43D0,BuildPromptLabelRight,function,custom(this=EDI),likely,p4_fe,prompt label text 0x1C7 + button 3 at g_feLayoutPos[4]
0x000D44D0,BuildPromptLabelFlag,function,custom(this=EDI flag=AL),likely,p4_fe,prompt label text 0x1C5/0x1C6 + button 8 at g_feLayoutPos[3]
0x00407EB0,g_feLayoutPos,data,,likely,p4_fe,CVec2 table of prompt anchors (idx2 (64 336) idx3 (0 91) idx4 (0 119) idx6 (0 104))
0x00557950,g_feFadeColour2,data,,likely,p4_fe,CVec4 colour = g_feFade+0xD0

Context pack gaps
- Pack's task size for 0xD44D0 (0x2F) vs real 0x108 (pack noted it, but task header did not).
- Pack did not say the 0xD4080/0xD42E0/0xD43D0/0xD44D0 helpers take this in EDI as a C_vt_003AB5D0 (inferred from callers in 0xD4700) nor that 0x407EC0.. is a CVec2 table; pack lacked xmm clobber info for SetupFontText (disassembled 0x1C1B20 myself).
- harness FUNCTION annotations must be in address order within the file (I misread output headers, which follow their diff block).
- Unrelated pre-existing failures seen in progress: screens_006 (unresolved FindVehicleIndex), widgets_008 0/1.

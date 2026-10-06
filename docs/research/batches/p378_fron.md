p378_fron report (1/4 MATCH)

va | size | status | attempts | note
0xE0440 | 0x2f5 | MATCH | 2 | Func_E0440: fade 4x3 slot sprites + slot at +0x80; do/while with s[-2],s[-1],s[0] from base +0x48 reproduces the strength reduction. g_feFadeRate (0x5715F0) extern, defined in driver.
0xE1F10 | 0x299 (batch 0x2b4) | NONMATCHING | 6 | switch/calls/layout match; ours keeps a zero in EDI for state 6 (5 zero uses) where game uses immediates; state 5 stores m_704 before the compare (game: compare, spill t, store). Signature now float dt (was int arg).
0xA5AA0 | 0x2d2 | NONMATCHING | 3 | PollTermsText: structure matches; text-box param block same unsolved region as OnlineTermsShow/PollTermsPrompt (game: text EDI, texture ECX->EBX, box ESI; ours text EBX, texture ESI, box EDI, font loaded first).
0xCD7F0 | 0x2b9 (batch 0x2dc) | NONMATCHING | 6 | Func_CD7F0 now returns bool (mov al,1 at ret). Prologue, language switch and heap carve match; UV block: game puts min at [ebp-0x10], max at [ebp-8], x in XMM4/y XMM3 and multiplies a copy of iw; ours min at -8 and copies x.

TU counts after: C_vt_003AB4D0 10/26 (was 9), C_vt_003AB5A8 12/24 (unchanged), C_vt_003AC0C0 7/13 (unchanged). Dependents re-run: screens_013 1/2, C_vt_003AC0F0 12/14, frontend online_004 13/23 (no compile break).

New matching rules / observations
- A global held in a callee-saved-looking role: Alloc stand-in tiny leaf (layer*4+parent+this) kept EDX alive across the call and moved text/texture registers in 0xA5AA0; replaced harness/frontend/online/C_vt_003AC0C0.stubs.cpp Alloc with the real-body copy (as C_vt_003ABE34.enter.cpp). All previously matching functions of the TU still match.
- #pragma inline_depth(0) also stops Raw<T>() and other tiny inline helpers: do not use it around a whole member function just to get a header inline (GetLayoutPoint) out of line.
- movsx of the state byte (0x8E4) means a signed char field; header still says bool m_8e4 (used Raw<signed char>).

Split corrections: none. Size notes: 0xE1F10 ends at 0xE21A9 (batch said 0x2b4); 0xCD7F0 ends at 0xCDAA9 (batch said 0x2dc). Both ends are the jump-table/data after the function.

Merge items (include/ additions/changes)
- include/frontend/C_vt_003AB4D0.h: added Func_E12D0(float t, bool flag) [0xE12D0 this EAX, ret 8], Func_DAED0() [this stack], Func_DD9C0() [this EAX], Func_DB4E0() [this stack]; CHANGED Func_E1F10(int arg) -> Func_E1F10(float dt) (only caller Slot0 updated; stand-in removed).
- include/frontend/C_vt_003AB5A8.h: CHANGED void Func_CD7F0() -> bool Func_CD7F0(); the 7 harness stand-ins updated (harness/frontend/online/C_vt_003ABE14.state1.cpp, C_vt_003ABF94.act.cpp, C_vt_003AC0F0.drv.cpp, online_004.drv.cpp, screens/screens_013.drv.cpp, screens_016.drv.cpp, screens_019.drv.cpp).
- New externs in src (need a definition in ltcgfull): g_feFadeRate 0x5715F0, g_fe57173C 0x57173C (float, dynamic init), g_fe571668 (already existed), g_feGlyph tables defined in src/frontend/widgets/C_vt_003AB5A8.cpp (g_feGlyphOrigins, g_feGlyphSize, g_feAtlasSize at 0x407960..0x407A3C; g_feGlyphUv at 0x570E80).
- Harness edits: C_vt_003AB4D0.drv.cpp (removed E1F10/E0440 stand-ins; added E12D0/DAED0/DD9C0/DB4E0, g_feFadeRate, g_fe57173C), C_vt_003AB5A8.drv.cpp (ProviderCD7F0, g_language, g_feTextHeap), C_vt_003AC0C0.drv.cpp (removed PollTermsText stand-in; added 498 Release/ScrollUp/ScrollDown, NumRows, lobby session stubs, input stand-ins via #include of C_vt_003ABF9C.input.cpp), C_vt_003AC0C0.stubs.cpp (Alloc real body).

Proposed symbols.csv rows
0x000E1F10,C_vt_003AB4D0::Func_E1F10,func,thiscall_eax_stack1,medium,p378_fron,per-state update of the picker (switch on +0x8E4; states 5/6 slide in/out)
0x000E0440,C_vt_003AB4D0::Func_E0440,func,this_esi_stack1,high,p378_fron,fades the picker slot sprites' alpha by g_feFadeRate*dt
0x000E12D0,C_vt_003AB4D0::Func_E12D0,func,this_eax_stack2_ret8,low,p378_fron,called with (t flag) from E1F10; not decompiled
0x000DAED0,C_vt_003AB4D0::Func_DAED0,func,this_stack_ret4,low,p378_fron,called from E1F10 state 5; not decompiled
0x000DD9C0,C_vt_003AB4D0::Func_DD9C0,func,this_eax,low,p378_fron,called from E1F10 state 6; not decompiled
0x000DB4E0,C_vt_003AB4D0::Func_DB4E0,func,this_stack_ret4,low,p378_fron,called from E1F10 state 3; not decompiled
0x000A5AA0,COnlineScreen3AC0C0::PollTermsText,func,thiscall_eax,medium,p378_fron,terms text state 10: accept sends TOS ack, back leaves, up/down scroll
0x000CD7F0,C_vt_003AB5A8::Func_CD7F0,func,thiscall_ecx_bool,medium,p378_fron,builds keyboard glyph UVs per language (g_language 4..11) and carves text heap buffers
0x005715F0,g_feFadeRate,data,,medium,p378_fron,float multiplied by dt in Func_E0440 (dynamic init)
0x0057173C,g_fe57173C,data,,low,p378_fron,float scale used by E1F10 state 1 (dynamic init)
0x00407960,g_feGlyphOrigins,data,,medium,p378_fron,5 x 8-float glyph origin tables chosen by g_language
0x00407A00,g_feGlyphSize,data,,medium,p378_fron,8 floats 13 15 13 15 28 28 28 28
0x00407A20,g_feAtlasSize,data,,medium,p378_fron,8 floats 128 32 128 32 128 64 128 64
0x00570E80,g_feGlyphUv,data,,medium,p378_fron,4 x (min,max) CVec2 UV rects built by Func_CD7F0

Pack corrections / gaps
- ctxpack listed stand-ins "drv.cpp:132/171" for E1AF0/E12D0/DD850 that do not exist (E12D0, DAED0, DD9C0, DB4E0 had none; E0440/E1F10 stand-ins were the only ones).
- ctxpack did not say 0xE1F10/0xCD7F0 callee signatures (E12D0 args order) - read from the pushes.
- tryfn.py prints the diff of a function BEFORE its status line and for whole TU; no per-function filter; I used harness.py --only (the diff for the target is the block above its label).
- Jump-table extent is reported correctly; 0xCD7F0/0xE1F10 batch sizes include table/padding bytes after the function end.

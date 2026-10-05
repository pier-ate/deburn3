p288_fron report
================
va         | size  | status         | attempts | note
0x000E0CA0 | 0x1db | NONMATCHING    | 5 | C_vt_003AB4D0::Func_E0CA0. this EAX->EDI, DC3E0 call, Play args (m_countBusy=60 store, id 0x8ED9B9DFCF600000, vol 0, pitch 1) match. Game reloads m_region/m_pos after the m_18/m_1C stores and shares one load between the 2nd/3rd box lookups; ours loads region once (EDX) for all three; XMM allocation differs (scale in XMM2 in game).
0x000CDAD0 | 0x1dc | NONMATCHING    | 8 | C_vt_003AB5A8::Func_CDAD0. Frame 0x28, convention (this EBX, char arg on stack, ret 4), all calls and stores match. Left: CVec2 locals of the two blocks sit in reverse slot order (game: block1 anchor/pivot/size ascending at S+8/+0x10/+0x18; block2 pivot,size,anchor,colour ascending), `push edi` after `inc eax`, `lea edi,[+0x3080]` before the ecx/eax loads of the 75-byte fill, flag xor loads [+0x18] into DL first.
0x000ED6C0 | 0x1dc | not-attempted  | 0 | C_vt_003AB4A8::Func_ED6C0 (widgets_009): big SSE loop (XMM4-7 live, CVec4 copy, FeTextCharPos/Size calls); out of tool budget. Semantics noted: flags(+0x30)&1 else return; &2 -> m_10->SetupPanelEx(&m_0c->size,&zero,m_0c,0x1f,0) and return; &8 -> loop i from ((~flags>>4)&1) to m_20->count(+8) setting sprite m_18[i] pos/size/colour from FeTextCharPos/FeTextCharSize and the hud grid (g_hudGridRight-g_hudGridLeft)*32, scale 19/38, draw cb 0x48430.
0x000E0250 | 0x1e2 | NONMATCHING    | 4 | C_vt_003AB4D0::Func_E0250(float dt). Game: this on the stack ([ebp+8], ret 4), dt in XMM0; ours this=EAX copied to ESI, dt on the stack (same unsolved convention as 0xE0080). Body (timer += dt, start 0x571724, E09F0 / E0740, clamp(t-start,0,0.8)*1.25, EventFirstId->GetEventTrack->GetTrackPoint -> FeSlotSlideTo/From) follows. tried: timer += dt, named sum local, no dt reassignment.

Matched 0 / attempted 3 / assigned 4. progress.py (C_vt_003AB4D0 8/19, C_vt_003AB5A8 12/21, C_vt_003AB5D0 6/10): no regressions.

New matching rules / observations
- TU-local floats 0x570DE4-0x570E6C (C_vt_003AB5A8) are static float dynamic initialisers in the TU, not hconst headers: 48, 200, 192, 561, 184, 48+4, 200+7, 192+7, 512, 150 in XCU order (kPanelW...kBarH in src).
- 0x5716DC=416.0, 0x571610=656.0, 0x571778=400.0, 0x571724=0.4 are TU-local dynamic floats of C_vt_003AB4D0 (declared extern in src; the driver defines them and escapes them).
- A stand-in that must NOT keep XMM2 across it (real callee uses/clobbers it): end with g_feClob() (SetupAnchoredRect stand-in) - fixed the re-zeroing `xorps xmm0` in 0xCDAD0.
- A `this`=EDI stand-in (0xDC3E0): add an int local used twice after the opaque call (takes ESI), this then gets EDI.
- CVec2 locals in inner `{}` blocks of one function share/reuse stack slots (frame 0x48 -> 0x28 in 0xCDAD0); slot address order is not the declaration order (tried both).
- SetupPanelEx(anchor=ECX, pivot=EDX, size=ESI; this, a, b on the stack) and SetupAnchoredRect(size=EAX, pivot=ECX; this, data, anchor, colour on the stack): argument order confirmed against 0xCDAD0 push sequence.

Split corrections: none.

Merge items (headers, additions only except noted)
- include/frontend/C_vt_003AB4D0.h: added Func_E0250(float), Func_E0740(), Func_DC3E0(), Func_E0CA0().
- include/frontend/C_vt_003AB5A8.h: CHANGED `void Func_CDAD0(int arg)` -> `bool Func_CDAD0(char arg)` (game returns AL=1, reads the arg byte); only the src call in Func_CDDD0 and the old driver stand-in used it (stand-in removed). Added Func_CE2B0() (this EDI).
- src/frontend/widgets/C_vt_003AB4D0.cpp now references externs g_fePickStart, g_feLayoutRefW, g_fe571610, g_fe571778, g_fe4A1D64: ltcgfull needs definitions (driver defines them for the harness only).
- harness/frontend/widgets/C_vt_003AB5A8.drv.cpp: removed the Func_CDAD0 stand-in; added Func_CE2B0, SetupAnchoredRect stand-ins, real SetupPanelEx via ../../../src/net/net_004.cpp, DrawFePanelEx.
- harness/frontend/widgets/C_vt_003AB4D0.drv.cpp: added Func_E0740/Func_DC3E0 stand-ins, raw-storage g_events/g_eventGroups/g_layoutBoxes, GetEventTrack/GetTrackPoint stand-ins, CallE0250/CallE0CA0 helpers.

Proposed symbols.csv rows
0x000E0250,C_vt_003AB4D0::Func_E0250,function,thiscall-custom(this stack; dt xmm0; ret 4),medium,p288_fron,reveal timer update; slides the two picker slots to the event track point
0x000E0CA0,C_vt_003AB4D0::Func_E0CA0,function,this=EAX,medium,p288_fron,sets picker scale/offset from the current layout box and resets scroll state
0x000CDAD0,C_vt_003AB5A8::Func_CDAD0,function,this=EBX; arg stack; ret 4,medium,p288_fron,builds the music-player panel sprites and resets text editing state
0x000ED6C0,C_vt_003AB4A8::Func_ED6C0,function,this stack; ret 4,low,p288_fron,lays out the arrow/text sprites (not decompiled)
0x00571724,g_fePickStart,data,float 0.4,medium,p288_fron,TU-local dynamic float of C_vt_003AB4D0
0x005716DC,g_feLayoutRefW,data,float 416.0,medium,p288_fron,TU-local dynamic float of C_vt_003AB4D0
0x00571610,g_fe571610,data,float 656.0,low,p288_fron,TU-local dynamic float of C_vt_003AB4D0
0x00571778,g_fe571778,data,float 400.0,low,p288_fron,TU-local dynamic float of C_vt_003AB4D0
0x004A1D64,g_fe4A1D64,data,float,low,p288_fron,float next to g_fe4A1D68

ctxpack gaps
- Globals "?" in .data (0x570xxx, 0x5716dc...) were TU-local dynamic floats; ctxpack could print the initialiser (found by searching the bytes `f3 0f 11 05 <addr>` and reading the preceding load) instead of 0.0.
- tryfn.py output prints the label line AFTER its diff block (easy to misattribute).
- Pack missed that 0xDC3E0 / 0xE0740 / 0xCE2B0 needed declarations and stand-ins in this driver.

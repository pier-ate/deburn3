p444_mix report

va | size | status | attempts | note
0x000E0740 | 0x2a5 | NONMATCHING | 5 | C_vt_003AB4D0::Func_E0740 drafted in src/frontend/widgets/C_vt_003AB4D0.cpp (full body from the disassembly, all callees/globals checked against operands). Differs: game this=EBX direct (never saved), root=ESI, slot=EDI, frame 0x30; ours this=EAX copied to EDI, slot=EBX, 3 saves, frame 0x3c. Tried: FeSlotSlideTo stand-in using slot twice after the clobber (slot lands in ESI, not EDI), an extra live local in that stand-in (this went to the stack, root spilled into the dead this slot), a direct ALIGN_PROVIDER caller helper. TU still 10/30 (no change).
0x00097520 | 0x2ab | NONMATCHING | 4 | COnlineScreen3ABF84::Refresh drafted in src/frontend/online/C_vt_003ABF84.cpp. 3/4 TU (3 prior matches kept). Structure, calls, branch order, loop compares (int-cast pointer compares give the game's jl) match; differs: m_49 test layout (game puts the search loop after `xor eax,eax; jmp`), 0x96FE0 row arrives in EDX in the stand-in (game EAX; stand-in problem), text-record copy scheduling (game loads m_00 first, interleaves int moves of +0x10..+0x1C, centre CVec2 at esp+0x18).
0x0017CBB0 | 0x2b5 | not-attempted | 0 | CModelFx1::Update (debug box draw: 6 CRGBA::Set, 8 vertices of stride 0x20, DrawPrimitiveUP-like 0x1D7D50(5,6,ptr,0x20)). Out of tool-call budget. Notes for the next attempt: a stand-in with the body is in harness/vehicle/vehicle_009.drv.cpp (this=EBX recipe); the real definition belongs in src/fx/C_vt_003B122C.cpp and the vehicle_009 driver's stand-in must go when it lands; its caller 0x18BF70 (vehicle_009.cpp UpdateLights) is NONMATCHING because of the EBX re-homing, so check that TU.

New matching rules / observations
- A rolled pointer loop whose bound is another array's field address (`cmp ecx,0x4688b4; jl`) matches the game's signed `jl` only with int-cast compares: `(int)&r->m_player < (int)&g_onlineBoard[8].m_player`; plain pointer compares give `jb`.
- `test cl,dl; jne; or [flag],ecx` followed by an unconditional store to the same static = `static CVec2 s_pos;` (CVec2 has a trivial user ctor, so a guard byte is emitted) then `s_pos = g_trackPoints[i]`; pos is copied again into a local (0xE0740, statics 0x7547F0/F4, guard bit at 0x7547F8).
- Stand-in for a stdcall + EAX-register callee (0x96FE0): the first param still landed in EDX when the stand-in sums row+mode; not solved.

Split corrections: none.

Merge items (include/ additions/changes, all in screens_C_vt_003ABF84.h, owner of that header)
- SOnlineBoardRow: m_pad30[0x38-0x30] replaced by `char m_pad30[4]; const struct CPlayerKey *m_player;  // +0x34` (size still 0x38, CheckSize added). The row key is compared with &g_localPlayerKey.
- COnlineScreen3ABF84: m_pad04[0x50-0x04] replaced by m_pad04[0x48-0x04], bool m_48, bool m_49, m_pad4A[6] (size 0x50 CheckSize added).
- No existing function signature changed.

Harness changes
- harness/frontend/widgets/C_vt_003AB4D0.drv.cpp: removed the Func_E0740 stand-in, `#define FE_FONTTEXT` (real SetupFontText body + g_font), FeSlotSlideTo stand-in now uses slot twice after the clobber (slot ESI), CallE0740() helper in HarnessEntry.
- new harness/frontend/widgets/C_vt_003AB4D0.e0740.cpp: g_trackPoints, g_textBank, g_feTextureId, g_feTexture464514, EventKindText, Draw2DTextB, Draw2DSprite, SetImage (fe_setimage.h).
- new harness/frontend/online/C_vt_003ABF84.refresh.cpp (widgetMgr storage, Alloc, ED140/ED6C0/96BA0/96FE0/FormatWithText/IntToWStr/SetPromptText stand-ins and globals); drv.cpp lost its Refresh stand-in.
- Not done: no other driver that includes these src files was grepped beyond the include scan; progress.py run for C_vt_003ABF84 (3/4), C_vt_003AB4D0 (10/30), C_vt_003AC150 (8/14), C_vt_003AC084 (1/2), screens_026 (17/22): all build.

Globals used by the new code that have no declaration in include/ (declared locally in the src files): g_feTexture464514 (0x464514, g_carSlots+0x4FC), g_feCaptionColour (0x557A00 inside g_feFade: second copy in an MVP link, should become a member name), g_fe_56D250 / g_feBoardRecordTemplate (CFeTextRecord), g_fe_4682E8 (UTF16 buffer), g_fe_4678E0 (3-pointer cell-draw record). The static s_pos in Func_E0740 is 0x7547F0.

Proposed symbols.csv rows
0x00096BA0,Func_96BA0,function,stdcall,low,p444_mix,COnlineScreen3ABF84 helper: takes the screen on the stack (ret 4); called by Refresh
0x00096FE0,Func_96FE0,function,stdcall,low,p444_mix,COnlineScreen3ABF84 helper: row in EAX and mode on the stack (ret 4); copies a CFeTextRecord into the 0x56C850 array
0x00464514,g_feTexture464514,data,,low,p444_mix,badge texture pointer used by C_vt_003AB4D0::Func_E0740 (g_carSlots+0x4FC)
0x0056D250,g_fe_56D250,data,,low,p444_mix,CFeTextRecord (0x50 bytes) built by COnlineScreen3ABF84::Refresh from the 0x56D850 template
0x004682E8,g_fe_4682E8,data,,low,p444_mix,UTF16 caption buffer written by Refresh (optional minus sign then IntToWStr)
0x004678E0,g_fe_4678E0,data,,low,p444_mix,three pointers (cell text draw 0x1C3DB0, 0x1C4850, record 0x56D250) set by Refresh

ctxpack gaps
- The pack lists g_widgetMgr-relative fields as absolute globals (0x5501F0 = g_widgetMgr.m_w0070.m_sel, 0x550886 = m_isVehicle, 0x55496A/B = m_w4A30 m_active/m_0B); the draft had to translate them.
- tools/tryfn.py prints every function's diff of the TU, not only the target; I used a small section extractor (build/agent_p444_mix/sect.py).
- Callee conventions for 0x96BA0/0x96FE0 were "same TU, not decompiled"; the pack could mark ret-N + EAX as stdcall-with-register.

Report p403_fron

va | size | status | attempts | note
0x000C24E0 | 0x3af (batch said 0x3cc) | NONMATCHING | ~9 | C_vt_003AB5B8::Slot0. Frame, switch, all colour stores and both lerp loops match structurally; only (a) the game reloads *sp into ECX for the out-of-line Max call so the case arms take EDX/EAX/ECX in rotation (ours EAX first) and (b) in the first lerp loop the game keeps the state in ESI and computes (state+7)*16 at run time, we fold state==1 into constants.
0x000C28B0 | 0x4d5 | NONMATCHING | 3 | C_vt_003AB5B8::Release. Prologue and first Free + first inlined unlink match; from the second FreeInline on, list/neighbour are in ECX/EDX in the game and EDX/ECX in ours (same ECX/EDX swap as 0xB5AE0).
0x0007AF50 | 0x39c (batch said 0x3d0) | NONMATCHING | 4 | C_vt_003ABFBC::Slot0. Back/cursor/value-row arms match; the forward-fade tails differ (game: one copy of the phase stores for cases 0/1, one for cases 2/3, one shared sound tail; ours expands per case).
0x00070400 | 0x3bf (batch said 0x3d9) | NONMATCHING | 3 | C_vt_003ABE4C::Func_70400. Written in full (states 2/3/6, key table), but no `push ecx` pad / `push edi` and a different block layout; driver alignment context unresolved.

Counts: 0 matched / 4 attempted / 4 assigned. Progress runs were not repeated (budget): existing matches in the touched TUs (Func_709E0, RaiseGoalCounter, Adjust) were still MATCH in the tryfn output.

New matching rules / observations
- Calling Max (0x11510) out of line without losing the inlining of the rest of the function: put `#pragma inline_depth(0)` only around a tiny `static __forceinline int MaxOutOfLine(a,b){return Max(a,b);}` and restore inline_depth() right after; the wrapper is then expanded into the caller with the call kept. (A function-wide inline_depth(0) turns every Raw<>, CVec4 copy and Lerp into calls.)
- Do not use Raw<> templates together with inline_depth(0); use direct casts.
- A named CVec4 zero local shared between two arms (SetZero4(zero) per use) reproduces one 16-byte slot; two separate zero locals cost an extra slot (frame 0x44 vs 0x34).
- A pointer-walking loop `for (n=4; n; n--, sp++, pp+=2)` with the colour/state tables addressed as (char*)this+K every time (no hoisted local pointers) reproduces the game's ESI/EDI/EBX homes.
- A stand-in for an EAX/EDX-record original (Profile_1BFD0 / Profile_1C1D0) must use the record only before its single clobbering call; using it after makes LTCG put the caller's value in ESI and disturbs every case arm.

Split corrections
- The ctxpack sizes are the disassembly extents: 0xC24E0 ends at 0xC288F, 0xC28B0 at 0xC2D85, 0x7AF50 at 0x7B2EC (jump tables follow at 0x7B2EC / 0x7B30C), 0x70400 at 0x707BF (tables at 0x707C0 / 0x707CC). No TU range corrections.
- config/tu_split.csv puts 0x1BFD0 inside render2d_001 (0x1BF590..) while the pack lists profile_001.cpp as its TU.

Merge items (headers)
- None edited. New local declarations in .cpp: g_fe_4A1D44, Profile_1BFD0, Profile_1C1D0 (awarddebug.cpp); g_saveFlowMaster (C_vt_003ABE4C.cpp); TextSlice style raw offsets remain (MERGE ITEM: name COnlinePlayerInput +0x10/+0x1C/+0x40/+0x58 pad words; C_vt_003AB5B8 +0x10 sprite array, +0x50 states, +0x70 colour presets, +0xE0 timer).
- Added harness files: harness/frontend/screens/awarddebug.slot0.cpp (new stand-ins: Profile_1BFD0, Profile_1C1D0, CSfxPlayer::Play, CFeListPos::Next, globals g_onlinePlayers etc.). Drivers edited: awarddebug.drv.cpp (removed the empty Slot0 stub, added HarnessSlot0), C_vt_003AB5B8.drv.cpp (removed Slot0/Release stubs, added g_vtKeep and HarnessSlot0/HarnessKeep), C_vt_003ABE4C.drv.cpp (stand-ins StartSlot, SetState, raw g_saveFlow/g_saveFlowMaster storage, HarnessEntry4).

Proposed symbols.csv rows
0x000C24E0,C_vt_003AB5B8::Slot0,function,thiscall,medium,p403_fron,colour state machine of the widget (4 sprite pairs)
0x000C28B0,C_vt_003AB5B8::Release,function,thiscall,medium,p403_fron,frees 16 sprites in two layers
0x0007AF50,C_vt_003ABFBC::Slot0,function,thiscall,medium,p403_fron,debug unlock menu input
0x0001BFD0,Profile_1BFD0,function,custom(EAX=record),low,p403_fron,unlock everything (called by debug menu row 0)
0x00070400,C_vt_003ABE4C::Func_70400,function,custom(ESI=this;ECX=key),medium,p403_fron,save-confirm key handler

Context pack gaps
- The pack did not show the jump-table contents (had to xbedata them) nor the full disassembly (needed xbedis after the truncation); a "tables" section would help.
- For Func_70400 the pack gave no stand-ins for CSaveJob::StartSlot / CStateMachine::SetState suited to this TU and no alignment hint for the driver (callers 0x64580 realign8).
- 0x7AF50: the pack did not point out that FeStartScreenForward/Back (0x63A80 / 0x63B00) are inlined here (found via the constants in loadscreen.cpp).

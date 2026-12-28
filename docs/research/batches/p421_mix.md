p421_mix report

va | size | status | attempts | note
0x00080730 | 0x29f | NONMATCHING | 5 | OpenDetail (src/frontend/screens/screens_020.cpp). Structure matches (all the calls, constants, switches). Differs: screen/a homes swapped (game ebp=screen, esi=a), the caption SetText tail registers (game edx, ours eax) and the lo/hi id loads (game lo first). Tried: explicit per-arm ifs, forceinline switch helper (default before case 0), goto-shared SetText, lo/hi locals.
0x00082FC0 | 0x2a1 | NONMATCHING | 4 | C_vt_003AC0D0::Func_82FC0 (screens_022.cpp). Draft complete. The harness build keeps this on the stack (ret 8, ebp frame without the and-esp realign16) where the game has this=EAX, x on the stack, ret 4, and esp,-16. Tried ALIGN_PROVIDER, a 16-aligned local in the Open stand-in, a `self` copy of this. Body shape (store order, expanded Open block, inlined SetItemOn loop) not yet compared because of the prologue shift.
0x0008C670 | 0x2a2 | not-attempted | 0 | cdecl callback (no direct callers; slot 69 virtual call, 4 stack args [ebp+8],[ebp+0xC],[ebp+0x14],[ebp+0x18]; and esp,-16; sub esp,0x104), SIMD sprite layout loop over obj->count (+0x40) calling CFeSprite::SetImage 0x1C19A0 and the sprite draw pointer. Too large for the budget after the other three; no src written (screens_030.cpp holds only BoardShow).
0x0008BD20 | 0x2c2 | NONMATCHING | 3 | BoardShow (screens_030.cpp). Frame (and esp,-16; sub esp,0x24) matches; 124 differing lines: template-record load hoisting/copy order, the cell-constant store order, the three CVec2 temporaries behind Func_ECB60's pointers are guessed. Found that the game reaches rows through other names (0x56C880/0x56C884/0x56C898 by row*0x50, 0x56C988/0x56C9D8 by absolute address) and steps as a flat SFeStep[row] (stride 12).

Matched 0 / attempted 3 / assigned 4. Progress runs (screens_020, screens_022, screens_030, C_vt_003AC1F4): no regression (C_vt_003AC1F4 OnMessage 0x69210 was already NONMATCHING).

New matching rules / findings
- 0x80730's second-level switch (mode 0 = tracks, 1..2 = vehicles, else none) is `switch (m) { case 1: case 2: veh; break; default: zero; break; case 0: tracks; break; }` (game: test; je tracks-last; jle zero; cmp 2; jg zero; vehicles, then zero, then tracks). The case 0 arm joins at one shared push tail.
- 0x80730 caption: case 2 and case 1 share one SetText call tail placed at case 2 (case 1 jumps back to its `push edx`); a goto label inside case 2 reproduces the jump direction but changes the register that carries the text pointer (edx -> eax).
- 0x82FC0 inlines SetItemOn (0xF0CB0) as `type = Items()[i].type; if (type != 0 && type != 6) SetItem(i, !padSwitch[p], g_fe_572104[type])`, once for the local player and in a 4-iteration loop otherwise; the x-true arm also inlines a part of Open (0xB9620): m_64 = g_feFlag_55927D, m_active = 1, m_0B = 0, m_style = 7, m_fade = m_fadeTime = -1, m_68 = 0, g_feHeapLayers[layer+2].mode = 0x10, [layer+1].mode = 8.
- 0x8BD20: the row array (CFeTextRecord, 0x50 bytes), the 0x56C880/84/98 fields, and the step table are written through different names than the copy of the template, so store forwarding does not delete the template copy of m_30/m_34 (game keeps both stores).

Split corrections
- none.

Merge items for header owners
- include/frontend/flowscreens.h: OpenDetail 0x80730 now returns bool (was void): `mov al,1` on every path. Updated the declaration and the stand-in in harness/frontend/flow/C_vt_003AC1F4.drv.cpp (returns true). Callers ignore the value. CDetailView needs named members for +0x04 (mode) and +0x08 (index); screens_020.cpp uses two local accessors DetailMode/DetailIndex.
- include/frontend/screenmgr.h C_vt_003AC0D0: m_08[0x50] is SMenuBody[4] (0x14 bytes each, from +0x08) and +0x04/+0x06 are the SMenuHeader pair; screens_022.cpp reads them through casts.
- include/frontend/online/screens_C_vt_003ABF04.h or a new header: the board tables SFeCell/SFeStep and the extern declarations used by screens_030.cpp are duplicated from src/frontend/screens/C_vt_003ABF04.cpp (identical layouts); a shared header would remove the copy.
- New externs used without a header: g_fe_559F8C (also in loadscreen.cpp, C_vt_003ABE7C.cpp), g_fe_3EAFD8 (0x3EAFD8, vibration menu item records), g_fe_56D850/g_fe_56C850 (CFeTextRecord, 0x56D850 template, 0x56C850[9]), g_fe_56C880/84/98, g_fe_56C988/9D8, g_fe_56E008/56DFA0/56DDE4/56E000, BoardRowText (0x8B440, no arguments, placeholder name).

Proposed symbols.csv rows
0x0008B440,BoardRowText,function,cdecl,low,p421_mix,called first by BoardShow 0x8BD20 after InitBoardLayout; no arguments (same TU as 0x8A0E0; text rows of the board)
0x0003EAFD8,g_fe_3EAFD8,data,,low,p421_mix,vibration menu item records (SMenuBody.items of C_vt_003AC0D0::Func_82FC0)
0x0056D850,g_feBoardRecordTemplate,data,,medium,p421_mix,CFeTextRecord template copied per row by BoardShow 0x8BD20
0x0056C850,g_feBoardRecords,data,,medium,p421_mix,CFeTextRecord[9] results board records (0x50 each)

Context pack gaps (for tools/ctxpack.py)
- OpenDetail's convention line did not say this/a/b roles; the caller's set-up (eax=a, ebx=b, stack=screen) had to be read from the caller site.
- 0x82FC0: the pack lists callees' alignment but not which stand-in to give a 16-aligned object; the SS_OPEN stand-in has no aligned local for the realign16 frame.
- 0x8C670: no caller and no hint of its argument types; the pack could list the function-pointer table or the 0x1C3750 DrawFeCellFit* twins that take it as a callback (the pack's own globals list names 0x1C3A80/0x1C4850 as such callbacks).
- Several data globals in BoardShow are listed with no declaration ("?") although they are fields of g_feBoardTracks (cells 9..13) already declared in C_vt_003ABF04.cpp; the pack could resolve them by interior address.
- ctxpack printed a non-existent state for screens_020/022/030 "src: MISSING" correctly, but did not say that screens_030's 0x8BFF0 (BoardApply) and 0x8B440 are undecompiled neighbours needed as stand-ins.

Files written
- src/frontend/screens/screens_020.cpp, screens_022.cpp, screens_030.cpp
- harness/frontend/screens/screens_020.drv.cpp, screens_022.drv.cpp, screens_030.drv.cpp
- edited: include/frontend/flowscreens.h (OpenDetail returns bool), harness/frontend/flow/C_vt_003AC1F4.drv.cpp (stand-in returns true)

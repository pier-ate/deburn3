p412_fron report
va | size | status | attempts | note
0x000CA8F0 | 0x410 | not-attempted | 0 | C_vt_003AB4C0::Slot0 (help box fade-in/out); budget spent on the other three
0x0008DCA0 | 0x411 | NONMATCHING | 8 | EaFormShow(COnlineScreen3AC02C*, bool) __stdcall. Everything up to the flag select matches (prologue, heap, widget calls, 7 bodies, header order); game loads `mov dl,[+0xC9]` then cmp dl,bl after loading g_textBank->strings; ours folds into cmp byte [mem],bl
0x0008F080 | 0x4FD | NONMATCHING | 8 | EaDobShow(COnlineScreen3ABF3C*) __stdcall. 15 of 307 lines differ, all one stretch: scheduling of 3 lea (header/body/year range) and day-style compute
0x00071AF0 | 0x413 | NONMATCHING | 4 | C_vt_003AC044::Slot0 (virtual). Frame (and esp,-8) now matches via CONV_ALIGN_NEED + ALIGN_NEED stand-ins; game keeps pad index (0/-1) in EBX across calls, ours DL; 229 of 293 diff lines (mostly shifted by that)
Side effect: eatos CheckForm 0x8EF10 and FinishForm 0x8EEC0 now MATCH in the harness (the aligned EaFormShow/EaDobShow drivers supply the caller context); NONMATCHING annotations removed. progress.py eatos: 11/14, C_vt_003AC044: 1/4 (no regression).

New matching rules
- A forceinline FillBody(SMenuBody*, title, items, style, kind, m0e) helper with args evaluated at the call site gives the game's order (title chain into ESI, items into EDX, then stores) where explicit field stores load items first and hoist constant 1 into a register (0x8DCA0 bodies 0-5, 0x8F080 bodies 0,3-7). Bodies with computed style (day/year range) matched better as explicit stores.
- `SMenuHeader *h = (SMenuHeader *)&s->count; h->count=0; h->columns=N;` fixed the store order vs the first title load in 0x8DCA0 (not in 0x8F080).
- A bool->int SetItem arg written as `int on = 0; if (x == 0) on = 1;` BEFORE the type==6 test gives the game's `xor eax,eax ... mov eax,1` branchy form; `(x == 0)` passed to the bool overload gives sete/movzx. Use the int overload (full dword pushed).
- Utf8ToUnicode stand-in: dst=EAX, src=EDX sink, size on stack; src/cg1/string/unicode.cpp's real body has a different convention, so harness files that include it must `#define Utf8ToUnicode Utf8ToUnicode_real` around the include (done in eatos.f90c50.cpp).
- A virtual-only Slot0 needs a dummy instance plus a defined Slot1 in the driver to keep the vtable (and the target) alive (symbol-not-found otherwise).

Split corrections: none.

Merge items
- None to existing declarations. New free functions (non-static, unique): `bool __stdcall EaFormShow(COnlineScreen3AC02C *, bool)` at 0x8DCA0 and `bool __stdcall EaDobShow(COnlineScreen3ABF3C *)` at 0x8F080, both defined in src/frontend/online/eatos.cpp, called from 0x6CC60 (flow state). Headers (screens_eatos.h) have no declarations for them; suggest adding.
- eatos.cpp now defines static const rdata tables (month ids 0x392D28, day ids 0x392D58, country ids/codes 0x392C60/0x392C8C, language ids/codes 0x392CB0/0x392CD8); g_eaMonthDays stays extern. If data-definition tooling wants them extern, adjust.
- eatos.cpp now includes frontend/menudesc.h and frontend/menuflow.h; the g_menuFlow address is used as (char *)&g_menuFlow + 0x848 (an SEaAccount / SEaDate record).
- C_vt_003AC044.cpp now includes frontend/fecommon.h, game/raceobj.h, audio/sfxplayer.h, core/conv.h.
- ltcgfull: harness/frontend/online/eatos.drv.cpp defines g_feTextHeap and g_menuFlow storage for the harness only; src needs g_feTextHeap/g_menuFlow from their owners (already exist).

Proposed config/symbols.csv rows
0x0008DCA0,EaFormShow,func,stdcall,medium,p412_fron,second terms/account form screen entry (screen on stack + flag; ret 8); called from 0x6CC60
0x0008F080,EaDobShow,func,stdcall,medium,p412_fron,date-of-birth screen entry (screen on stack; ret 4); called from 0x6CC60
0x00392C60,s_countryIds,data,none,medium,p412_fron,11 text ids of the country list (rdata)
0x00392C8C,s_countryCodes,data,none,medium,p412_fron,11 x 3 char country codes us uk nl fr de it ja ko pt es sv
0x00392CB0,s_languageIds,data,none,medium,p412_fron,10 text ids of the language list
0x00392CD8,s_languageCodes,data,none,medium,p412_fron,10 x 3 char language codes nl en fr de it ja ko pt es sv
0x00392D28,s_monthIds,data,none,medium,p412_fron,12 month text ids 0x3FF-0x40A
0x00392D58,s_dayIds,data,none,medium,p412_fron,2 text ids 0x3DF 0x3E0 (date order list)

Context pack gaps
- Field offsets for the 0x8DCA0/0x8F080 screens were listed only as offsets (no SMenuBody stride hint); recognising the 0x14-byte SMenuBody array at +0x24 / +0x04 needed the C_vt_003ABE54 sibling.
- The pack gave callee conventions for CInput::Menu* but not the player-arg register (AL) vs this (EDX); stand-ins were copied from sibling drivers.
- For 0x71AF0 the pack did not show the alignment-callee list as needing ALIGN_NEED in the stand-ins (it did list mode=MIXED); CONV_ALIGN_NEED + ALIGN_NEED was found from RULES esc34.

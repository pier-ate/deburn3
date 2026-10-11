p445_mix report

va | size | status | attempts | note
0x000214B0 | 0x2AF (ends 0x2175F, not 0x2d4) | MATCH | 5 | ShowDiscError in src/app/discerror.cpp. CVec4 colour local (aligned frame), wsprintfW stand-in must be non-LTCG (.nogl), centring x via a __forceinline helper (width*30 then *0.5 kept separate; inline expression folded 30*0.5).
0x0009EA20 | 0x2E5 | NONMATCHING | 8 | COnlineScreen3ABF34::Open. Everything up to the title-format tail matches (frame 0xC0, widget calls, lobby tests). Tail: game loads g_textBank, then this+0x137C, stores that pointer once to its [esp+0x4C] slot before the null test, keeps the substituted pointer only in ESI; ours stores the slot again / copies to EAX and loads strings later.
0x0017CBB0 | 0x2B5 | NONMATCHING | 1 | CModelFx1::Update drafted and compiling with harness (harness/fx/C_vt_003B122C.fx1.cpp). Not matched: movaps copies of *m_pos and ToMatrix row 0 (ours integer moves), this=EBX/player stack/ret 4 convention (CONV_STACK just added, not re-measured), g_fxModel* data tables, vertex-store interleaving. Remaining budget was spent.

New matching rules
- Non-LTCG varargs library stand-in (_wsprintfW) must live in a .nogl.cpp, else LTCG turns it into a register-convention function. wchar_t is not builtin: include <stddef.h> in such files.
- A 4-float colour local written by four movss stores with the frame `and esp,-16` and a callee holding an 8-aligned frame = a CVec4 local (aligned), not float[4].
- `x * 30.0f * 0.5f` folds to 15; keep the game's separate constant steps by computing `width = w * 30.0f;` in a statement and `half - width * 0.5f` in the return (forceinline helper).
- Stack text buffers of a screen Open: struct { UTF16 empty[30]; UTF16 *name; UTF16 out[64]; } reproduced frame 0xC0 and the three slot offsets (+0x10, +0x4C, +0x50).

Split corrections
- ShowDiscError 0x214B0 is 0x2AF bytes (ends 0x2175F); the 0x218A0 CInput::InitDevices and 0x21790 WaitDiscReady follow.

Merge items (header owners)
- include/frontend/online/screens_C_vt_003ABF34.h: COnlineScreen3ABF34::Open changed void -> bool (returns true, mov al,1); added Func_A1AC0() (0xA1AC0, this=ESI) and UpdateHints() (0xA30D0, this on stack, ret 4). Updated the only other definition: harness/frontend/flow/flow_019.drv.cpp (stand-in now returns bool).
- New stand-in/harness files: harness/app/discerror.screen.cpp, harness/app/discerror.wsprintf.nogl.cpp, harness/frontend/online/C_vt_003ABF34.open.cpp, harness/fx/C_vt_003B122C.fx1.cpp (includes physics_003.render/shadowdeps and assets_004.app001 stand-in files). Driver edits: harness/app/discerror.drv.cpp (HarnessEntryDiscError + address pin), harness/frontend/online/C_vt_003ABF34.drv.cpp (Open call), harness/fx/C_vt_003B122C.drv.cpp (g_modelFx.Update(i)).
- src/frontend/online/C_vt_003ABF34.cpp now includes frontend/online/screens_C_vt_003ABF04.h (RawAt, g_feTextHeap); screens_C_vt_003ABE74.h clashes (SOnlineRow redefinition), so g_lobbyRequestData is declared locally.

Progress (progress.py per TU): discerror 2/3 (was 1/2; WaitDiscReady stays NONMATCHING), C_vt_003ABF34 24/40 (was 24/39), C_vt_003B122C 13/19 (was 13/18), flow_019 3/8 unchanged. No regressions seen.

Proposed symbols.csv rows (only if not already present)
0x000214B0,ShowDiscError,function,cdecl,high,p445_mix,DVD device error callback; draws the disc error text forever (noreturn, 0x2AF bytes)
0x000A1AC0,COnlineScreen3ABF34::Func_A1AC0,function,thiscall,medium,p445_mix,this=ESI; called by Open
0x000A30D0,COnlineScreen3ABF34::UpdateHints,function,thiscall,medium,p445_mix,this on the stack ret 4; called by Open
0x00415EC0,g_fxModelExtent,data,,medium,p445_mix,CVec4 half extents read by CModelFx1::Update
0x00415EF0,g_fxModelColour,data,,medium,p445_mix,CVec4 vertex colour for CModelFx1::Update (CRGBA::Set)

Context pack gaps
- CModelFx1 objects: pack did not say [ebx]=CVec4 pointer, +8 disabled, +0xC texture; derived from the disassembly.
- The pack lists g_lobbyRequestData as `const char` but it is `const char[]` (screens_C_vt_003ABE74.h:111).
- The pack's size for ShowDiscError matches the 0x2AF correction already; callee 0x1d9280/0x1d9420 were shown as FeReleaseHandle/noreturn?; they are cdecl RwCameraSetup(0x1D9420) and Prep_FeReleaseHandle (returns).

Batch p380_fron report (matched 0 / attempted 4 / assigned 4). progress.py: C_vt_003AB4F0 1/5, C_vt_003AC0F8 5/10, screens_024 1/6 (no regression: same matched counts as before).

va | size | status | attempts | note
0x000BA6A0 | 0x2bb (batch said 0x2df; disassembly ends 0xBA95B) | NONMATCHING | 1 | C_vt_003AB4F0::Slot0 (virtual, float dt passed as the int arg). Flow decoded fully (jump table: style 0,1,8,9,10). Game has `and esp,-8` frame (EBX this); ours EBP frame with ESI. Needs alignment-provider stand-ins (ALIGN_NEED in Start/Update/FadeTo/Setup stand-ins + provider driver) - not done.
0x00079590 | 0x2e8 | NONMATCHING | 6 | C_vt_003AC0F8::Func_79590. Everything matches except one dead load: game loads g_goalSet (0x44CFBC) and stores it into the `lo` slot [esp+0x34] right before PickRandomTrackAInRegion; ours eliminates it. Good candidate for the permuter.
0x00085AC0 | 0x2e8 | NONMATCHING | 1 | C_vt_003AC0E0::Func_85AC0. Body shape matches; game saves EBX/EBP/ESI (EBP unused) and calls Func_85880 with this in EAX; Func_85880 (already NONMATCHING, this on stack) makes the call site differ (push edi vs mov eax,edi, ret 8). Fix 0x85880's this-in-EAX first.
0x000B9D10 | 0x3e9 | NONMATCHING | 1 | C_vt_003AB4F0::FadeTo. Frame, alloc loop, SetImage call and the 4 sprite fills match structurally; scheduling differs (g_feBackgroundWidth hoisted into XMM2 in the game, target in XMM5 vs our XMM4).

New matching rules / findings
- 0x79590: `switch (mode) { case 2: case 3: ...; default: ...; case 1: ...; }` reproduces the game's block order (2-3 inline first, default, then mode 1) for a 3-way table pick; a plain if/else chain gives the opposite layout.
- 0x79590: a local assigned per case (`lo = 0;` written in each of three cases, cases written default,3,2,1) gives the shared `mov [esp+34],0` tail; initialising it at declaration moves the slot and hoists the store.
- 0x79590 case-3 store order that matched: cur, lo, hi (pointer lea before the lo store before the inc).
- FadeTo: the game inlines CFeSprite::SetImage's body (draw = 0x1C1A60 Draw2DImage) 2x and an icon variant (floats at +0x30/+0x34, draw = DrawFeQuadIcon90 0xF9650) 2x via CFeSprite::Place; a single SetImage call stays out of line.
- Slot0 0xBA6A0: loader time is *(unsigned*)(&g_feLoader+0x22C) (0x4D4234, shown by ctxpack as g_race+0x2D094 - wrong owner); 0x4D4244 is +0x23C of the same object.

Split corrections: none (0xBA6A0 size is 0x2bb, ends 0xBA95B; the 0xBA95C-0xBA97F bytes are its jump table/index table; 0x2df probably includes them).

Merge items (headers): none changed. Declarations added only inside src files (extern prototypes for g_goalSet, IsTrackOpen, g_optionTextIds, g_fe_56FDxx floats in C_vt_003AB4F0.cpp / C_vt_003AC0F8.cpp). Header owners may want: Slot0 of C_vt_003AB4F0 as `virtual void Slot0(float dt)` (the macro declares int arg); CFeLoader time field at +0x22C.
Harness changes: screens_024.drv.cpp (removed Func_85AC0 stand-in, added game_001 include, Func_D5DA0/Func_141400 stand-ins, n==2 call), C_vt_003AC0F8.drv.cpp (removed Func_79590 stand-in; added GetPads, SetItemEnabled, IsTrackOpen, g_optionTextIds, g_goalSet), C_vt_003AB4F0.drv.cpp (removed Slot0 stand-in; added feloader/camera/float globals and stand-ins; Slot0/FadeTo calls).

symbols.csv rows (new addresses only):
0x00085AC0,C_vt_003AC0E0::Func_85AC0,function,thiscall(this=EDI),likely,p380_fron,idle input of the five-row option screen
0x00079590,C_vt_003AC0F8::Func_79590,function,thiscall(this on stack ret 4),likely,p380_fron,left/right on event-setup row
0x000B9D10,C_vt_003AB4F0::FadeTo,function,thiscall(this=ESI float on stack ret 4),likely,p380_fron,fader sprites at alpha target
0x000BA6A0,C_vt_003AB4F0::Slot0,function,thiscall(virtual slot 0 ret 4),likely,p380_fron,per-frame fader update

Pack corrections / gaps (for ctxpack.py)
- 0x4D4234 and 0x4D4244 are labelled g_race+0x2D094 / g_fe_4D4244 but lie inside g_feLoader (0x4D4008, +0x22C / +0x23C).
- 0xBA6A0 size 0x2df in the batch vs 0x2bb in the pack.
- 0x44CFBC (g_goalSet) appeared only as a raw address in the asm of 0x79590 (not listed under globals).
- The pack's `this` for Func_79590 is the first stack arg (not in any register); no stand-in existed for GetPads/SetItemEnabled/IsTrackOpen in that driver.
- tryfn prints a function's diff lines before its header line (header follows the diff).

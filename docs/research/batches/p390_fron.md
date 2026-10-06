Batch p390_fron report

va | size | status | attempts | note
0x000C8710 | 0x322 | MATCH | 4 | FeTitleEventTextId; compare chain of g_feCurrentScreen against 52+30+... screen-object addresses; needs `int id = 10; if/else-if ... id = X; return id;` (early `return`s hoisted the screen into EAX, game keeps it in ECX with 10 pre-loaded in EAX)
0x000C9460 | 0x36a | NONMATCHING | 8 | C_vt_003AB490::Slot0 (title update(dt)); layout and logic match the game; XMM numbering differs (game k=XMM2 zero=XMM3 0.4=XMM4 -1=XMM5; ours hoists g_fe_57070C into XMM2 so k/zero/-1 shift up)
0x00082BB0 | 0x352 | NONMATCHING | 7 | C_vt_003ABFD4::Slot0; registers all match (row EDI, pad ECX); only the block layout of the left/right volume arms and the shared beep/refresh tail differs
0x000BCBA0 | 0x34a | not-attempted | 0 | batch tool budget (70 calls) exhausted on the other three

New matching rules
- A function returning a small constant from many compare arms (return 10 default): write `int id = 10; ... id = X; ... return id;` (early returns put the compared value in EAX; the game keeps it in ECX and loads 10 into EAX at entry). 0xC8710.
- A callee that the game knows keeps ECX (real CPad::Button12 0x20D40 leaves ECX alone) lets the caller keep `pad` in ECX across the call; a stand-in must be the real body (harness: `volatile float g_timeNow; #include "../../../src/app/app_003.cpp"`) - a plain stand-in gets this=EAX or clobbers ECX and moves pad to EDX/EDI (0x82BB0).
- Switch case blocks of the sub/dec chain (cases 0..2) are laid out in value order regardless of source order; the shared tail position is not controlled by case order.
- Slot0 of a widget with a float dt: `float dt = *(float *)&arg;` (existing precedent), the update declares the vtable slot as Slot0(int).

Split corrections
- 0xC8710 FeTitleEventTextId is 0x322 bytes (ends 0xC8A32, jump tables at 0xC8A34/0xC8A48 follow); the batch said 0x348.
- 0xC9460 is 0x36a bytes (ends 0xC97CA, jump table at 0xC97CC); the batch said 0x384.

Merge items for header owners
- none (no shared header edited). New externs were added inside src/frontend/widgets/C_vt_003AB490.cpp (screen-object address markers g_feScr_<addr>, floats g_fe_57070C/570808/5707F0/5707CC/5707A4) and src/frontend/screens/C_vt_003ABFD4.cpp includes game/input.h, frontend/flow.h, net/netsession_min.h.
- Harness: removed the FeTitleEventTextId leaf stand-in from harness/frontend/widgets/C_vt_003AB490.c8f10.cpp (now the real src function), removed the Slot0 stand-in from the 003AB490 and 003ABFD4 drivers, added stand-ins/globals for Slot0 callees.
- 0xC8F10 (FeTitleSetStyle, NONMATCHING before) still calls the real FeTitleEventTextId now; TU progress went 4/10 -> 5/12 matched (no regressions); 003ABFD4 1/3 -> 1/4.

Proposed config/symbols.csv rows
0x000C8710,FeTitleEventTextId,function,cdecl,high,p390_fron,text id of the current screen caption (10=none)
0x000C9460,C_vt_003AB490::Slot0,function,thiscall,high,p390_fron,title widget update(dt): slide in/out by g_feScreenPhase
0x00082BB0,C_vt_003ABFD4::Slot0,function,thiscall,high,p390_fron,sound options idle input (up/down/left/right/select/back)
0x004AED44,g_race.input.m_b38,data,,high,p390_fron,movsx'd by the sound screen (0x82BB0); 0x4AED45 = padOfPlayer[0]

Context pack gaps
- The pack's data section for 0xC8710 listed 52 globals as "?" with no names; they are screen objects (g_screenMgr / g_widgetMgr members). A pack note "compared against the address of a global" would have saved reading.
- Pack truncated at 25000 tokens (needed a second Read offset) - the "read in ONE call" instruction cannot be followed for 848 lines.
- tools/tryfn.py prints each function's diff BEFORE its header line (`0x... : differs`), which is easy to misread; a --only filter for the diff would help (harness.py --only did not filter --show output).
- 0x4AED44/0x4AED45 are g_race.input.m_b38 / padOfPlayer[0]; the pack showed them as unrelated globals.

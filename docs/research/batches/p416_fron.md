Batch p416_fron report

va        | size  | status        | attempts | note
0x0007E230| 0x3e8 | not-attempted | 0 | screens_017 slot0 of C_vt_003AC0B0 (two switches, jump tables); out of tool budget. pack: real end 0x7e618 (batch said 0x42d)
0x000B7A30| 0x3f6 | NONMATCHING   | 3 | FeTallySetMode (free __stdcall text=EAX,t=ECX in game; ours text on stack, t=EAX). Bodies of all 14 cases written. real end 0xb7e26
0x0009BF20| 0x433 | not-attempted | 0 | C_vt_003ABECC; out of tool budget
0x000B7E60| 0x4f8 | NONMATCHING   | 6 | CFeTally::Update; structure agrees, regs differ (elapsed XMM3 vs XMM2, frame 0x28 vs 0x38, extra[0] via cached EDI)

Matched/attempted/assigned: 0/2/4. progress.py widgets_002: 10/18 (no regression; 9/16 before).

New matching rules / findings
- The four dynamic .data floats 0x56FB98 (0.336), 0x56FBC4 (0.4), 0x56FBE8 (200), 0x56FC40 (0.496) are initialised by XCU thunks at 0x2A1A20, 0x2A1A00, 0x2A19E0, 0x2A1A40. Defined as plain globals (g_fe_56FB98 etc.) in widgets_002.cpp and escaped in the driver: a `static float` with a dynamic initialiser is hoisted into a register across calls (Update loaded kPeak into XMM4 at entry); extern globals are reloaded like the game.
- CFeTallyObj +0x40/+0x44 are text pointers per row and +0x48 is the parent int (field m_40[] in fetally.h is too coarse); accessed through casts via TALLY_TEXT/TALLY_PARENT macros, no header change.
- CVec2 operator results copy through [ebp-N] temps; Update's math matched instruction-for-instruction in shape using `v * f`, `grow * -0.5f + v`, `grow + v`.

Split corrections
- 0x7e230 ends at 0x7e618 (0x3e8), 0xb7a30 ends at 0xb7e26 (0x3f6) per pack notes (batch sizes 0x42d/0x430 include padding/table).

Merge items (header owners)
- include/frontend/fetally.h: added `void __stdcall FeTallySetMode(const wchar_t *text, CFeTallyObj *t, int parent, const wchar_t *text2, int mode, int inv, int inv2);` (0xB7A30).
- harness/frontend/widgets/widgets_002.drv.cpp: added g_audioTime, g_hudWhite, the four g_fe_56F* globals, UpdateCaller, SetModeCaller (callers use ALIGNED_FRAME).
- src/frontend/widgets/widgets_002.cpp: now includes audio/soundmgr.h; defines the four g_fe_56F* globals (datadefs tool may want to own them).

Proposed symbols.csv rows
0x000B7A30,FeTallySetMode,func,stdcall(text=EAX t=ECX),low,p416_fron,tally prompt state switch (14 cases)
0x000B7E60,CFeTally::Update,func,thiscall(this=EAX dt stack),low,p416_fron,tally row pop-in and extra sprite slide
0x0056FB98,g_fe_56FB98,data,float,likely,p416_fron,tally first show delay 0.336 (XCU 0x2A1A20)
0x0056FBC4,g_fe_56FBC4,data,float,likely,p416_fron,tally growth peak time 0.4 (XCU 0x2A1A00)
0x0056FBE8,g_fe_56FBE8,data,float,likely,p416_fron,tally slide distance 200 (XCU 0x2A19E0)
0x0056FC40,g_fe_56FC40,data,float,likely,p416_fron,tally second show delay 0.496 (XCU 0x2A1A40)

Pack gaps
- tryfn.py 0x<va> prints the diff of every differing function in the TU, not only the target (hundreds of lines); a --only filter would save tokens.
- Pack gave no value for the dynamic-init .data floats (xbedata shows 0 in file); finding their XCU initialisers needed a byte search.
- For 0xB7A30 the pack's callee list names SetPromptText's args but not that this=EDI and text=ECX.

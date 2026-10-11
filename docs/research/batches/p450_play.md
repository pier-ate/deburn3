Batch p450_play report

va | size | status | attempts | note
0x0018F060 DrawTagSprite | 0xDA1 | NONMATCHING (compiles, links in harness; whole body differs, not iterated) | 1 | behaviour-faithful draft from disasm + Ghidra. src/vehicle/vehicle_012.cpp; the old stand-in in harness/vehicle/vehicle_012.p170.cpp was removed, callee stand-ins are in the new harness/vehicle/vehicle_012.tag.cpp (Set2DTexelBias, Draw2DStrip, Draw2DFlatRects, EitherMet, CurrentEvent, SetupStyledText/B, SetupRect, data globals). No B3_MVP draft existed.
0x000CBA80 C_vt_003AB5C0::Slot0 | 0x30E | NONMATCHING (~159 diff lines; structure/constants right) | 4 | src/frontend/widgets/C_vt_003AB5C0.cpp. Stand-in in the driver replaced by the real body; driver now defines g_race2E1EE.

Slot0 address: vtable 0x3AB5C0 slot 0 = 0xCBA80, TU tu_split row 303 (0xCB5F0-0xCBDE0), already inside the file.

Slot0 behaviour (xcu_snapshot.bin values): dt = float arg (x2 if g_race2E1EE 0x4D538E); m_30 state machine: 0 fade in (m_2c -= dt; <0 -> state 1, m_28 = 0.3), 1 hold (m_28 -= dt; <0 -> state 2, m_2c = 0.4), 2 fade out (m_2c -= dt; <0 -> state 3), 3 re-arm (m_30 = 0, m_2c = 0.4, m_31-- ; at 0 sprite m_10 +0x30/+0x34 = (g_carSlots+0x6A8 texture, 0) and size (180,90); below 0 -> m_31 = 3, texture g_carSlots+0x6A4, size (80,40)) then both arrow sprites re-placed (x = 320 if m_31==0 else 220 - (m_31-1)*65 [0x570B10/0x570B1C]; mirror about 640). Alpha rate 2.5 at 0x570B44. The 0x4646BC/0x4646C0 reads are g_carSlots+0x6A4 / +0x6A8.

New matching rules / findings
- A 0x30-byte-style vtable slot taking a float frame time: keep the base `Slot0(int arg)` and read `*(float *)&arg` (existing widgets do the same); the movss [ebp+8] matches.
- CVec4 `c = x` (declared first) gives movaps copies; `CVec4 c = x` gives integer moves (confirmed on Slot0's colour copies).
- movsx on the state byte (`movsx eax, byte [ecx+0x30]` before a jump table) = signed char field.

Header/declaration changes (merge items)
- include/frontend/widgetmgr.h: C_vt_003AB5C0::m_30 and m_31 changed from unsigned char to char (the game uses movsx / signed jge on them). No other users in src/ (Func_CB5F0 stores constants only).
- DrawTagSprite: no declaration change (still `void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c, float scale, int money, int one, float flagScale)`), two prototypes remain in src/vehicle/vehicle_012.cpp (lines near 48 and 204) which agree.
- New externs declared in src/vehicle/vehicle_012.cpp only: g_tagRangeA (0x60E540), g_tagRangeB (0x60E560); parameters of DrawTagSprite: b = tagged racer, c = local racer (EitherMet(this = &c->progress, other = &b->progress); b == c->combo(+0x11F4).CurrentEvent()), a = index into the tag state block (state[a]), state[6] mode, state[8] style 1..5; pivot.x = flagScale.

Split corrections: none.

Proposed config/symbols.csv rows
0x0060E540,g_tagRangeA,data,float,likely,p450_play,"DrawTagSprite far limit when g_fe_5A3759 is set"
0x0060E560,g_tagRangeB,data,float,likely,p450_play,"DrawTagSprite far limit when g_fe_5A3759 is clear"
0x00754BB0,DrawTagSprite_s_chevronScale,data,float 16.5,likely,p450_play,"function-local static of DrawTagSprite (guard bit 1 at 0x754BB4)"
0x00754BA0,DrawTagSprite_s_black,data,CVec4 (0;0;0;1),likely,p450_play,"function-local static of DrawTagSprite (guard bit 2 at 0x754BB4)"
0x00416830,g_tagColOrange,data,CVec4 (0.49;0.25;0;1),likely,p450_play,"DrawTagSprite colour"
0x00416840,g_tagColRed,data,CVec4 (0.5;0;0;1),likely,p450_play,"DrawTagSprite colour"
0x00416850,g_tagColGrey,data,CVec4 (0.5;0.5;0.5;1),likely,p450_play,"DrawTagSprite colour"
0x00416860,g_tagColBlue,data,CVec4 (0.125;0.25;0.5;1),likely,p450_play,"DrawTagSprite colour"
0x00416870,g_tagColDim,data,CVec4 (0.5;0.5;0.5;1),likely,p450_play,"DrawTagSprite modulate"
0x00570B10,s_cba80_startX,data,float 220,likely,p450_play,"C_vt_003AB5C0 TU-local initialised static (Slot0)"
0x00570B1C,s_cba80_stepX,data,float 65,likely,p450_play,"C_vt_003AB5C0 TU-local initialised static (Slot0)"
0x00570B44,s_cba80_rate,data,float 2.5,likely,p450_play,"C_vt_003AB5C0 TU-local initialised static (Slot0)"
0x000CBA80,C_vt_003AB5C0::Slot0,func,thiscall,medium,p450_play,"vtable slot 0; float dt on the stack ret 4"

Context pack gaps
- The pack covered only DrawTagSprite; Slot0 had no pack (found the address by xbedata on the vtable, no config/traps.csv exists in the repo).
- tools/xbedata.py --xcu takes an integer index, not a VA; the xcu snapshot's image base is 0x3B2360 (offset = VA - 0x3B2360), which I found by pattern search.
- tryfn prints the whole-TU diff head, not the target's; for a function after another NONMATCHING one use harness.py --show to a file and grep "^  0x".
- Ghidra hides register args of the 0x1C1BF0/0x1C4EE0/0x1C18A0 calls (text, style, scale); the asm was needed for roles.
- Not done: the 8-attempt iteration on DrawTagSprite (one compile-and-compare only); CVec4 locals in this body (R11) will cost the callers' conventions, so the stand-ins in vehicle_012.tag.cpp are provisional. progress.py vehicle_012: 0/4 (was 0/3 + none matching, no regression).

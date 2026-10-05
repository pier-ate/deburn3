Batch p283_hud report

va         | size  | status         | attempts | note
0x00055C90 | 0x46d | NONMATCHING    | 6        | StrikeIconStart: instruction sequence, registers, constants and jump table all agree with the game (diff 46 lines, all stack-slot numbers). Game keeps pivot/org in one CVec2 at [esp+0x38] shared with the first temp, spill of the entry ptr at 0x2c; ours puts it at 0x28 / spill 0x24 and swaps the 0x10/0x38 temps; also h*sy vs w*sx multiply order. Disassembly ends at 0x560fd (pack said 0x48c; table at 0x56100 follows).
0x00058AD0 | 0x495 | NONMATCHING    | 3        | CHudWidget3AB3C8::Init: written in full; 272 diff lines. Game spills view ptr to [esp+0x14] and uses BL as the loop-1 flag temp, frame 0x68 (ours 0x78). Inlined CFeTexDict::Alloc reproduced via harness inline copy + member pointer pin.
0x0004E450 | 0x506 | not-attempted  | 0        | HudDrawPopupBar: out of tool budget (needs stand-ins for Draw2DTexturedStrip/FormatScoreLine/LayoutSlantedText/MeasureFontAdvance/Flush2D/SetPalette plus inlined Set2DTexture). Disassembly facts: and esp,-16 frame 0x114, 3 stack-less args (spr=[ebp+8], ctx ptr=[ebp+0xc]); calls 0x4ed40 FormatScoreLine(eax=n,ecx=buf,push 0x40,id), 0x1c0fe0 MeasureFontAdvance(edx=buf, edi=font), 0x4e960 LayoutSlantedText(eax,ecx,2 stack), loop of 4x 0x1c7710 then one; static float at 0x754bf8 guarded by flag 0x754bfc (function-local static = 0.5f); lerp of g_hudWhite/g_hudBarColour via subps/mulps/addps.

Counts: 0 matched / 2 attempted / 3 assigned. strikeout TU 11/22 (was 11/21), hud_013 TU 2/3 (was 2/2): no regression.

New rules / findings
- StrikeIconStart: one CVec2 local reused for pivot and the later origin keeps the instruction order (separate locals gave the same instructions but other slots). `flags` of the 16-byte table entry is an unsigned char (xor eax,eax; mov al,[esi+0xc]).
- A byte flag compared in a loop (`cmp byte,0`) vs game's `mov bl,[..]; test bl,bl` was not fixed by a bool temp.
- Stand-in recipe: to get an out-of-line 2D-lib callee inlined into the TU under test (CFeTexDict::Alloc in hud_013), give the driver an `inline` definition of the real body AND pin it with a pointer-to-member global (`CFeSpriteDef *(CFeTexDict::*volatile p)(int,int) = &CFeTexDict::Alloc;`); `inline` alone gives LNK2001.
- Passing an int param to a callee's bool param adds test/setne; the game pushed [ebp+0x24] raw, so StrikeIconStart's `zero` is declared bool.

Split corrections: none. 0x55C90 function end is 0x560fd (size 0x46d), jump table 0x56100-0x5611b follows, then 0x56120 (Advance).

Merge items (include/)
- include/hud/strikeout.h: StrikeIconStart parameter `int zero` -> `bool zero` (only caller is src/hud/strikeout.cpp; old stand-in in harness/hud/strikeout.drv.cpp replaced by the real body).
- include/hud/hud013widget.h: CHudWidget3AB3C8 now has data members (m_sprites[12] @0x20, m_50[5] @0x50, m_bars[127] @0x64, m_ready @0x260, m_anchor0 @0x264, m_flags0 @0x268, m_poolNext @0x26C, m_poolBase @0x270) with a CheckSize of 0x274.
- src/hud/strikeout.cpp defines tables used by StrikeIconStart as externs: StrikeAwardDef g_strikeAwardDefs[17] (0x3895E8, 16-byte entries {a, stages, type, flags(byte)}), int g_strikePipLayers[] (0x4608F0, .data); a header/data owner should define them. g_hudWideBar (0x4D617F) and g_hud (0x54F900) are used and must be defined by their owners (harness defines them).
- src/hud/hud_013.cpp: TU-local statics kHud013_8c=168.0f (0x54FC8C, init at 0x267EA0) and kHud013_90=27.0f (0x54FC90, init at 0x267EC0).

Proposed symbols.csv rows
0x003895E8,g_strikeAwardDefs,data,,medium,p283_hud,17 x 16-byte award icon defs {a;stages;type;flags}
0x004608F0,g_strikePipLayers,data,,medium,p283_hud,int table indexed by StrikeAwardDef.type (zero in file; filled at runtime)
0x0054FC8C,kHud013_8c,data,,high,p283_hud,168.0f TU-local static of hud_013 (init 0x267EA0)
0x0054FC90,kHud013_90,data,,high,p283_hud,27.0f TU-local static of hud_013 (init 0x267EC0); row pitch of the bars
0x0054FB50,kStrike_50,data,,high,p283_hud,0.75f TU-local static (strikeout)
0x0054FB90,kStrike_90,data,,high,p283_hud,1.5f TU-local static (strikeout)

Context pack gaps
- StrikeIconStart size/end given as 0x48c in the batch but the function ends at 0x560fd.
- Pack lists no jump-table contents; had to dump 0x56100 by hand.
- HudInitModeWidgets caller note for 0x58AD0 was enough; the pack did not say CFeTexDict::Alloc is inlined into Init (it is absent from the callee list but the harness needs an inline copy).
- Static-constant initialisers (0x54FC8C/0x54FC90) not resolved by the pack; found by byte-scanning for the address.
- tools/tryfn.py prints each function's diff BEFORE its header line; with many differing functions it is hard to attribute a diff block (a --only filter would help).

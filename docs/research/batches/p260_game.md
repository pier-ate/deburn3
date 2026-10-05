Batch p260_game
va | size | status | attempts | note
0x00029140 | 0x57b | NONMATCHING | 8 | C_vt_003AA240::ResetForRace (slot 27). 64-bit CgsID switch tree, frame and loop all match; differs in (a) g_fe_463C65 load hoisted above the finished/numLaps stores (game loads it after numLaps), (b) inlined CBoostBar::Add tail: game does movaps xmm1,xmm0 / addss xmm0,fill / comiss / addss xmm1,earned, ours loads earned and fill into separate regs. Permuter candidate. gamemodes_013: 61/74 (was 61/73, no regression).

New matching rules
- A switch on a 64-bit CgsID reproduces the ja/jb/cmp tree only for unsigned: `switch (*(CgsID *)&g_raceState.f0c)` (unsigned __int64). A signed (__int64) switch gives jg/jl on the high word.
- Case blocks were written grouped by result value in order of block layout (180, 300, 240, 420, 360).

Split corrections: none.

Merge items
- include/gamemodes/gamemode.h: added `virtual void ResetForRace();  // 0x29140 (slot 27)` to C_vt_003AA240 (after V02). Overrides an existing slot, no layout change.
- harness/gamemodes/gamemodes_013.drv.cpp: defines `bool g_fe_463C65;` (also defined in harness/frontend/online/C_vt_003ABF34.stubs.cpp, not linked together) and calls C_vt_003AA240::ResetForRace.

symbols.csv rows
0x00029140,C_vt_003AA240::ResetForRace,function,thiscall,medium,p260_game,slot 27; start-timer per track id (64-bit switch) then boost-bar top-up; tail-jmps CGameMode::ResetForRace 0x241E0

Pack notes
- Pack did not give the boost-bar field meaning of racer+0x11D0..0x11EC (bar m_size/m_fill/m_earned/m_multiplier/m_bonus/m_full) nor that the tail is an inlined CBoostBar::Add (src/score/score_001.cpp); needed a search.
- Pack's override slot for the function (slot 27) was given but not that C_vt_003AA240 lacked the declaration.

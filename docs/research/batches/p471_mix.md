p471_mix report

va | size | status | attempts | note
0x000782F0 | 0x49a | NONMATCHING | 2 | CMovieScreen::Play (src/frontend/screens/C_vt_003ABFEC.cpp). Same shape, tables and calls; register homes differ: game keeps movie in EBX, constant 5 in EDI, this in ESI, frame 0x24; ours movie in EDI, 5 in EBX, this reloaded from [ebp+8], frame 0x14. Tried: style=5 stores in cases 8/9 (made the constant 5 register-resident). Candidate for the permuter.
0x000919F0 | 0x50a | MATCH | 4 | COnlineScreen3ABFAC::Slot0 (src/frontend/online/C_vt_003ABFAC.cpp); 3/3 in the TU.
0x001A6070 | 0x51d | NONMATCHING (not compared) | 2 | RunLink: real body written in src/world/trafficmodels.cpp from the MVP draft but left under #if 0: with it visible, StepLinks 0x1A5FE0 (MATCH with the stand-in) regressed to "differs" (callers learn the callee's convention). The harness stand-in is kept. The MVP draft was NOT removed from src/traffic/traffic_003.cpp (lines ~705-817, inside #ifdef B3_MVP); not diffed against the original (the whole-TU run showed RunLink "differs" with the first real build, 2 compile fixes: sqrtf not usable in this TU -> _mm_store_ss(_mm_sqrt_ss(..)); original uses register sqrtss).

New matching rules
- Slot0-style virtual with `and esp,-8`: CONV_ALIGN_NEED() at the top gave the frame (0x919F0).
- A constant register (EBX=3) is counted per use BEFORE identical tails merge: write the shared tail (g_feFlag/timer/phase/PlayFeStartSound) out twice in the source (OnlineScreenAccept() in one arm, the hand-written copy in the other) and the compiler merges them and keeps EBX=3 (0x919F0).
- A virtual call on a global's member subobject is devirtualised by LTCG; take `CLobbyClient *lobby = &g_netSession.m_lobby;` and call through the pointer to get `mov edx,[obj]; call [edx+0xc]` (0x919F0).
- Constant 5 in a callee-saved register needs the explicit `style = 5` stores the game has in the arms that restate the default (0x782F0).

Split corrections: none.

Merge items (shared headers, changed existing declarations)
- include/frontend/flowscreens.h: CMovieScreen `char pad[0x10]` replaced by named fields (m_04 int, m_fade float, m_0c..m_0f bool; size unchanged 0x10 after the vptr-less layout: pad00[4] + 4 + 4 + 4 bools = 0x10) and Play changed from `void Play(int movie, int a, int b)` to `bool Play(int movie, int a, bool b)` (original returns AL=1, b read as a byte). Stand-ins updated: harness/frontend/flow/flow_007.drv.cpp, harness/frontend/flow/C_vt_003AC138.drv.cpp. Callers in src/frontend/flow/flow_003.cpp, flow_007.cpp, moviegains.cpp call Play(x, n, 0/1) unchanged. progress.py: flow_007 1/2, C_vt_003AC138 3/4, flow_003 2/5, moviegains 1/3 (I had no earlier baseline for these four; please check that none regressed).
- No other include/ changes.

Files changed
- src/frontend/screens/C_vt_003ABFEC.cpp (includes, tables externs, FeFaderBegin copy, Play)
- harness/frontend/screens/C_vt_003ABFEC.drv.cpp (rewritten: stand-ins for Play's callees, table data, Play call in HarnessEntry)
- include/frontend/flowscreens.h
- harness/frontend/flow/flow_007.drv.cpp, harness/frontend/flow/C_vt_003AC138.drv.cpp (Play stand-in signature)
- src/frontend/online/C_vt_003ABFAC.cpp (includes, Slot0)
- harness/frontend/online/C_vt_003ABFAC.drv.cpp (rewritten: more ONL_/FE_STANDIN_ macros, Slot0 call through CScreen*; the empty Slot0 stand-in removed)
- harness/frontend/online/C_vt_003ABFAC.slot0.cpp (new: CInput menu queries, GetPads, keyboard widget page/cursor stand-ins, PlayKb*)
- src/world/trafficmodels.cpp (RunLink under #if 0), harness/world/trafficmodels.standins.cpp (stand-in kept, comment only)

Per-TU progress.py: trafficmodels 29/64 (unchanged), C_vt_003ABFEC 3/4 (Play NONMATCHING), C_vt_003ABFAC 3/3 (was 2/2; +Slot0).

Proposed symbols.csv rows
0x000782F0,CMovieScreen::Play,function,stdcall-member(movie=EAX; this,a,b on stack ret 0xC),medium,p471_mix,bool return AL=1; modes 1..6 and 8..11; tables at 0x38FE70-0x38FFC0, 0x39DDF0, 0x39DE18, 0x39E8F8, 0x39E978, 0x39FB50
0x000919F0,COnlineScreen3ABFAC::Slot0,function,thiscall(virtual slot 0),high,p471_mix,harness MATCH; states 0 cursor 1 keyboard 2 lobby request 3 error prompt
0x0038FFBC,kPlayTextSep,data,wchar[],medium,p471_mix,run of spaces between the two texts of mode 5
0x0056B0E0,g_feMovieFadeC,data,float,low,p471_mix,movie fade time of mode 2 (name placeholder)
0x0056B0A8,g_feMovieFadeD,data,float,low,p471_mix,movie fade time of mode 3 (name placeholder)

Context pack gaps
- Play's jump table / the tables behind it were listed as "?" and there was no mention that the intro block is the same as FeFaderBegin in C_vt_003AC06C.cpp and StartStep in flow_007.cpp; a search for the same store sequence (0x54FF94 / 0x4D4248) saved most of the work. A ctxpack "similar code in src" hint would help.
- The pack did not say RunLink already had a draft in src/traffic/traffic_003.cpp (found by grep), nor that a real RunLink body costs the matching caller StepLinks.
- CPad offsets 0xB8/0xC4 = menu.rep[14/15].pressed were not in the pack (found via C_vt_003ABE14.cpp).

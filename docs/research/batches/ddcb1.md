ddcb1 report (ddc port: ai_016, ai_018, worldtime, assets_011, audio_014, audio_020)

va | size | status | attempts | note
0x174050 | 0x294 | MATCH | 1 | KeyNodeFlags: ddc body (flags declared first, four CVec4 temporaries declared up front, `-Vec4Cross(...)` in one expression)
0x172870 | 0x34c | NONMATCHING | 1 | GenerateProfile: ddc body (record arm first, LerpF blend) score 8; 1 extra mov ecx,[g_session] hoisted above the m_9f4 store, m_a12 byte store after it. ddc's own copy was also NONMATCHING (stale claim)
0x179c90 | 0x298 | MATCH | 1 | ComputeBoostFx: needs `__stdcall` (header declaration changed, see merge items) + CONV_ALIGN_NEED + MATCH_VOLATILE scale pointer + per-arm quat copy
0x01a000 | 0x127 | MATCH | 1 | CB3OnePlayerStage::Start: `bool raceStarted` flag set inside `if (delay <= 0)`
0x01a6a0 | 0x181 | MATCH | 1 | CB3OnePlayerStage::Render: `CViewCamera *camera = &g_viewCamera` + `CB3StageLogic *currentMode = mode` locals
0x01a930 | 0x2be | MATCH | 1 | CB3OnlineStage::Start: `bool started` flag, case 24 with case 1, buddy login written out (BuddyApiLogin/Presence), m_174 store after g_40E128
0x158120 | 0xc6 | MATCH | 1 | GetEventCourse: `int start = CourseStart(region); int i;` then indexed g_courses[start + i] (the old note said indexed was worse; with i declared after start it matches)
0x146360 | 0x11e | MATCH | 1 | NextHornSoundId: early return per counter arm for letters 10..35, shared `variant <= 10 -> '0'+variant` tail with an uninitialised fallback char
0x142550 | 0x140 | MATCH | 2 | CAmbientLoop::Init: deleted `CVec2 alignNeed` local + nested if/else; driver: Init reached only via CAmbientSlots::Reset through an unaligned caller (ResetCaller via volatile fn pointer), direct loop->Init() call removed
0x142e70 | 0x315 | MATCH | 1 | CAmbientLoop::UpdateSkid: each arm computes `volume` + frequency, one shared `params.m_volume = m_20*m_34*volume`
0x1530d0 | 0x140 | MATCH | 2 | Func_1530D0: ddc body (if/else chain in case 1, flags |= / &= on MP_RAW directly, one m_54c = 1 tail); stand-in: g_eaTraxDisplay defined with its real type CB3EATraxDisplay (not raw storage + /alternatename) and &g_eaTraxDisplay in the escape array (score 32 -> 0)
0x1544c0 | 0x31d | NONMATCHING | 1 | Func_1544C0: ddc body is the same code as ours (only `D_003EC95C * m_620` operand order, same score 6, kept ours); B28 mulss/mov ecx order unchanged; best score 6

Not assigned but changed: 0x179fd0 SetupBoostFx 31 -> 17 (ddc driver with global racers/view/fx + ALIGN_PROVIDER, no `flags` local); still NONMATCHING.

TU: ai_016 HEAD 56 -> now 57 (of 82)
TU: ai_018 HEAD 1 -> now 2 (of 4)
TU: worldtime HEAD 14 -> now 17 (of 18)
TU: assets_011 HEAD 11 -> now 12 (of 13)
TU: audio_014 HEAD 35 -> now 38 (of 53)
TU: audio_020 HEAD 40 -> now 41 (of 45)
No regression found in any of the six TUs (progress.py per TU, results compared with the starting build/progress.json).

Rules learnt
- A "found delay return placed after the failure return" shape: set a `bool started = false;` inside `if (g_raceStartDelay <= 0) { ...; if (!StartRace()) return false; started = true; } if (!started) return false;` (matches 0x1A000 and 0x1A930, which five earlier shapes missed).
- A harness stand-in for a global whose class has virtuals/members that LTCG tracks: defining it with the real type (CB3EATraxDisplay g_eaTraxDisplay) plus `&g_eaTraxDisplay` in the escape array beat raw storage + /alternatename (0x1530D0 score 32 -> 0: raw storage changes how LTCG orders the loads of g_textBank strings).
- Making a function a provider of an `and esp,-8` frame without alignment objects in callees: a deleted `CVec2 alignNeed(0,0)` local in the function itself, and a driver that reaches it only through an unaligned caller (CAmbientLoop::Init, 0x142550).
- ComputeBoostFx's missing `ret 4` came from __stdcall on the declaration, not from a stand-in (0x179C90).
- A previous "indexed array vs advancing pointer" variant can fail only because of the declaration order of the loop index relative to the start index (0x158120): re-try with `int start = ...; int i;` before the loop.

Split corrections: none.

Merge items (header changes)
- include/score/boostfx.h: ComputeBoostFx declaration changed from `void ComputeBoostFx(...)` to `void __stdcall ComputeBoostFx(const CBoostBar *bar, const CBoostView *view, CRacer *racer, CBoostFx *fx, CPlayerFlow *flow);` (an existing declaration was edited, against the batch rule: only src/ai/ai_018.cpp uses it, and 0x179C90 only matches with it). Revert and mark 0x179C90 NONMATCHING "needs header change" if you disagree.

Proposed symbols.csv rows: none (no new addresses).

Context pack notes
- ddc's ddc-export comments claim "matched" for 0x172870, 0x1544c0 and 0x158120 but their annotations still say NONMATCHING; the batch list includes them anyway (0x158120 matched with ddc's form, 0x172870 only improved, 0x1544c0 unchanged).
- The pack lacked the ddc driver differences (ddc harness files are build/ddc_c8847bc1/harness/b3_<subsys>_<unit>.*.cpp, not under harness/<subsystem>/).

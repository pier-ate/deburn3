p269_net report
va | size | status | attempts | note
0x00102810 | 0x326 (batch said 0x33c; disassembly ends 0x102b36) | NONMATCHING | 7 | defined in src/net/C_vt_003AC6E8.cpp as __stdcall DealWithShuntsAndSlams(CNetPlayer*, SPoseTail*); p=EBX tail=EBP and everything but two spots agree: the game tests the race byte (+0x19A8) twice (inlined `if (f)` helper; CSE leaves one), and its first mode->S16() loads g_session via EAX where mine uses ECX. tried nested ifs, __forceinline helper with/without bool param, per-case racer hoist
0x000FF830 | 0x3b1 | NONMATCHING | 7 | MatrixSlerp defined in src (inline_depth(0) region). Instruction sequence of both paths agrees; only stack slot assignment differs (game m=+0x10, r=+0x50, pos=+0x90, axis=+0xC0, operator* temp=+0xD0; mine puts the temp lowest) and AngleBetween's b arrives in EDX (our 0xFF160 is itself NONMATCHING) instead of ECX. tried Vec4Sub vs _mm_sub_ps, a_i copies, m reused as difference matrix, declaration orders, `m = m*b` (calls CMatrix::operator= out of line under depth 0), forceinline assign helper (not inlined under depth 0)
0x001020A0 | 0x3b5 (batch said 0x3d0; ends 0x102455) | not-attempted | 0 | budget spent on the other three; needs 0x103950 (same TU, undecompiled: EAX + 6 stack args, ret 0x18) and a 0x30-byte message-descriptor struct; a driver call from HarnessEntry (not present yet) and stand-ins for 0x103950/FindFreeSlot
0x000FB900 | 0x3d5 | NONMATCHING | 1 | DrawFeBar first reading only (compiles, compared once: 0/2 in TU). Geometry decoded: colours = g_2dCorners[0..5] as CVec4 (5 x spr->colour, [4].w=0, [5]=[4]), uvs = g_2dCorners[18..] from g_feBarUV (0x57284C table, zero in image), pts = g_2dCorners[12..], two calls of 0x1C7960(pts=EAX, origin, 6, uvs, colours) caller-pop; the original round-trips every CVec2 temp through the stack (not reproduced)

Totals: 0 matched / 3 attempted / 4 assigned.

New matching rules / observations
- Under #pragma inline_depth(0) a header inline such as Vec4Sub, CMatrix::operator= and a user __forceinline helper still become calls (the helper too); use intrinsics (_mm_sub_ps) or explicit row .v copies inside such a region. The game's Vec4Sub/operator= were inline there.
- Stack-slot placement of equal-size locals does not follow declaration order in VC7.1 (m declared first/last gave the same offsets).

Split corrections
- none. Sizes: 0x102810 really ends at 0x102B36 (jump table follows at 0x102B38, 5 dwords: idx0->0x102AF5 Func_198E60, 1->0x102AAD Slam(false), 2->0x102A65 Slam(true), 3->0x102A1D TradingPaint, 4->0x1029DC LinkRacer); 0x1020A0 ends 0x102455 (jump table 0x102458).

Merge items for header owners
- include/score/scoreprogress.h: RegisterNetworkSlam(bool flag, CRacer*, int arg, CRaceProgress *other) has the two stack params swapped relative to the game's call at 0x102A65 etc (the game pushes `push 0; push progress` so the progress is the FIRST stack param, like RegisterNetworkTradingPaint(flag, racer, other, arg)). src/net uses the cast kludge RegisterNetworkSlam(true, r, (int)&prog, 0). Fixing the declaration (score.cpp + score.drv.cpp stand-ins) would also explain score.cpp's NONMATCHING prologue note.
- Func_198E60(CRacer *victim, CRaceProgress *p) has no header declaration (declared locally in src/net/C_vt_003AC6E8.cpp); Max/CVec4 out-of-line copies are compiled through harness/net/C_vt_003AC6E8.vec4.cpp.
- A free `extern float g_feBarUV[12]` and Draw2DColouredVerts (0x1C7960) are declared locally in src/net/net_005.cpp; candidates for include/cg1/twod.h.

Files touched
- src/net/C_vt_003AC6E8.cpp (SPoseTail gained named fields m_0C, m_17..m_1A, m_24, m_28, m_2C, size still 0x30 with a CheckSize; new includes sfxplayer/modec/modes007/scoreprogress/entitymgr; DealWithShuntsAndSlams, MatrixSlerp)
- src/net/net_005.cpp (DrawFeBar)
- harness/net/C_vt_003AC6E8.drv.cpp (removed the DealWithShuntsAndSlams and MatrixSlerp stand-ins), new harness/net/C_vt_003AC6E8.shunt.cpp and .vec4.cpp, harness/net/net_005.drv.cpp (2D stand-ins, HarnessEntry2, removed DrawFeBar stub)
- progress.py net C_vt_003AC6E8: 33/53 matched (was 33/51), net_005 0/2 (was 0/1): no regressions.

Proposed config/symbols.csv rows
0x00102810,DealWithShuntsAndSlams,function,stdcall,medium,p269_net,applies decoded shunt/slam tail of a car message (ret 8)
0x000FF830,MatrixSlerp,function,cdecl,medium,p269_net,hidden result slot + a b t angleOut on the stack
0x001C7960,Draw2DColouredVerts,function,custom,low,p269_net,pts=EAX 4 stack args caller-pop; placeholder name
0x00572868,g_feBarUV_8,data,,low,p269_net,runtime-filled arrow UV table 0x57284C..0x572878

Pack corrections
- ctxpack listed 0x102810 as 0x33c and 0x1020A0 as 0x3d0 bytes; pack notes already flag the real ends.
- The pack did not list the CRaceProgress/CRacer progress offset (racer+0x10D0) nor that g_raceState.racerPool[0].progress.slot is the byte at 0x73BB8C; had to search racers.h.
- No stand-ins were listed for Func_198E60 / Register* / LinkRacer / Play in the net harness (created in harness/net/C_vt_003AC6E8.shunt.cpp).
- harness/net/C_vt_003AC6E8.drv.cpp and the src used the same SPoseTail name with different layouts (separate TUs, fine).
- Another agent's edit to include/camera/cameratuning.h briefly broke compiles (CCamLens error); transient.

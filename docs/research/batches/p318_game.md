Batch p318_game report

va | size | status | attempts | note
0x00026050 | 0x7ee (disasm ends 0x2683e; batch said 0x840) | NONMATCHING | 3 builds | C_vt_003A9170::V02 (slot 2 of 0x3A9170/0x3A93E8/0x3A9650/0x3A9C40). Structure, callees, jump table (cases 1,2,3,5; 4 = default) agree; prologue matches only with CONV_ALIGN_NEED() at the top of the body (the pack's alignscan lists 3 aligned callees, a 4th W is needed to make it a provider). Remaining diff is register allocation: game this=EBP, const 6=EDI, ESI free (IsReady takes this in ESI), immediates for 1; ours this=ESI (spilled to [esp+0x18] and reloaded after each IsReady), 6=EBP, a register holding 1 (ECX) in the music blocks. Case 2/3 block layout also differs after the first music block. Not tuned further (permuter candidate).
0x00022F60 | 0x870 | NONMATCHING | 4 builds | C_vt_003AAE48::V00 (slot 0 of the derived status table: 3 x XPhysicalAlloc + lock table layout). All stores/values/loops decoded and correct (entries are CLock {busy,owner,size,ptr} from this+4, stride 0x10; five runs are loops: 34..51, 54..65, 74..92, 93..127, 130..141 of the view). Our scheduler sinks the lea+ptr stores and bunches constant stores (game keeps per-entry order up to a few swaps), so frame is 0x14 vs 8 (5 spill slots vs 2). tried: raw per-field order from the asm, int vs pointer base locals.
0x0005AC20 | 0xa2e (disasm ends 0x5b64e) | not-attempted | 0 | PromptDrawA(CHudSprite *spr (ebp+8), ctx (ebp+0xc)): `and esp,-16`, ~610 instructions of hand-inlined CVec2/CVec4 maths (movss->stack->mov temporaries, 2x2 rotation of the corner arrays, SinCosVec 0x48680, a 5-way Draw2DTexturedStrip (0x1c7710) switch on type at 0x5b563 with table 0x5b650, DrawFadeQuads 0x5dd40, 0x5ca10 unnamed noreturn-looking callee). Out of the 70-call budget after the other two; no src changes in game_010.cpp.

Matched / attempted / assigned: 0 / 2 / 3

TU checks (progress.py): gamemodes_007 60/71 matched (pack said 58/70; no regression), C_vt_003AAE48 7/9 (was 7/8; V00 added as NONMATCHING).

New matching rules / observations
- XPhysicalAlloc is already declared by the XDK headers pulled in through the TU's includes (do not redeclare: C2733). Stand-in: harness/gamemodes/C_vt_003AAE48.xpa.nogl.cpp (stdcall, PIN_FUNC, result escapes).
- 0x22F60: the "id/state/f8/value" CStatusRec view of CStatusTable is shifted by one word from the lock view: the table is a run of CLock-shaped {busy, owner, size, ptr} entries starting at this+4 (entry i at 4+16*i), ptr = running cursor into the buffer (with 0x40/0x400 alignment gaps). owner -1 = anyone, 1 / 2 = the two modes (entries 0x104.. use 1, 0x424.. use 2). The derived lock members (0x98C.. m_lock1D etc.) are the same entry shape.
- 0x26050: the music player's SetMode inline is used with fade = g_sfxScaleD and g_sfxMixFlagsB &= ~4 (same as the sibling 0x25050); old modes 1..5 all take StopTrack and the trailing m_mode == 4 test is live because m_mode is volatile. The block is inlined three times (cases 1 [if m_50], 2, 3).
- The timer at 0x5A9A00 (value, limit, state: head of g_fx / CCoronaFx) is read by the mode code as {state 0 -> value=0, state=1, limit=0.5; state 1 -> wait until value > limit*0.5}. ArmTimer (0x188720) arms the same record with state 2 / limit 0.8.
- Racer pool offsets: +0x134C state (3 = finished), +0x18FA hud-hidden flag (= g_hudHidden 0x73BACA, stride 0x27E0), +0x1758 progress count compared with g_735524+0x3AC (total laps) - 2, +0x27D9 flag set after Notify(0x12).
- A non-provider function needs a 4th "W" for `and esp,-8`: CONV_ALIGN_NEED() at the top of the body worked for 0x26050 when alignscan listed only 3 aligned callees.

Split corrections
- None. Extents: 0x26050 ends at 0x2683e (jump tables follow at 0x26840 and 0x26854/0x26868/0x2687c: three 5-entry tables, one dword table at 0x26840 is the main 5-way switch; the others are the inlined SetMode switch copies); 0x5AC20 ends at 0x5b64e (pack: batch size 0xa48 was too big).

Merge items for header owners (all additions or same-size padding replacement)
- include/gamemodes/modes007.h: C_vt_003A9170: added `virtual void V02();` (slot 2, 0x26050); m_pad48[8] replaced by `float m_48; char m_pad4c[4];` (offsets unchanged); added `bool m_53, m_54;` after m_52 (class grows 0x53 -> 0x55; nothing derives from it).
- include/hud/hudplayer_min.h: CHud: pad150[0x178-0x150] replaced by pad150[0x174-0x150] + `int m_174;` and added `bool Setup();` (0x52AB0, this=EBX); sizeof still 0x178 (CheckSize_CHudMin added).
- src/gamemodes/C_vt_003AAE48.cpp: struct C_vt_003AAE48 gained `virtual void V00();` (overrides CStatusTable::V00).
- Local forward declarations in src/gamemodes/gamemodes_007.cpp (candidates for a header): NoFlowActive() 0x167DF0 (int), FeExitScreen() 0x73C60, NotifyLeader() 0x167EC0, ReturnToFrontEnd() 0x23BD0, `void __stdcall Func_72A30(void *)` 0x72A30, `extern char g_55A120[]`, `struct SModeTimer`, `extern CCoronaFx g_fx` (forward-declared struct).
- harness: new harness/gamemodes/gamemodes_007.p318.cpp (stand-ins + g_fx/g_55A120/g_hudHidden/g_breakerState/CRaceObj::Is390/CHud::Setup), harness/gamemodes/C_vt_003AAE48.xpa.nogl.cpp, drv edits (gamemodes_007.drv.cpp: KeepSlots calls c170->C_vt_003A9170::V02(); C_vt_003AAE48.drv.cpp: struct gets V00, HarnessEntry calls g_status.V00()). Any other harness that defines CHud::Setup / g_hudHidden / g_fx and links gamemodes_007.cpp would now duplicate them.

Proposed config/symbols.csv rows (addresses not already in the file)
0x00022F60,C_vt_003AAE48::V00,func,thiscall,medium,p318_game,"slot 0 of the derived status table: 3 XPhysicalAlloc + lock-entry layout; NONMATCHING (store scheduling)"
0x00026050,C_vt_003A9170::V02,func,thiscall,medium,p318_game,"slot 2 of 0x3A9170/0x3A93E8/0x3A9650/0x3A9C40: single-race mode state machine (states 1,2,3,5); NONMATCHING (registers)"
0x00072A30,Func_72A30,func,stdcall,low,p318_game,"one stack arg (screen object 0x55A120), ret 4, realigns stack; called from 0x26050"
0x0055A120,g_55A120,data,,low,p318_game,"object passed to 0x72A30 by the single-race mode state 3"

Context pack gaps
- 0x26050/0x5AC20/0x22F60: the batch size (0x840/0xa48) differs from the real end; ctxpack noted it correctly.
- Pack listed 0x72A30 as "regs[ecx]" but the ECX read is a `push ecx` stack reservation; it is a __stdcall(void *).
- Pack did not list that CHud in the TU is the hudplayer_min.h view (no Setup/m_174); hudwidget.h cannot be included (twod.h/D3D clash).
- Pack did not mention that g_hudHidden (0x73BACA) is racerPool[i]+0x18FA and 0x5A9A00 is the head of g_fx (CCoronaFx), a timer record.
- The sibling 0x25050 (same TU) and flow_013.music.cpp stand-ins were the useful template; pack could list "sibling function with the same inlined helper".

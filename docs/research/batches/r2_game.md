# r2_game (Opus small batch): gamemodes_013 11/12, now 42/43. NONMATCHING 0x2AEA0 ReceiveSnapshot (memcpy loads src into ESI before dst into EDI in the original)
Rules:
- Taking a global's address in the driver stops LTCG hoisting it out of loops; leave g_netClock un-escaped for 0x2B100.
- Give a non-virtual callee the original treats as pure its real inline body, not an opaque g_fp() call; otherwise this is spilled.
- `if (cond) {...; return true;} return false;` puts `xor al,al; ret` at the end, as the original does.
Merge items:
- CGameMode::V31 should be V31(CRacer*, int) ret 8, so OnEvent31 can override it.
- CNetPlayerCtl (+0x1640..0x1650) should fold into CNetPlayer.
- Duplicate externs in modec.h.
- 0x4AE724+0x188*pad is g_race.input.pads[pad].
0x00029780,C_vt_003AA240::OnEvent31,func,thiscall ret 8,likely,r2_game,"slot 31 (racer;event)"
0x000298D0,CModeCStated::V32,func,thiscall ret 8,likely,r2_game,"slot 32 shared by 9528/9EA0/AA240"
0x00029920,C_vt_003A9528::V01,func,thiscall,likely,r2_game,
0x00029AE0,CModeCStated::V04,func,thiscall,likely,r2_game,"slot 4; tail-calls V00"
0x0002A580,CModeCOnline::Func_2A580,func,this=esi,likely,r2_game,
0x0002B100,MarkPlayersPending,func,,likely,r2_game,"stamps net players' send state with g_netClock"
0x0002B2B0,CModeCOnline::Func_2B2B0,func,this=eax,likely,r2_game,"if m_5d: return to front end"
0x0002B370,CompareRankEntriesF,func,cdecl,likely,r2_game,"qsort comparator, ascending float key then tie"
0x0002BB30,C_vt_003A98A0::V03,func,thiscall,likely,r2_game,
0x0002BBB0,C_vt_003A98A0::V04,func,thiscall,likely,r2_game,
0x0002BC40,C_vt_003A98A0::OnQuit,func,thiscall,likely,r2_game,"slot 7"
0x004D5144,g_snapshotInHeader,data,,likely,r2_game,
0x004D5148,g_snapshotInData,data,,likely,r2_game,

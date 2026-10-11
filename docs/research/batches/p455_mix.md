Report p455_mix

va | size | status | attempts | note
0x00068D00 | 0x2AF (batch said 0x35F) | MATCH | 3 | C_vt_003AC1EC::OnMessage (vtable 0x3AC1EC slot 0). New src/frontend/flow/C_vt_003AC1EC.cpp + harness/frontend/flow/C_vt_003AC1EC.{drv,state}.cpp
0x000A30D0 | 0x34D | NONMATCHING | 4 | COnlineScreen3ABF34::UpdateHints; structure/calls/conventions agree, register homes and frame differ (see annotation). Real source replaces the stand-in in harness open.cpp
0x00186E70 | 0x346 | NONMATCHING | 1 | SFxBurstReq::Burst (was an undefined MVP declaration `__stdcall FxBurst186E70(req, fx)` = a trap in the MVP link); first draft, 197 diff lines, frame 0x94 vs 0xE4

Answers to the coordinator's questions
- 0x68D00 IS the va=? OnMessage handler of C_vt_003AC1EC: vtable 0x3AC1EC slot 0 = 0x68D00 (xbedata), 1 instance at g_menuFlow+0x368. It is the name-entry (profile-name creation) prompt state: Enter opens the name entry (OpenNameEntry), results 0x2E..0x3C go to NameEntryKey, 0x1A/0x1B finish/confirm, 3 returns to the flow. This matches bugs 14/15 (profile name / stats).
- No other class in src defines this vtable under another name: the only references are the C_vt_003AC1EC class in include/frontend/menuflow.h and kState_368 in flow.h; the class was declared and only had a harness stand-in (harness/frontend/flow/menuflow.drv.cpp:41, an empty body, harness-only). So the MVP trap was a missing definition, not a name gap (unlike CFlowState3AC150).
- There was no B3_MVP draft or stand-in of 0x68D00 or 0xA30D0 to remove. 0xA30D0 had a harness stand-in (harness/frontend/online/C_vt_003ABF34.open.cpp) which I removed. 0x186E70 had only an MVP-block declaration (no body anywhere), now replaced by the member function.

Files changed / created
- NEW include/frontend/nameentryflow.h (SNameEntryFlow, OpenNameEntry, ShowSaveMessage, NameEntryKey, ConfirmNameEntry, ScreenFinishLoadStep declarations)
- NEW src/frontend/flow/C_vt_003AC1EC.cpp, harness/frontend/flow/C_vt_003AC1EC.drv.cpp, harness/frontend/flow/C_vt_003AC1EC.state.cpp
- CHANGED src/frontend/screens/screens_019.cpp: NameEntryKey signature (int key, SNameEntryFlow *s) -> (SNameEntryFlow *s, int key) (the EAX operand declared last, M36). Updated harness/frontend/screens/screens_019.drv.cpp (prototype + the one call). screens_019 progress after: 14/18 (same as before as far as the tree shows).
- CHANGED src/frontend/online/C_vt_003ABF34.cpp (UpdateHints added), harness/frontend/online/C_vt_003ABF34.open.cpp (stand-in removed), NEW harness/frontend/online/C_vt_003ABF34.hints.cpp (stand-ins: C_vt_003AB550::Func_EDC70, C_vt_003AB5D0::Func_D4700, C_vt_003AB558::SetItemDisabled, C_vt_003AB558::RefreshItem). TU progress 24/41 (24 matching before; UpdateHints is the new NONMATCHING).
- CHANGED include/physics/corona.h (added SFxBurstRec, SFxBurstReq with member Burst), src/physics/corona.cpp (Burst added before the B3_MVP block; SFxBurstReq and the FxBurst186E70 declaration removed from the MVP block; FxUpdateHits call now g_fxBurstReqs[i].Burst(fx); added #include "audio/sound3d.h"), harness/physics/corona.drv.cpp (g_slotCars/g_burstReq definitions, CallBurst186E70 helper, call from HarnessEntry, sound3d.h include). corona progress 12/54 (unchanged).

New matching rules
- Two byte-table switches of 0x68D00 follow the C_vt_003AC1DC pattern: `case 0x19` = dead code (CONV_ALIGN_NEED) is a table entry that goes to the exit; the inner state switch needs explicit `case 1: case 5: case 10: return;` arms to get its second exit entry.
- NameEntryKey(s, key) with the EAX key declared LAST fixed the call set-up order (game sets eax=key first, then ecx=s); the stand-in uses `g_sink[2] <<= (int)s` to pin s in ECX and key stored first for EAX; W4A_NEEDS_ALIGNED() must come AFTER the param uses in a stand-in, else its own EAX temp pushes the first param into ECX.
- UpdateHints: the hint widget at g_widgetMgr+0xD80 is rebuilt only when (flagsA, flagsB, kind) differ from its +0x10/+0x14/+0x18; flagsA/kind live at [esp+0x10] and the dead `this` stack slot in the game; our build keeps flagsA in a register (not solved; volatile locals swapped the two slots).

Split corrections
- 0x68D00: the function is 0x2AF bytes (0x68D00-0x68FAF), then jump/byte tables up to 0x69060; the tu_split range 0x68D00-0x69060 is fine. 0xA30D0 ends at 0xA341D; 0x186E70 ends at 0x1871B6 (tables after it).

Merge items
- include/physics/corona.h: added SFxBurstRec / SFxBurstReq (additive).
- include/frontend/nameentryflow.h is new (owner: frontend/screens). screens_019.cpp still carries its own local copy of SNameEntryFlow (same layout) and could include the header.
- NameEntryKey's parameter order changed in screens_019.cpp + its driver (list above).

Proposed config/symbols.csv rows
0x00068D00,C_vt_003AC1EC::OnMessage,func,this=ecx 4 stack ret 0x10,matched,p455_mix,name-entry prompt flow state (g_menuFlow+0x368); the va=? trap of bugs 14/15
0x00186E70,SFxBurstReq::Burst,func,this=ecx fx on the stack ret 4,likely,p455_mix,100-particle contact burst; NONMATCHING draft
0x0007FC60,NameEntryKey,func,key=eax s=ecx (declared (s,key)),likely,p455_mix,param order changed to (s, key)

Context pack gaps
- The pack listed "defined src/... (matching)" for the screens_019 callees but "no decl": no header declared them (they were local to screens_019.cpp); the pack could point at "declare in a new header" when callees have no decl.
- Callee list for 0x186E70 said CRandom::PointInRange only; the function also reads g_slotCars (declared in audio/sound3d.h, not among the TU's includes) and the effects object at fixed offsets (rng +0x64558, time +0x64578, sets +0x39E10); the pack's struct section had nothing for CCoronaFx offsets above 0x64550.
- tryfn.py prints every function's diff of the TU (not just the asked one) and --only did not filter the diff blocks; I used a small awk script (build/agent_p455_mix/blk.sh) to cut one function's block.
- 0x186E70's batch entry said a free `__stdcall` with `req` ECX; it is a member (this=ECX, one stack arg, ret 4).

p98_race report

va | size | status | attempts | note
0x00168170 | 0xb8 (batch said 0xe2) | MATCH | 1 | C_vt_003AA0D8::OnMessage (CState vtable slot 0), added to src/race/race_003.cpp; driver gets SetState stand-in + g_stateDummy3 called via CState* volatile
0x00163f70 | 0xc7 | MATCH | 3 | CFlowRecord::Begin(CFlowCar*) (this=ECX, owner=EAX); needed CSphereTree::Init stand-in with ECX pinned (g_sink <<= (int)this)
0x001643b0 | 0xc6 | NONMATCHING | 5 | CFlowRecord::ApplyContacts; original anchors the contact pointer on e[0] (ecx=g_fxContacts, [ecx-4] stamp); ours anchors on e[1]
0x00165750 | 0xeb | NONMATCHING | 7 | CFlowSnapshot::Build; scheduling of idx/x74/ok pushes and pos copy; key ctx via lea
0x00165840 | 0xf2 | NONMATCHING | 1 | CFlowSnapshot::Build2; same diffs as 0x165750 (+ snap->m_c8 = 2 matches)
0x001666a0 | 0xe4 | NONMATCHING | 3 | CFlowPartState::Func_1666A0; this in ESI not EDI, block A/B layout swapped
Counts: 2 matched / 6 attempted / 6 assigned. race_001 15/25, race_003 11/14 (progress.py); no regressions.

New matching rules / findings
- 0x165750/0x165840 argument 2 of 0x1666A0 is the address of a 4-byte `bool ok` local that is later overwritten by Func_166C90's result and pushed as a dword (one1 param of 0x159E80 is bool). Declaring `bool ok; Func_1666A0(..., &ok, ...); ok = ...` reproduces the frame size (0x98) and the slot reuse.
- 0x159E80 stand-in for ECX=one, EDX=pos, XMM0=fov: use fov twice BEFORE an address-taken __fastcall sink `g_fsinkFS(one, (int)pos)` (a use after the call sends fov to the stack); the sink forces ECX/EDX at entry. (Not yet shared with StartShot 0x1654F0, which is still NONMATCHING; it now benefits too.)
- Defining a function that calls a NEED/aligned callee (Build) in a TU and calling it from the driver through a noinline helper changes HarnessEntry's alignment mode and regresses Update 0x165940 (loses `and esp,-8`) and Begin; call such targets with ALIGN_UNTRUSTED_CALL through volatile globals (class-local lambdas can't see locals) instead.
- A stand-in for a function now defined in src must be removed (Build stand-in in harness/race/race_001.standins.cpp removed).

Split corrections
- 0x168170: batch size 0xe2 is wrong; the function ends at 0x168228 (jump table follows, 0x168228-0x168250).

Merge items (include/)
- include/race/flowrecord.h: added CFlowRecord::Begin(CFlowCar*) 0x163F70, CFlowRecord::ApplyContacts() 0x1643B0, CFlowSnapshot::Build2(part, leaf) 0x165840, CFlowPartState::Func_1666A0(CFlowSnapshot*, void*, CFlowEntry*, int, bool) 0x1666A0, CFlowPartState::Func_166790(CFlowEntry*, CFlowSnapshot*, void*, float, float, float, int, bool) 0x166790 (this=EDI, e=EAX, ret 0x1C; stand-in only). Pad fields 0x1000/0x1038/0x1040/0x1044/0x1048 of CFlowRecord are real fields (accessed with casts/macros in race_001.cpp).
- CFlowSnapshot::Build's second parameter is really a CFlowEntry* (m_car at +0x40), declared CFlowLeaf*; the body casts. Snapshot fields: +0x84 CFlowEntry*, +0x90 CVec4, +0xB0 float fov, +0xC8 int.
- src/race/race_001.cpp local FlowShotSetup decl: one1 param is now bool (stand-in updated).
- SFxContact table: the dword at 0x731FC0 (= g_fxContacts-4) is read as a stamp ([ecx-4]); real table likely starts at 0x731FC0 with a leading dword.
- include/camera/cameratuning.h CShotLive: car+0x204 -> object has a key context at +0x30.

symbols.csv rows
0x00168170,C_vt_003AA0D8::OnMessage,func,thiscall,medium,p98_race,flow state vtable 0x3AA0D8 slot 0
0x00163F70,CFlowRecord::Begin,func,custom(this=ECX owner=EAX),medium,p98_race,starts flow record for owner car
0x001643B0,CFlowRecord::ApplyContacts,func,custom(this=EDI),medium,p98_race,resets entries touched by fx contacts
0x00165750,CFlowSnapshot::Build,func,custom(this=EDI) ret 8,medium,p98_race,replay camera shot setup
0x00165840,CFlowSnapshot::Build2,func,custom(this=EDI) ret 8,medium,p98_race,replay camera shot setup mode 0
0x001666A0,CFlowPartState::Func_1666A0,func,custom(this=EAX) ret 0x14,medium,p98_race,picks camera distance triple
0x00166790,CFlowPartState::Func_166790,func,custom(this=EDI e=EAX) ret 0x1C,low,p98_race,not decompiled

Context pack gaps
- 0x168170 size wrong (0xe2 vs 0xb8).
- Pack did not say that 0x165750's 2nd param is a CFlowEntry (m_car at +0x40) nor that Build already has a stand-in in race_001.standins.cpp that must be deleted once defined.
- The pack lists 0x166790 callee as undecoded with no decl; I derived its convention (this=EDI, entry=EAX, 7 stack dwords incl. 3 floats) from 0x1666A0's pushes.

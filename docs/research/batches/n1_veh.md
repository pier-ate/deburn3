n1_veh report: 12 assigned, 12 attempted, 12 MATCH (harness evidence only, not byte-identical proof).

va | size | status | attempts | note
0x00118E10 | 0x18 | MATCH | 1 | CVehicle::MarkRacerFlag (virtual; pinned in driver)
0x00104770 | 0x1a | MATCH | 1 | CNetComms::SetVoicePort (VoipControl 'port'); this=EAX port=ECX
0x0011A470 | 0x1b | MATCH | 2 | CVehicle::ClearTarget; m_220 must be int (store 0), m_224 float -1
0x00104C70 | 0x21 | MATCH | 2 | CVehicle::ReleaseTuning; needed the REAL CVehicleTuning::Unregister (src/physics/vehiclephysics.cpp) as stand-in so Release gets this=EDI
0x0011A7E0 | 0x27 | MATCH | 2 | CListCursor::Prev; `m_index >= 2` (not `> 1`)
0x00118E30 | 0x2d | MATCH | 3 | CVehicle::Func_118E30; stand-in 0x118E60 takes only (partState=EDI, sub=ESI) and reads them without writing the registers
0x0011A7B0 | 0x2e | MATCH | 1 | CListCursor::Next
0x001176F0 | 0x33 | MATCH | 1 | ResetPeerStates(CNetSession*) (session=ESI); sets m_4DA0=5, m_4D99=1 on each player
0x00104800 | 0x35 | MATCH | 1 | SkipBlockHeader(char*) text=EAX; CRT strstr("%}"), strstr("%{")
0x0011A8B0 | 0x38 | MATCH | 1 | CTuningBank::Release (this=EDI, tuning=ECX)
0x00120470 | 0x41 | MATCH | 1 | CVehicle::SetVelocityRatios(const CVec4&) (v=EAX this=ECX)
0x0011FC10 | 0x48 | MATCH | 2 | CVehicle::Refresh (this=EAX)

Files: src/vehicle/playercarrumble.cpp (new), src/vehicle/vehicle_001.cpp (new), include/vehicle/vehiclesim.h (new),
harness/vehicle/{playercarrumble.drv.cpp, playercarrumble.standins.cpp, vehicle_001.drv.cpp, vehicle_001.pcr.cpp,
vehicle_001.standins.cpp, unregister_standin.inc}.
progress.py after: src/vehicle 29/41 (playercarrumble 9/9, vehicle_001 3/3, others unchanged), src/net unchanged
(net_022 2/2, net_020/021 ok), src/physics unchanged (vehiclephysics 1/1).

New rules
- A stand-in parameter combined arithmetically (a + b) after a call writes that register, so it no longer arrives directly in
  ESI/EDI/EBX. To get "arrives directly" only load/store through the pointers.
- A real callee that `push ebx` at entry is not evidence that it reads EBX as a parameter: convprobe listed regs[ebx esi edi]
  for 0x118E60, but the real inputs are only EDI/ESI (the caller's EBX is its own `this` home).
- A wrong clobber/convention in a stand-in changes the CALLER's allocation: Release's `this` landed in EBX instead of EDI until
  Unregister's stand-in was the real source. Prefer including the real matched callee source in the harness
  (harness/vehicle/unregister_standin.inc includes ../../src/physics/vehiclephysics.cpp plus its ValueDB stand-ins).
- A free `__stdcall` stand-in still gets a register convention; pin both params with CONV_STACK to reproduce "push, push, ret 8"
  callees (0x1AD4A0). Member with this on the stack and ret N: CONV_STACK_THIS() (0x1239C0 ret 4, 0x123FD0 ret 8).
- A CNetSession global in a harness drags in the CLobbyClient vtable (53 unresolved externals): use raw storage plus
  /alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage.
- 0.35f (0x39B2B0) and -1.0f (0x3B16C0) are plain literals here (no H7 header include needed); the compiler loads -1.0f first, then
  stores int 0, then the float.

Split corrections / observations
- 0x104770 SetVoicePort is net code (CNetComms +0x820C), not vehicle; so is 0x104790 CNetComms::ForEachTalker (0x104790-0x1047F8).
  net_022 should be 0x104670-0x104800 (SetVoiceMode, CycleVoiceMode, SetVoicePort, ForEachTalker).
- 0x104800 SkipBlockHeader (0x35 bytes, strstr "%}" / "%{") is a text-block helper (callers 0x8F5D5, 0xA5926, 0xA6D5F), probably its
  own small TU; vehicle_001 proper starts at 0x104840 (clears car state at +0x160).
- 0x1176F0 (ResetPeerStates, session +8 player array, player +0x4D99/+0x4DA0) is net/online code inside playercarrumble's range,
  called from 0x119E79.
- 0x11A8B0 uses base 0x478A50 (= g_vehicleTuning[0], six 0x1D0 records) with six pointers at +0xAE0 (0x479530). That lies inside
  g_vehicleTuning[5]+0x190 in the current header, which is inconsistent: g_vehicleTuning is either not a plain array of six 0x1D0 records
  or 0x478A50 starts a larger bank. CTuningBank in vehiclesim.h models it as raw pad + slots[6]. Needs checking by the physics_004 /
  vehicletuning.h owner.

Merge items
- include/net/netvoice.h: added declaration `void SetVoicePort(int port);` to CNetComms (additive).
- include/vehicle/vehiclesim.h is new. Its CVehicle overlaps include/vehicle/carentity.h's CCarEntity (+0xBC speed, +0x204 matrix,
  +0x13F4 racer) and hud/racestate.h's CPlayerCar; fold the fields (m_216/m_217 world stream index, m_220/m_224, wheel states at +0x870
  stride 0xC0 with count at +0x1169, flags at +0x1353, tuning +0x13F8, partState +0xCC4) into one class.
- vehiclesim.h declares g_worldStreams (0x7397C8) and g_frameTime (0x60EA1C, same as debug/entitymgr.h). WorldSectionAt (0x1AD4A0) is a
  free __stdcall there; it is really a CWorldStream member (this and pos on the stack, ret 8, returns char) and should move to
  world/worldstream.h.
- ResetPeerStates uses a local view of the CNetPlayer tail (+0x4D99 bool, +0x4DA0 int); netsession_min.h's CNetPlayer should gain those
  fields and the function become a CNetSession member.
- Undecompiled callees that have stand-ins: 0xFFC80 (CVehicle::SetVelocity, v=EAX this=ESI), 0x11BC60 (a=EAX this=ESI), 0x1239C0,
  0x123FD0, 0x11FC60, 0x118E60, 0x1AD4A0.
- 0x118E10, 0x118E30, 0x11A470 and 0x104C70 have no direct callers: they are vtable entries of the car class; check config/vtables.csv
  to name the slots.

Proposed config/symbols.csv rows (addresses not yet in the file)
0x00118E10,CVehicle::MarkRacerFlag,func,"this=ecx (virtual)",matched,vehicle/playercarrumble,"racer+0x1171 -> flags1353|=2"
0x00104770,CNetComms::SetVoicePort,func,"this=eax port=ecx",matched,vehicle/vehicle_001,"VoipControl(voip,'port',port); net code in vehicle split"
0x0011A470,CVehicle::ClearTarget,func,"this=ecx (virtual)",matched,vehicle/playercarrumble,"+0x220=0 +0x224=-1.0"
0x00104C70,CVehicle::ReleaseTuning,func,"this=ecx (virtual)",matched,vehicle/vehicle_001,"g_tuningBank.Release(m_13F8); m_13F8=0"
0x0011A7E0,CListCursor::Prev,func,"this=eax",matched,vehicle/playercarrumble,"index>=2: --index; repeat delay 0.35"
0x00118E30,CVehicle::Func_118E30,func,"this=ecx a,b on stack ret 8 (virtual)",matched,vehicle/playercarrumble,"calls 0x118E60 then 0x11FC60"
0x0011A7B0,CListCursor::Next,func,"this=eax",matched,vehicle/playercarrumble,"index in [0,count): ++index"
0x001176F0,ResetPeerStates,func,"session=esi",matched,vehicle/playercarrumble,"players +0x4DA0=5 +0x4D99=1 (net code)"
0x00104800,SkipBlockHeader,func,"text=eax ret=eax",matched,vehicle/vehicle_001,"strstr %} / %{ text block helper"
0x0011A8B0,CTuningBank::Release,func,"this=edi tuning=ecx",matched,vehicle/playercarrumble,"slots +0xAE0 x6; Unregister + null"
0x00120470,CVehicle::SetVelocityRatios,func,"this=ecx v=eax",matched,vehicle/playercarrumble,"SetVelocity then wheel[i].+0xC = speed / wheel[i].+0"
0x0011FC10,CVehicle::Refresh,func,"this=eax",matched,vehicle/playercarrumble,"m_216 = WorldSectionAt(streams[m_217], pos); 11BC60; 1239C0; 123FD0(dt)"
0x000FFC80,CVehicle::SetVelocity,func,"v=eax this=esi",likely,,"stand-in only"
0x001AD4A0,WorldSectionAt,func,"stream,pos on stack ret 8; ret=al",likely,,"CWorldStream member in the original"
0x00118E60,Func_118E60,func,"partState=edi sub=esi",likely,,"block copy partState -> vehicle+0x3A80 sub-object"
0x0011FC60,CVehicle::Func_11FC60,func,"this=ecx a,b stack ret 8",likely,,"callee of 0x118E30"
0x0011BC60,CVehicle::Func_11BC60,func,"a=eax this=esi",likely,,"called from Refresh with 0"
0x001239C0,CVehicle::Func_1239C0,func,"this on stack ret 4",likely,,"called from Refresh"
0x00123FD0,CVehicle::Func_123FD0,func,"this,dt on stack ret 8",likely,,"called from Refresh with g_frameTime"

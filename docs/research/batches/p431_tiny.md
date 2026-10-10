p431_tiny report (13 tiny functions, all MATCH in harness, 1 attempt each)

va | size | status | attempts | note
0x00015500 | 0xb  | MATCH | 1 | CFeLoader::Slot7 (src/app/feloadtask.cpp; new method in include/app/feloader.h; PIN_METHOD in drv)
0x00081290 | 0xb  | MATCH | 1 | C_vt_003AC03C::Slot1 (was an empty stand-in in harness/frontend/screens/C_vt_003AC03C.drv.cpp; removed there). NOTE harness/frontend/screenmgr.drv.cpp:161 still has its own empty Slot1 stand-in (fine unless that driver ever includes the src)
0x000FD710 | 0xc  | MATCH | 1 | Func_FD710(void*, CNetSession*) cdecl in src/net/netsession.cpp (same prototype as src/app/feloadtask.cpp:435); PIN_FUNC in netsession.drv.cpp
0x00107940 | 0xc  | MATCH | 1 | CVtCar::SetFlagAndReset (tail jmp to Reset 0x109E40, which stays NONMATCHING); include/vehicle/vtcar.h + PIN_METHOD in drv
0x001B7450 | 0xc  | MATCH | 1 | NetSendHook(const void*) kept its signature, writes through a cast; removed the harness stand-in in online_001.drv.cpp
0x00015650 | 0xf  | MATCH | 1 | C_vt_003A93E8::V38 { return g_tourSetup.cars > 1; } (gameobj.cpp; added virtual V38 to C_vt_003A93E8 in include/gamemodes/gamemode.h, stand-in in harness/gamemodes/moderules.standins.h, g_tourSetup + KeepSlots e8 param in gameobj.drv.cpp)
0x00025FB0 | 0x10 | MATCH | 1 | C_vt_003A9B18::GetQueryValue (slot 57; query+0x68 -> *out). Same bytes serve C_vt_003A99A8 by ICF
0x00154350 | 0x12 | MATCH | 1 | CMusicPlayerImpl::HandleActive (this=EAX); driver calls it once
0x00026BB0 | 0x13 | MATCH | 1 | C_vt_003A9170::GetQueryValue (slot 57; query+0x84 -> *out). Same bytes serve 93E8/9650/9C40
0x0016C370 | 0x15 | MATCH | 1 | CB3AIAvoidanceMap::FreeSpaceAt (plain twin of the inline GetFreeSpace)
0x0016C390 | 0x15 | MATCH | 1 | CB3AIAvoidanceMap::CoverValueAt (plain twin of the inline GetCoverValue)
0x00024750 | 0x16 | MATCH | 1 | C_vt_003A9048::V00 (slot 0)
0x00026CA0 | 0x16 | MATCH | 1 | C_vt_003A9770::V00 (slot 0; same store order serves 99A8/9B18/9D50)

13/13 matched, 13 attempted, 13 assigned. None of the addresses was a non-function.
Progress: gamemodes_007 64/76 (was 60/72 + 4 new), gameobj 44/53 (+1), feloadtask 8/12 (+1), netsession 14/23 (+1), C_vt_003B1108 15/31 (+1),
online_001 30/44 (+1), audio_020 35/44 (+1), ai_014 8/20 (+2), C_vt_003AC03C 4/5 (+1). Re-ran progress for gamemodes_0*, gameobj, C_vt_003AC148,
C_vt_003AC0A4, score: all TUs still build, no TU went to zero.

New matching rules / notes
- Tiny virtual-slot overrides: declare the virtual in the class header, add a stand-in under the right #ifndef block of harness/gamemodes/moderules.standins.h (HAVE_GM007_SLOTS / HAVE_GAMEOBJ_SLOTS), define it in the src; all four store/getter shapes matched first try with natural C (store order = asm order).
- 0x16C370/0x16C390: the game's GenerateTarget (0x16C4B0) calls these out of line (16 + 2 sites); the src uses the inline GetFreeSpace/GetCoverValue. Replacing those inline calls in GenerateTarget with FreeSpaceAt/CoverValueAt is the obvious next try for that NONMATCHING function (not tried, out of scope).

Merge items (header owners)
- include/gamemodes/gamemode.h: added `virtual bool V38();` to C_vt_003A93E8 (only addition).
- include/gamemodes/modes007.h: added V00 to C_vt_003A9048 and C_vt_003A9770, GetQueryValue to C_vt_003A9B18 and C_vt_003A9170.
- include/app/feloader.h: CFeLoader::Slot7. include/vehicle/vtcar.h: CVtCar::SetFlagAndReset. include/audio/musicplayerdata.h: CMusicPlayerImpl::HandleActive. include/ai/aiavoidance.h: FreeSpaceAt/CoverValueAt.
- include/frontend/online/screens_C_vt_003ABE74.h:112 declares `void NetSessionCallback1()` for 0xFD710 with a wrong signature (the function is cdecl bool(void*, CNetSession*), real name Func_FD710 in netsession.cpp). src/frontend/online/C_vt_003ABE74.cpp:257 stores NetSessionCallback1 into m_50 (type void(*)()). Not changed (stand-in in harness/frontend/online/C_vt_003ABE74.drv.cpp:82); the MVP link has no definition for NetSessionCallback1 and should use Func_FD710 with a cast.
- No existing declaration changed signature. Removed two harness stand-ins that are now real src (C_vt_003AC03C::Slot1 in the AC03C drv, NetSendHook in online_001 drv).

Split corrections: none.

Proposed config/symbols.csv rows (check each address is not already present)
0x00015500,CFeLoader::Slot7,function,thiscall,medium,p431_tiny,virtual slot 7 of 0x3A9E7C; stores 0x19 at +0x238
0x00081290,C_vt_003AC03C::Slot1,function,thiscall,medium,p431_tiny,virtual slot 1; clears g_widgetMgr+0x5D38
0x000FD710,Func_FD710,function,cdecl,medium,p431_tiny,lobby callback (void*, CNetSession*) -> Func_FD6B0; returns true
0x00107940,CVtCar::SetFlagAndReset,function,thiscall,medium,p431_tiny,virtual slot 3 of 0x3B1108; sets +0x4D0 then tail-jumps to Reset 0x109E40
0x001B7450,NetSendHook,function,cdecl,medium,p431_tiny,clears bit 0 of the packet's first byte
0x00015650,C_vt_003A93E8::V38,function,thiscall,medium,p431_tiny,slot 38 of 0x3A93E8/0x3A9650; g_tourSetup.cars > 1
0x00025FB0,C_vt_003A9B18::GetQueryValue,function,thiscall,medium,p431_tiny,slot 57 (ret 0xC) of 0x3A99A8/0x3A9B18; *out = query+0x68
0x00154350,CMusicPlayerImpl::HandleActive,function,custom,medium,p431_tiny,this=EAX; m_handle && m_handle->IsActive()
0x00026BB0,C_vt_003A9170::GetQueryValue,function,thiscall,medium,p431_tiny,slot 57 (ret 0xC) of 0x3A9170/93E8/9650/9C40; *out = query+0x84
0x0016C370,CB3AIAvoidanceMap::FreeSpaceAt,function,custom,medium,p431_tiny,this=EAX idx=ECX; m_b[i]*8/255; plain twin of inline GetFreeSpace
0x0016C390,CB3AIAvoidanceMap::CoverValueAt,function,custom,medium,p431_tiny,this=EAX idx=ECX; m_c[i]*500/32767
0x00024750,C_vt_003A9048::V00,function,thiscall,medium,p431_tiny,slot 0; slots/flags/m_40 reset
0x00026CA0,C_vt_003A9770::V00,function,thiscall,medium,p431_tiny,slot 0 of 9770/99A8/9B18/9D50; same resets, different store order

Context pack gaps
- Pack did not say that 0x81290's Slot1 and 0xFD710's callback already had empty/placeholder stand-ins or differently-signed declarations (found by grep).
- Pack listed 0x24750/0x26CA0 as "slot 0" without naming that CGameMode::V00 is the slot to override; and slot 57 = GetQueryValue needed a manual lookup in gamemode.h.
- progress.py was run in the background by mistake once (against the task rules); it finished cleanly.

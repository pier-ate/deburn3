esc20 (Opus): complete the F01 game-mode vtables in source
(real slot signatures on CGameMode; the consolidation4 tiny slot bodies become virtual overrides)

## Result
- CGameMode: 32 placeholder slots given real signatures (below). All 41 consolidation4 mode slot bodies are now
  virtual overrides (Slot65True included, after the slot-65 bool finding). 21 larger non-virtual slot methods in
  gamemodes_007/013 (OnV20/OnV21/OnV23/OnV25/OnV26/OnV29/OnV33/OnV53/OnEvent31/OnSlot29/Slot17Text/
  Func_273F0/Func_29DF0/Func_29F30) are also real overrides now.
- 3 new tiny slot bodies decompiled (all MATCH): 0x15610, 0x156F0, 0x15730.
- 3 vtable views retired: CModeIface66 (modes007.h), CModeSlot58View (gamemodes_013), CSessionMode36 (C_vt_003AC148).
- Harness: game/gameobj 40/45 -> 43/48, gamemodes_007 57/65, gamemodes_013 60/72, gamemodes_006 1/1 (unchanged).
  The includer set (51 TUs that include gamemode.h / modes007.h / moderules.standins.h, transitively) was re-run
  after each family: 0 matches lost.
- Full progress.py: before 2109/2889 (build/esc20_before.json). After: see build/esc20_after.json (the end of this file).
- integrate.py esc20: "all clean" (it re-checked 34 TUs).
- ltcgfull: 1683/2900 (consolidation4 left it at 1678/2885), 0 compile failures. Every tiny slot body matches there.

## Per class: slots given signatures / bodies made virtual
CGameMode (include/gamemodes/gamemode.h). Signatures from the bodies' ret N and return register in all 16 vtables:
  V12 int, V14 int, V15 int, V17 const unsigned short *, V20(CCarEntity*), V21(CRacer*, int), V22(int),
  V23(CRacer*, CRacer*), V24(int), V25(int, CCarEntity*, CCarEntity*, int) bool, V26(CRacer*), V29(CRacer*),
  V31(CRacer*, int), V34/V35 bool, V36 int, V37 int, V38-V42 bool, V45/V47/V48 bool, V53 bool,
  slot 56 = `unsigned char SlotActive(int)` (was V56), V58 int, V59(int), V61 bool, V66 bool,
  slot 65 BothKindZero: int -> bool.
  Bodies (now the base virtual's definition): 0x15590 ScoreFlags (was ScoreFlagsAll), 0x155A0 GetBoostEarnScale
  (BoostEarnScale1), 0x155C0 BothKindZero (Slot65True), 0x15600 V37 (Ret6), 0x17740 V15 (Ret3), 0x249B0 V22 (NopArg),
  0x24B90 V14 (RetZero), 0x24BA0 V31 (NopArgs2), 0x278A0 SlotActive (now virtual).
CGameModeB: BothKindZero 0x243A0 -> bool, written `return a->kind == 0 && b->kind == 0;` (MATCH; the if/return form
  as bool differs).
CModeCOnline: 0x155E0 V36 (Ret7), 0x155B0 SlotActive (Slot56False), 0x15670 V54 (Set49), 0x15680 V55 (Set4A),
  0x29D30 V20 (OnV20), 0x29DF0 V23 (Func_29DF0), 0x29F30 V25 (Func_29F30).
CModeCStates: 0x156C0 V58 (GetM68), 0x156F0 V59 (new).
C_vt_003A9280: 0x15640 V10 (Ret15), 0x156D0 Slot13 (Ret19), 0x156E0 V62 (GetM64).
C_vt_003A9EA0: 0x15630 V10 (Ret13).
C_vt_003A98A0: 0x15700 Slot13 (Ret20), 0x15720 V58 (GetM70), 0x15740 V61 (GetM11E, bool), 0x15710 V62 (GetM6C),
  0x15730 V59 (new), 0x2BCB0 V17 (Slot17Text).
C_vt_003A9528: 0x15690 Slot13 (Ret16).
C_vt_003AA240: 0x156A0 Slot13 (Ret17), 0x28E50 V25 (OnV25), 0x28F10 V29 (OnSlot29), 0x296C0 V23 (OnV23),
  0x29780 V31 (OnEvent31), 0x29080 V20 (OnV20).
C_vt_003A93E8: 0x24B80 V10 (Ret14).
CModeSlots (modes007.h): 0x247C0 V04 (ClearState), 0x155D0 V66 (Is40Eq2), 0x273F0 V23 (Func_273F0).
C_vt_003A9048: 0x156B0 V15 (Ret18), 0x249C0 V25 (Slot25False), 0x24B50 GetBoostEarnScale (BoostEarnScale3),
  0x24960 V20 (OnV20; parameter is the CCarEntity: +0x13F4 is m_racer, same offset as progress.opponent),
  0x273D0 V21, 0x26B90 V23, 0x249D0 V26, 0x24B20 V53.
C_vt_003A9170: 0x25FC0 V00 (ClearM51M40), 0x26890 V04 (ClearM51M40M05), 0x26B40 V08 (GetM51), 0x26BA0 V25
  (Slot25True), 0x26C10 Slot63 (Is40Eq4), 0x155F0 V66 (Is40Eq3), 0x269C0 V10 (Ret10), 0x15610 V41 (new),
  0x26B50 V20 (OnV20, now CCarEntity*).
C_vt_003A9770: 0x271E0 Slot11 (Ret2).
C_vt_003A99A8: 0x25040 V01 (StartViaB18), 0x25A30 V23, 0x25C50 V29, 0x25F40 V33.
C_vt_003A9D50: 0x24E30 V26.
Earlier (consolidation4) and still virtual: 0x15560 CPlayerFlow::Init, 0x21D50 C_vt_003AAE18::OnMessage,
0x1AF30 CNetRaceTask::GetLapCount, 0x1213A0/0x1213B0 C_vt_003B11EC::V01/V03.

va | size | status | attempts | note
0x15610 | 0x16 | MATCH | 1 | C_vt_003A9170::V41 `return m_40 == 1 || m_40 == 4;` (bool; mov eax,1 form), slot 41 of the 0x3A9170 family
0x156F0 | 0x0F | MATCH | 1 | CModeCStates::V59 `m_68 += value` (slot 59 of 0x3A9280/0x3A9EA0)
0x15730 | 0x0F | MATCH | 1 | C_vt_003A98A0::V59 `m_70 += value`
0x243A0 | 0x29 | MATCH | 2 | BothKindZero int -> bool (expression form); the if/return bool form differs
0x278B0 | - | NONMATCHING | 1 | the slot-65 `test al` part of its note is fixed by the bool slot; the register rotation remains (note updated)
(every renamed body: MATCH before and after, harness and ltcgfull)

## Vtables now complete
None of the 16 F01 vtables is complete yet. Slots defined in src, per vtable (after esc20):
0x3A9048 64/67, 0x3A9170 64/67 (65 with 0x15610), 0x3A9280 62/65 (63), 0x3A93E8 63/67, 0x3A9528 63/65, 0x3A9650 63/67,
0x3A9770 62/67, 0x3A98A0 63/65 (64), 0x3A99A8 62/68, 0x3A9B18 62/68, 0x3A9C40 64/67, 0x3A9D50 61/67, 0x3A9EA0 63/65 (64),
0x3A9FB8 63/67, 0x3AA130 64/67, 0x3AA240 64/65.
Still missing:
- 0x1E8760 (`mov eax,1`) and 0x1F30D0 (`mov eax,4`): ICF'd with code in other TUs, so they need that TU's name.
- 0x15650 (slot 38 of 0x3A93E8/0x3A9650: `return g_463B14 > 1;`): the global 0x463B14 is unnamed.
- Not decompiled: 0x24750 / 0x26CA0 (slot 0 resets: m_28/m_38/m_04/m_05/m_40, tiny, gamemodes_007), 0x25FB0 /
  0x26BB0 (slot 57 GetQueryValue variants), 0x24400 / 0x25500 (slot 67), 0x24BB0 / 0x25050 / 0x26050 / 0x26D30
  (slot 2 state machines), 0x29140 (0x3AA240 slot 27).
These are cheap batch-agent items (the stand-ins pattern is in moderules.standins.h).

## Left / merge items for header owners
- Slot counts: CGameMode declares 67 slots, but the group C vtables (0x3A9280, 0x3A9528, 0x3A98A0, 0x3A9EA0,
  0x3AA240) have 65. Slots 65/66 (BothKindZero, V66) belong to an intermediate base of the 67-slot modes, and
  0x3A99A8/0x3A9B18 add slot 67. Not moved: gamemodes_007 calls BothKindZero from C_vt_003A9048 (fine), but this
  matters only for emitted vtable data, not for functions.
- Slot 21 and slot 25 still have conflicting parameter types: C_vt_003A9170 0x26A70 (CRacer*, CRacer*) and
  C_vt_003A99A8 0x25970 / 0x27500 (int, CRacer*, CRacer*, CRacer*) stay non-virtual (OnV21, OnV25, Func_27500).
  As with slot 20, the "racer" parameters are probably CCarEntity* (check the +0x13F4 use) before making them overrides.
- CModeIface (gamemodes/modec.h) is still a full 60-slot view with void placeholders; its callers (gamemodes_013
  ModeIface(this).OnSlot29, others) can now call CGameMode's real slots.
- C_vt_003B11EC declares 4 of its 6 slots.
- PROGRESS.md backlog: mark the consolidation4 "CGameMode placeholder slots" item done (esc20).

## New rules (docs/RULES.md "Vtable slots (esc20)"; docs/research/ltcg-matching.md "Vtable slots: signatures,
ICF bodies and virtual overrides (esc20)")
- A body that returns through EAX (`xor eax,eax` / `mov eax,1`) can still be bool: VC7.1 widens a returned branchy
  `||` / `&&` expression (0x15610, 0x243A0). Callers' `test al` vs `test eax` decides (0x278B0 tests al after slot 65).
- One ICF body in many slots: define it once under the slot where it is the base default; other slots declared only.
- Keep virtual bodies in a harness with a qualified direct call (`p->Cls::Vnn()`) or a vtable instance; PIN_METHOD
  on a virtual pins a vcall thunk. Shared stand-ins: moderules.standins.h + HAVE_GAMEOBJ_SLOTS / HAVE_GM007_SLOTS /
  HAVE_GM013_SLOTS (the TU under test defines them). moderules.standins.h now includes modes007.h.

## Harness/driver edits
- harness/gamemodes/moderules.standins.h: retyped stand-ins; HAVE_* guards; stand-ins for every new override.
- harness/game/gameobj.drv.cpp, harness/gamemodes/gamemodes_007.drv.cpp: PIN_METHOD pins replaced by exported
  KeepSlots(...) functions with qualified calls; gamemodes_007.drv defines HAVE_GM007_SLOTS.
- harness/gamemodes/gamemodes_013.drv.cpp: member-pointer pins/calls of the renamed slots replaced by qualified calls;
  HAVE_GM013_SLOTS.
- harness/gamemodes/gamemodes_005.drv.cpp (CModeCaller::V45 -> bool), gamemodes_002.drv.cpp (BothKindZero -> bool).

## Split corrections
None.

## Proposed config/symbols.csv rows (new addresses only)
0x00015610,C_vt_003A9170::V41,function,thiscall,high,esc20,slot 41 of 0x3A9170/0x3A93E8/0x3A9650/0x3A9C40/0x3AA130; m_40 == 1 || m_40 == 4 (bool)
0x000156F0,CModeCStates::V59,function,thiscall,high,esc20,slot 59 of 0x3A9280/0x3A9EA0; m_68 += value (ret 4)
0x00015730,C_vt_003A98A0::V59,function,thiscall,high,esc20,slot 59 of 0x3A98A0; m_70 += value (ret 4)
0x00015650,C_vt_003A93E8::V38,function,thiscall,medium,esc20,slot 38 of 0x3A93E8/0x3A9650; returns dword 0x463B14 > 1 (not decompiled)
0x00024750,C_vt_003A9048::V00,function,thiscall,medium,esc20,slot 0 of 0x3A9048; clears m_28/m_04/m_05/m_40 and sets m_38 = 1 (not decompiled)
0x00026CA0,CModeSlots::V00,function,thiscall,medium,esc20,slot 0 of 0x3A9770/0x3A99A8/0x3A9B18/0x3A9D50/0x3A9FB8; clears m_04/m_40/m_28/m_05 and sets m_38 = 1 (not decompiled)
Renames of existing rows (the coordinator should update them): 0x15590 CGameMode::ScoreFlags, 0x155A0
CGameMode::GetBoostEarnScale, 0x155B0 CModeCOnline::SlotActive, 0x155C0 CGameMode::BothKindZero, 0x155D0
CModeSlots::V66, 0x155E0 CModeCOnline::V36, 0x155F0 C_vt_003A9170::V66, 0x15600 CGameMode::V37, 0x15630
C_vt_003A9EA0::V10, 0x15640 C_vt_003A9280::V10, 0x15660 C_vt_003A9B18::V10, 0x15670 CModeCOnline::V54, 0x15680
CModeCOnline::V55, 0x15690 C_vt_003A9528::Slot13, 0x156A0 C_vt_003AA240::Slot13, 0x156B0 C_vt_003A9048::V15, 0x156C0
CModeCStates::V58, 0x156D0 C_vt_003A9280::Slot13, 0x156E0 C_vt_003A9280::V62, 0x15700 C_vt_003A98A0::Slot13, 0x15710
C_vt_003A98A0::V62, 0x15720 C_vt_003A98A0::V58, 0x15740 C_vt_003A98A0::V61, 0x17740 CGameMode::V15, 0x247C0
CModeSlots::V04, 0x249B0 CGameMode::V22, 0x249C0 C_vt_003A9048::V25, 0x24B50 C_vt_003A9048::GetBoostEarnScale,
0x24B80 C_vt_003A93E8::V10, 0x24B90 CGameMode::V14, 0x24BA0 CGameMode::V31, 0x25040 C_vt_003A99A8::V01, 0x25FC0
C_vt_003A9170::V00, 0x26890 C_vt_003A9170::V04, 0x269C0 C_vt_003A9170::V10, 0x26B40 C_vt_003A9170::V08, 0x26BA0
C_vt_003A9170::V25, 0x26C10 C_vt_003A9170::Slot63, 0x271E0 C_vt_003A9770::Slot11, 0x243A0 CGameModeB::BothKindZero
(bool, thiscall ret 8).

## Process
- About 135 tool calls. Never ran git. Scratch: build/agent_esc20/ (slot table f01_after.txt, slotret.py, the
  patch scripts, includers.py, and a list-filter copy of progress.py: prog.py).
- One harness experiment (BothKindZero as bool, if/return form) ran while the baseline progress was still in the
  early TUs; it was reverted before the baseline reached gamemodes (verified: baseline gamemodes_006 1/1).

## Final full progress.py (build/esc20_after.json)
- 2063/2833 in the full run. Per-function compare against build/esc20_before.json: 52 "lost", none from esc20:
  - 45 in net/ and cg1/online/ (net_013-017, netsession, online_002-006): compile error `'Vfn15' : is not a member
    of 'CLobbyClient'` (harness/net/lobby_vstubs.h, harness/cg1/online/lobbystubs.h). include/cg1/lobbyclient.h was
    edited at 10:38 by a concurrent batch agent, after this task's baseline (10:06). None of these TUs includes
    gamemode.h, modes007.h or moderules.standins.h. Owner: the agent that is changing lobbyclient.h.
  - 7 in audio/vehicleaudio.cpp: LNK1104 (case.dll locked by a concurrent run). Re-run alone: 9/17 (baseline 7/15).
- Gains: +3 for esc20 (0x15610, 0x156F0, 0x15730), plus other agents' work.
- The 51 TUs that include the esc20 headers (transitively): 0 lost (build/agent_esc20/tus3.json + playercarrumble re-run).

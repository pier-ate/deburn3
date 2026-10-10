Batch p433_dbg report

va | size | status | attempts | note
0x0001F450 | 0x230 | NONMATCHING | 5 | ResetTrackRecords (profile_002). Cases 0 and 1 (and the whole prologue / jump table / name copy) match with indexed rows (`SRecordRow *row = &tab->rows[i]` in a for loop; a row-pointer walk made EAX/ECX/EDI swap). The game's cases 2 and 3 are two separate loops (2: counter on the stack, 3: counter in EBP and the BX zero re-made); the compiler merges our two identical bodies into one. do-while / shared counter variants worse.
0x001AD120 | 0x22E | NONMATCHING | 6 | CMeshRenderer::RenderWater(fov, refl, list=EDI) (entitymgr). Promoted out of B3_MVP (draft RenderStreamWater deleted, MVP call site updated). Prologue, mask loop, blur loop, reflection pass match; last loop: game keeps ty in EBX with part spilled and list in EDI, ours moves list to the stack (ret 0x10). RenderGroup 0x1AD050 keeps its MATCH only via the file-static __forceinline wrapper RenderReflGroup (esc44).
0x001A99F0 | 0x241 | not-attempted | 0 | CEntTypeE ctor: needs the real C_vt_003B1188 family (6 derived classes x {0x820:6x0xC0, 0xCE0:6x0xC0, 0x1170:2x0x20, 0x11D0:6x0x40} member arrays, element ctor = 0x1A9C40, vector-ctor-iterator inlined into 6 loops) laid out as members of CEntTypeE; out of budget. Currently still the stand-in EntityMgr_InitBuffers in harness/debug/entitymgr.standins.cpp (no src definition, so no FUNCTION line was added).
0x001ACE00 | 0x244 | NONMATCHING | 5 | SCrashPropTable::Draw(numLinks, base, offs) this=EDI (entitymgr; draft Mvp_DrawCrashProps_1ACE00 in render_010.cpp deleted, MVP call site now `((SCrashPropTable *)((char *)&g_crashCueCount - 0xC))->Draw(...)`). Frame (and esp,-16 via CONV_ALIGN16_OBJ), SetBox/SetType calls, stride branches, Slot44 vcall (real thiscall via CGameMode::Slot44) match; allocation of g_streamIndex/rec-offset homes differs (game: index in EBX + [esp+0x1c], rec offset [esp+0x14]).

Counts: 0 matched / 3 attempted / 4 assigned (entitymgr 22/30, profile_002 11/18, no previously matching function regressed; render_010 0/2, playercarrumble 24/55 unchanged).

New matching rules
- A for loop over `&tab->rows[i]` (index form) keeps the row in ECX and `last` recomputed per iteration (`lea edi,[ecx+0x10]`); the pointer-walk form (`row++`) lets LTCG merge row/last into one induction variable (ResetTrackRecords 0x1F450: 414 -> 0 diff lines in cases 0/1).
- Two identical case bodies in a switch inside a loop are merged by the compiler even when written twice; the game's two loops (cases 2 and 3 of 0x1F450) differ in allocation, so their source differs somehow (unsolved).
- RenderGroup (this on stack, group=EBX) called from a frame holding CBoxCorners/CVec4 locals lost EBX (ret 8); calling it through a file-static __forceinline wrapper restored the MATCH (esc44 again).
- The game's SetStreamSource stride `*type == 9 ? 0x18 : 0x14` is two calls (if/else), not a ternary (sete/lea otherwise).
- A virtual call with no stack args and edx = vtable (`mov edx,[ecx]; call [edx+0xB0]`) is a real thiscall: declare the base class virtual (CGameMode::Slot44), do not cast to __fastcall (it zeroes EDX).

Split corrections: none.

Merge items (include/ additions, nothing changed or removed)
- include/debug/entitymgr.h: added SCrashProp, SCrashPropTable (+ Draw 0x1ACE00).
- include/world/staticworld.h: CMeshRenderer::RenderWater(float, CMeshGroupList *, CMeshGroupList *) 0x1AD120.
- src/render/render_010.cpp (MVP block only): deleted Mvp_DrawCrashProps_1ACE00; added LightVolumeDrawInstancesLit(char count, const float *m, CLightVolume *lv, char all) as the real 0x3AAD0 symbol (wrapper over the static MVP draft); entitymgr.cpp declares it. render_010 harness: nothing else needed.
- harness/debug/entitymgr.drv.cpp: HarnessEntry now calls RenderWater and SCrashPropTable::Draw. New stand-ins: harness/debug/entitymgr.water.cpp (SetBlurPassStates, SetTrailPassStates, ReflectView, SetViewTransforms (PIN_FUNC), SetVertexShaderConstant1, LightVolumeDrawInstances, LightVolumeDrawInstancesLit), harness/debug/entitymgr.floor.nogl.cpp (copy of render_009.floor.nogl.cpp). profile_002.drv.cpp: removed the ResetTrackRecords stand-in, defines g_defaultRecordName (0x3C83D4).
- MVP: re-link needed to confirm SCrashPropTable::Draw / RenderWater drafts behave (not run). Behaviour change in Draw vs the old draft: the slot-44 call is now a thiscall without the dummy edx argument; props the loose list draws when `type == t`.

Proposed symbols.csv rows (addresses already present are not repeated; these update names only if wanted)
0x003C83D4,g_defaultRecordName,data,,medium,p433_dbg,L"#@|^" placeholder name of an empty leaderboard row (.data)
0x00737674,g_crashPropTable,data,,likely,p433_dbg,SCrashPropTable (matrices +4, loose count +0xC, type count +0x12, per-section counts +0x14 / lists +0x18, loose props +0x1C)

Context pack gaps
- 0x1AD120: the pack called it a free function with EDI; it is a CMeshRenderer member (like RenderList 0x19B1B0): `this` = &g_flowRecords[2]+8 pushed last.
- 0x1ACE00: the pack lists the vcall as slot 44 with no hint that CGameMode::Slot44 (include/gamemodes/gamemode.h:82) already declares it; src draft used a fastcall cast.
- 0x1F450: the pack did not say the stand-in ResetTrackRecords sits in the driver (harness/profile/profile_002.drv.cpp) and must be deleted when the real one lands.

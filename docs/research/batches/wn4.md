# wn4: better names from the comment rounds, and the original's mistakes

Two lists, nothing in the source changed, nothing built or tested. Each name and each mistake was compared with the code; most new names were searched for in src, include, port, harness and config.

## Names: `build/names2/wn4.csv`, 195 rows (165 sure, 30 likely)

From cm1-cm3, dr4, dr5. 48 members, 47 functions, 35 globals, 23 constants, 16 methods, 15 classes, 6 locals, 5 files. Not applied.

- **Part of a FUNCTION symbol** (6): SDebugWallBuffer, BeginReplayFrame, CanContinue, CrashBreakersLeft, OnQuit, CAmbientLoop.
- **ORDER** (23 rows): constants and constant tables whose place may follow from the name; apply them apart from the rest and prove them with the final link.
- **Merges** (3): g_onlineCrashRulesMode = g_roadRageLogic, FindVehicleSlot = CrashEventIndexOf, g_musicCueVolume = g_k3EC95C.
- **Chains and exchanges**: CheckTraffic / AddTrafficCars, SStageRec, CLightLanes, the four times of eatrax.cpp, replaycamerastate / watchotherstate. "By hand" marks common words.

Not listed:
- RwSoundStop 0x1FB100 and RwSoundStopHandle 0x20BCE0 are RwaSoundPlay and RwaVoicePlay of our RenderWare source: a merge, but the parameter types differ.
- `aliasscan.py`: 75 addresses with two names, 56 of them only in the harness. In src the render state tables remain (g_rsValueTab .. = g_rwXbRenderState .., g_blurSlot.. = g_rwXbStageState.., g_2dBoundTexture = g_rwXbStageTexture).
- Constants in files that say "do not rename": krLightDamageBoost, krHeavyDamageBoost, krLapGapLead, krShotAEyeDistance, krShotCDistance (the last two are heights).
- Wrong types, not names: CStreamPool::m_unread is m_section[1]; CB3OnlineTurnBasedCrashLogic uses CModeCRun::m_state as its memory lock.
- Kept, PS2 name or right as it is: CB3HUDLap, `risk` of AddSpan, CMeshRenderer::RenderWater, m_onlineSlamPercent. Nearly all of dr4's and dr5's names were done already. CDebugBox min / max and m_impulse / m_force read right today.

## Mistakes: `docs/research/original-bugs.md`, 96 rows (67 read in the code, 29 probably)

One is fixed in the PC version (0xB6F90). A few rows come from GAME BUG notes in the code and not from the reports (0x5CA10, 0x1A20F0, 0x1BBE0, 0x176290, 0xA9A90, 0x216DB0).

- **New**: the three online crash modes each ask IsAftermathPlaying for a state that they never enter; their comments call it only "always false".
- **Dropped**: 0x167940 (no cleared flag found), the attacker's lastWasShunt (UpdateWobble needs it), 0x18510 (one profile per slot), 0x22520 (left-over step), 0x508B0 (meant so), 0x1551E0 (no mode of kind 2), 0xFCC90 and LoadMovie (equal arms), IsReliableMsgType, the satnav's phases (length 0), DAMAGE CRITICAL's sound and CSlotRecord's hold time (not found).

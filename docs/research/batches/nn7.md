# nn7: the names of nn6 applied, doubled structs merged

4254 of 4254 and EA 433 of 433 match in the harness, no ERROR or DRIFT; `datawrong.tsv` is unchanged. No full link was run.

**Applied:** 29 of the 44 rows of `build/names2/nn6.csv` with renamemembers.py (92 places). 11 more belong to structs that are gone or changed now (below).

**Skipped, not proved:** `CVehicle::m_4AC0` (`m_hornHeld`: it is only ever cleared) and `CB3HUDScore` `m_c0`, `m_138`, `m_13c` (`m_messageId`, `m_unusedText..`: only cleared; `m_c0` lies inside the message's bar entry).

**Doubled structs, now one**
- `CFeViewRecord`, `CBoostFx`, `SFeViewBlurRec` and `SBlurView` are `SBlurView`, in the new `include/render/blurview.h`.
- `CFixupHeader` is `CCollMesh` (`include/cg1/intersection.h`). Both were right about +0x28: Fixup (0x1B02B0) reads the word as the number of meshes, Query (0x1AF980) reads its low byte as the kind of the root, but only when +0x2A is 0. In all 97 heads looked at in two tracks' streamed.dat, +0x28 is the number of leaves and +0x2A that of inner nodes, one less. So: `m_numLeaves`, `m_numNodes`.
- `SGroupFade` is `SStreamGroupSlot`; `SSeg` of StepLaneChoice (0x1A33B0) is `CTrafficSection`.
- `SView2DRoot` stays beside `CGt2dFrame`: its rectangles must be `SRect2D` for SetUnit's loops. Its `m_48` is `parent` now.

**Types:** `CWaveBank::m_5f[]` split into `m_started`, `m_updateStopped`, `m_boosting`; `SCarBody::m_730` is padding; `CB3FrontEnd::m_raceSetupPlayer` is a char, `CVehicleAudio::m_unusedVoice` a `CSfxVoice *`; raw offsets in signin, connect and yesno are `g_netSession.m_quitting` and `g_game.quit`.

**Comments:** "written, never read", "no reader found" (offsets under 0x200) or "never used" at the members of nn6's list. For 26 of the single objects the absolute addresses were searched in .text too: no reader. `CRoadNode::m_corner` says what it is. The 11 members that are read but not understood have no such comment.

**Watch in the full link**
- Changed decorated names: ComputeBoostFx, SetupBoostFx, FeViewPassA/B, FeViewDrawPasses (parameter `SBlurView *`), `CCollMesh::Fixup`.
- StepLaneChoice, UpdateGroupFades (0x1CDBC0), InitPoolView2D (0x1C17F0) and Fixup read through other types; streamfade.cpp includes one more header (audio/listener.h).
- signin, connect and yesno store through members, not through a char pointer.

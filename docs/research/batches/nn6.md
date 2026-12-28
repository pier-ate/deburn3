# nn6: members still named by their offset, Criterion's code

About 267 members (697 lines, 237 files; `src/eaonline` and `src/renderware` left out). **44 named** in `build/names2/nn6.csv` (17 sure, 27 likely), 223 stay. Nothing is applied or compiled yet. No new name exists already in its class; base classes were not checked.

| The 223 that stay | Count | Can it be named? |
|---|---|---|
| only written (cleared or set), no reader found | 185 | not from this game's code; at most `m_unused..` where the kind is proven |
| never used, or only loaded from a file | 24 | no; some may be padding |
| read, meaning not known | 11 | yes, 5 of them with more work; the 6 camera ones are only copied |
| overlaps other members | 3 | no: the declaration must be changed (below) |

So about 5 more can get a real name. "No reader" comes from a scan of the game's disassembly by displacement; for offsets under 0x200 only the code near the writers was looked at, so it is less certain there.

## Read, meaning not known

| Class | Member | What the reader does |
|---|---|---|
| CB3AIAvoidance, CAIPlanner | `m_48c` (+0x48C), `m_73c` (+0x73C): one value, 20 | GenerateTarget compares it with 50 (krMinAvoidSpeed); below that, racers count for the speed too (aiavoidance.cpp:279, 341) |
| CNetworkHeadset | `m_8120` (+0x8120), `m_8164` (+0x8164) | 0x1BEC90: with m_8164 != -1 and m_8120 != 0 the player goes to m_finishedTalkValue instead of idle. Both are only ever reset |
| CCarFieldsAfter | `m_1434` (+0x1434) | DoDrivingWorldCollision multiplies it by -1 when the car hits a wall in reverse; otherwise only cleared |
| CCamOut | `m_14`, `m_44`, `m_48`, `m_4c` | CopyPose copies them (blendcamera.cpp:160) |
| CCamRig, CB3ClusterRig | `m_80` (+0x80) | FlowSnapCopy copies it (camerarig.cpp:630) |

## Found on the way

- `CRoadNode::m_02` is the index of the corner the node lies in, 0xFF = none (all 281,025 nodes of three tracks agree). So the AI blocks only **outside corners**; the comments at airoad.h:14 and above JustBehind (aibehaviour.cpp) can say so.
- `SCornerEntry::m_09` = 255 - `m_speed` / 20 in all 3,289 corners; nothing reads it. `m_speed` goes up to at least 1823 there, so its name or unit deserves a look.

## Not renames, but wrong

- `CWaveBank::m_5f[]` covers `m_started` (+0x5F), `m_updateStopped` (+0x60) and `m_boosting` (+0x61) of CVehicleSoundSet: split it.
- `SSeg` (trafficmodels.cpp:659) is CTrafficSection; its `m_14` is `numLinks` and `numNodes`. `SCarBody::m_730` is a second view of the wheels' suspension data.
- One object under several types: CFixupHeader = CCollMesh (but `m_count` at +0x28 against `m_rootKind` / `m_rootInner`: one of the two is wrong), SStreamGroupSlot = SGroupFade, CFeViewRecord = CBoostFx = SFeViewBlurRec, SView2DRoot = CGt2dFrame.
- Types: CB3FrontEnd +0x263 is a char, CFixupHeader +0x20 a pointer, CVehicleAudio +0x7C a CSfxVoice*. Raw offsets `[0x30DCB]` (signin.cpp:205, connect.cpp:74, 97) should be the member.

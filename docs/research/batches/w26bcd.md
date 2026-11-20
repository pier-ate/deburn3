# w26b / w26c / w26d (stopped at the usage limit; filed by the coordinator)

The three Sonnet agents stopped at the 5-hour usage limit before writing reports. Per the no-resume rule, the coordinator scored their working-tree edits against HEAD per TU (build/coord/cmp_wip.sh: tuscore --save at HEAD, --cmp with the edits) and kept only the gains.

| TU | function | HEAD -> edits | kept |
|---|---|---|---|
| cg1/math/math_001 | 0x1AFF70 WalkMesh | 328 -> MATCH | yes (w26d: no goto; one walk loop the leaf and walk-all arms `break` to, unsigned short first/n, `n <= 0` guard; see its FUNCTION note) |
| frontend/screens/screens_010 | 0x769F0 C_vt_003ABF74::Activate | 148 -> 100 | yes (w26c, with harness/frontend/screens/screens_010.activate.cpp) |
| frontend/screens/screens_010 | 0x76FD0 ForceCompletion | 119 -> 76 | yes (w26c) |
| frontend/widgets/C_vt_003AB4D0 | 0xE0740 CB3SatNavComponent::Func_E0740 | 173 -> 107 | yes (w26b) |
| ai/ai_005 | 0x16AAC0 CAIPlanner::UpdateSteering | 385 -> 399 | no (worse; reverted with its driver edit) |
| ai/ai_016, frontend/widgets/C_vt_003AB570 | - | no change | no (reverted; behaviour of the ai_016 restructure unchecked) |

0 MATCH lost in the six TUs. Functions not reached: w26b 0xCB5F0, 0x759F0, 0xE6320, 0xDA910, 0xCBE40; w26c 0x8C670, 0xD6320, 0xF9410, 0xC7CF0; w26d 0x173790, 0x16AAC0, 0x156AB0, 0x1CBC0 (re-queue to fresh agents).

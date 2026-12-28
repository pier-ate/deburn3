b6x: names inside the game's big objects, second names, and the rest of the data
(stopped by the coordinator on 2026-12-25 18:39 to save usage; the work was in the real tree and complete up to the last compare)
Real tree, all 545 TUs rebuilt: 4,210 of 4,254 match (with other batches' open edits). Undefined names 879 -> 499, class f 314 -> 76.
Scratch-tree link: 4,204 / 4,257 (i24: 4,205); the one that differs was not looked at.

- tools/membername.py + include/core/inobject.h: `extern T g_x;` of a member of g_game / g_world / .. -> `#define g_x IN_OBJECT(..)`.
- tools/harness.py: the six big objects in their full size in support.lib (OBJECT_STUBS).
- include/app/racetask.h: CB3World has its full size (0x144388).

TABLE SIZES (coordinator's two messages): in the real tree, harness 0 lost
  too short, fixed
    0x3EBC5C g_buttonTextIds       10 -> 15   indices 0-14 occur in g_promptButtons, ends at 0x3EBC98
    0x3EC8F8 g_bankLanguage         9 -> 12   up to g_sfxScaleA 0x3EC928
    0x395710 g_fe395710         [2][2] -> [3][2]  a row per layout mode, as its neighbour 0x395728 (const)
    0x3A4B04 g_comboEventMsg        6 -> 15   event + kind * 3, kind 0-4 (const)
    0x3EC938 g_sfxScaleDefaults     9 stays; its [10] was 0x3EC960 = g_musicCueVolumeSurround, now read by that name
    0x464418 g_feIconTextures      59 -> a place in g_carSlots (+0x400; 143 + 32 entries), see below
  too long, cut
    0x4131C8 g_fe4131C8Data       359 -> 4
    0x407EB0 g_feLayoutPosData     68 -> 7
    0x3FCB60 g_boostFlameParamsB   32 -> 20   (as A)
    0x420BE0 g_idBlock             32 -> 31   its [31] is g_debugVertexMax
  second names of a table's entry (two objects before, so the write never reached the table)
    0x3EB098 g_fe_3EB098 = g_settingsCaptionIds[1];  0x420C18 g_420C18 = g_idBlock[14]
  open, no owner known (nothing in the game's code but start-up code names them)
    the unit vectors behind 0x4131E8 and 0x407EE8: each file's own copy of (0,0) (1,0) (0,0) (0,1), no code reads them
    0x413B40 (-0.5,1.5) (-1.5,0.5) (1,-2.5) (2,-0.5) (-0.5,0) (0.5,0) (0,1); 0x413CC8 (-1,0) (-2,1) (3,0) (2,1) (2,0) (-2,2) (2,0)
    0x3FCBB0 (64,32) (64,32) (7,29) (4,4) (1,21) (6,21)
    0x4A1AF8 g_2dTexelBias = g_2dVSConst + 0x18: two objects in our link (render2d_006.cpp is m46x's at the moment); merge item
  guard: tools/tablesize.py (LONG / INDEX / TAIL), asked by tools/defdata.py before it writes; tests in tools/test_defdata.py;
    rows that were read and are right stand in config/undefdata_hints.csv

- scratch tree: build/agent_b5x/tree; names that cost a match: build/agent_b6x/keep.txt

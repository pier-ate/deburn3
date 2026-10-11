Batch p511_mix report

va | size | status | attempts | note
0x00012AC0 | 0xa05 | NONMATCHING | 4 | CBootTask::Update, full first draft in src/app/boottask.cpp (all paths: link-object steps, pad orbit/zoom, debris spawns, part-list select, UpdateFade, 6 pad bits, rotation loops, quat, per-part loop, model byte cycle, final reset). Compiles and links in the harness. this=ESI agrees; frame 0x144 vs 0x154; game keeps racer/body in EDI (callee Func_12F820 takes this=EDI) and ours uses a stack slot, so the later offsets shift. Tried: no named CBootSub local, Func_12F820 stand-in shape, inline_depth(0) (rejected: stops Value/ClampF/operator inlining).
0x0017C170 | 0xa1c | NONMATCHING | 5 | CEnvSlot::Update, full first draft in src/fx/C_vt_003B122C.cpp (all 9 point kinds, armed-slot branch). Frame 0xb4 = game after: inline_depth(0) + open-coded Length + ENV_AWARD macro + .v row copies. Diff 1054 -> 899 marked lines; ours loads the slot car through a pointer table (harness escape of g_slotCars?) and uses ESI/EDI differently.

TU counts (python tools/progress.py <tu>):
  boottask:       before 18/19 matched, after 18/20 (Update added, NONMATCHING; no regression)
  C_vt_003B122C:  before 13/20 matched, after 13/21 (Update added, NONMATCHING; no regression)

Files changed
  include/app/boottask.h (CBootSub::Slot2 now bool; added CBootSub::Slot4(float))
  src/app/boottask.cpp, src/fx/C_vt_003B122C.cpp
  harness/app/boottask.drv.cpp (Slot2/Slot4 stand-ins, Update call), harness/app/boottask.update.cpp (new: vec4 copies, SpawnDebrisPiece, CPartDyn::Func_12F820, g_race, g_feLoader, g_bootAxisX/Y)
  harness/fx/C_vt_003B122C.drv.cpp (extern g_envSlot, call), harness/fx/C_vt_003B122C.envslot.cpp (new: Max copy, CBoostBar::Add, NewRecord, CSfxPlayer Play*, Func_10DCA0, NormaliseLook, SphereBoxClass stand-ins, globals)

New matching rules / findings
- A big function that calls header inlines out of line (Min/Max/TransformPoint) AND inlines others (CPad::Value, Length, ClampF) cannot use #pragma inline_depth(0): it also stops __forceinline helpers and operator= on CVec4 (they become calls). Workarounds that worked: macros instead of forceinline helpers, `.v` copies instead of CVec4 operator=, open-coded intrinsics for Length. At default depth, boottask's Update already calls Min/Max/QuatRight/Rotation/operators out of line (budget), but TransformPoint (small) is expanded: in 0x17C170 only depth(0) got the call.
- `CMatrix m = *p;` is rep movsd; the game's four-row movaps copy = `m.row[k].v = p->row[k].v`.
- CPad::Value index from the device offset: value[] is at +0x44, so [ecx+0xb0] = Value(27), 0xa0 = 23, 0xac = 26, 0x78 = 13.

Split corrections: none.

Merge items: CBootSub::Slot2 changed from void to bool and Slot4(float) added (include/app/boottask.h); stand-ins updated in harness/app/boottask.drv.cpp. g_bootAxisX/Y (0x3F7F70/0x3F7F80, unit axes) are only declared extern in src/app/boottask.cpp and defined in the harness: a data-definition owner is needed.

Proposed symbols.csv rows
0x003F7F70,g_bootAxisX,data,,low,p511_mix,CVec4 (1 0 0 0) used by CBootTask::Update
0x003F7F80,g_bootAxisY,data,,low,p511_mix,CVec4 (0 1 0 0) used by CBootTask::Update

Context pack gaps
- 0x12AC0's SpawnDebrisPiece (0x12FA40) has no decl in include/ (three local copies); the pack said "no decl".
- The pack listed g_playerCar at 0x73C610 as "no decl" but it is racerPool[0]+0x2440 (also sfxplayer.h's g_playerCar is a different thing).
- CEnvSlot::m_00 is a pointer (target point, kind byte at +0x10) and m_04 a float, declared int in worldenv.h.

i4p (Opus): HUD, game, camera, physics: the drafts i3p only read. STATUS: complete (turn budget reached)
RESULT: 0 new harness MATCH, 3 improved, 1 made worse on purpose (net gain), 0 lost. No behaviour bug found in the drafts compared.

va | size | status (harness old -> new) | attempts | note
0x57040 | - | NONMATCHING 429 -> 304 (link 429 -> 288) | ~1,500 | about 26 rows once stack offsets are masked. Left: the zero in ESI (game EBX, also turns ten flag stores into bl), a copy of `left`
0x12D640 | 0xD40 | NONMATCHING 508 -> 257 (link 508 -> 257) | ~1,300 | 28 rows once stack offsets are masked. Left: frame 0x518 vs 0x558 and the slot order that follows; annotation lists the slot facts
0x12E4D0 | - | NONMATCHING 235 -> 315 (link 228 -> 310) | - | WORSE ON PURPOSE: the wrappers that give 0x12D640 its EBX parameter put `this` in EBX here (game EDI). Sum of the two 743 -> 572
0x12B390 | - | NONMATCHING 349 -> 336 (link 526 -> 508) | ~700 | 11 rows once stack offsets are masked (26 before). Left: frame 0x2a4 vs 0x294, where fx->damage is loaded, `sum` added in place
0x12D310 | - | MATCH kept | 1 | AxisAngleBetween now returns CVec4 by value (was an explicit out pointer)
0x4E450 | - | NONMATCHING 42, unchanged | ~200 | ALIGN_NEED in 0x1C0FE0's stand-in (i3s lead): no change; nor CVec2 / double in MeasureFontAdvance / NextEntry
0x5C380 | - | NONMATCHING 137 (124 at the start of this batch), unchanged | 1,050 | only stack slots differ (4 other rows). By my reading ours has two unused 8-byte holes
0x58F80 | - | NONMATCHING 517, unchanged in src | ~260 | on the climber's own measure 235 -> 224.5 with RacerLapDistance whole in both arms; not applied (see leads)
not attempted: 0x5B670 0x15F5E0 0x131F60 0x57FA0 0x1C59A0 0x5CA10 0x5AC20 and step 3 except 0x4E450. 0x57FA0 and 0x5B670 were only read / diffed.
(form counts are estimates from the climb logs)

HARNESS REPAIRS (step 1)
- cameratuning: g_valueDB is now a native definition (harness/camera/cameratuning.vdbptr.nogl.cpp). Neutral: 40/43 before and after. Kept as the faithful form.
- gameobj: the same change (native definition, no escape) LOSES CB3Game::Init 0x15A60 (0 -> 2). Reverted. I did not test the native definition with the escape kept.
- ptrescape leads (NormaliseLook, Right0/Right1, Orthonormalise, SetupTextBox, CSparkPool::Add, CTrail::AddPoint, RecipExtent): read, NOT tested.
- 0x15BD10: 20 in the harness, 0 in the link: its harness is at fault. Not repaired.

RULES
1. A function returning CVec4 by hidden pointer must be declared that way. Written as `CVec4 *f(CVec4 *out, ..)` with a named scratch local, every
   call takes its own slot; returned by value, the result goes in the slot shared by all the other hidden return values. AxisAngleBetween 0x12D310
   in 0x12D640: the game passes esp+0x20, the slot EdgeAnchor / TransformDirection / ClampToBounds use. The callee keeps its MATCH.
2. 0x12D640 in EBX (h18a's lead) pays only once the body is close: 444 + 315 then, 257 + 315 now. Re-score a rejected convention lead after the body
   improves. `push ebx` in ours and not in the game also shifts every slot by 0x10, so most slot rows were this one cause.
3. An inlined member whose last branch is dead at the caller (LapDistance under a pointToPoint test) is still expanded whole; a trimmed copy gives
   another load order and other registers (0x57040).
4. Two parallel arrays reached as [p] and [p - const] in a loop with its own counter = two pointers stepped together (0x57040).
5. A direct jump table where ours has a byte index table = each case has its own copy of the body, merged later (0x57040 cases 10-12).
6. A block scope lets a struct local share its slot with one of a later inline: box0 with HingeApply's box in 0x12D640 (game 0x160 for both).

LEADS NOT USED
- 0x12D640: posA0 / posA2 / axis2 all sit at esp+0xc0 in the game, HingeApply's boxes at 0x160 and 0x240 (two locals), d1 0x30, d2 0x40, axis 0x60,
  anchorA 0xd0. Each change alone scored worse here; they probably need to land together. Spec: build/agent_i4p/f2.py (needs the old body text as B0).
- 0x12E4D0: nearly all rows are one register rotation (this / s / ka: game EDI / EBX / ESI, ours EBX / ESI / EDI).
- 0x58F80: r and idx live only on the stack in the game (frame 0xE4, ours 0xD4); ours calls the score-list free with other registers.
- 0x12B390: the addition to `sum` and the late load of fx->damage. Spec: build/agent_i4p/d1.py.

LINK (build/relink/i4p on build/ltcgfull_i2, objects physics_002 and hud_012 replaced): 3831 -> 3831, gained 0x66C40 (flow_004), lost 0x3D690
(graphicsmgr). I replaced neither object, and i4v's relink on the same snapshot shows the same two, so I read them as an effect of relinking the
snapshot, not of this batch. No null relink was run to prove it. 0x12F820 and 0x12D310 stay matched in the link.

CHECKS: progress --force --no-map + tuscore for physics_002, physics_003, boottask, crashprops, playercarrumble (they include partfx.h), gameobj,
cameratuning, hud_012: 0 lost. The improvements shown there for 0x131F60, 0x10DD20, 0x123FD0 and 0x11D460 are against older baselines, not mine.
switchcheck, constset, argroles: no row for the changed functions. annbind clean. websubst 16 / 0 bad.
Gate: 1 error, the partfx.h declaration change below (needs --force-gate after review); 0 warnings.
No unsafe form (uninitialised value, dead slot) was added in physics_002 or cameratuning. hud_012: `const UTF16 *unitText;` in StepBarWidget
lost its `= 0` initialiser; it is read only in the kind 2 loop, where both language arms set it just above (warnscan has no row for it).
The unset-local rows warnscan still lists (bonusText; c / s / t / wide) were there before this batch.

MERGE ITEMS
- include/physics/partfx.h (shared header, CHANGED declaration, not only added): AxisAngleBetween returns CVec4 by value. Its only users are
  physics_002.cpp and physics_002.drv.cpp, both updated. The definition would not compile against the old declaration's callers.

FILES CHANGED
src/hud/hud_012.cpp, src/physics/physics_002.cpp, include/physics/partfx.h, harness/physics/physics_002.drv.cpp,
harness/camera/cameratuning.drv.cpp, harness/camera/cameratuning.vdbptr.nogl.cpp (new)

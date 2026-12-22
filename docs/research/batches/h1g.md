h1g (Opus, 2026-12-22): cameratuning / C_vt_003A93D0 / math_001 / render2d_005 / vec4

7 new harness MATCHes, 0 lost; 4 more improved. TU totals: C_vt_003A93D0 12 -> 14/15, cameratuning 34 -> 37/43,
math_001 23 -> 24/27, render2d_005 39 -> 40/51, vec4 16/19 (not touched). Checked with progress.py + tuscore --cmp per TU.

va | size | status (score before -> after) | attempts | note
0x15B320 | 0x21B | MATCH (82 -> 0) | 38 | CamReseed: rule 1
0x15A030 | 0x6B9 | MATCH (80 -> 0) | ~140 + permuter | CCamRig::Resume: rules 4 + 5
0x162D70 | 0x171 | MATCH (64 -> 0) | ~250 | SubjectEye: rules 2 + 3
0x1632E0 | 0x103 | MATCH (107 -> 0) | ~250 | KeyApply: rules 2 + 3, CONV_STACK removed (1 -> 0)
0x163440 | 0x58 | MATCH (18 -> 0) | ~420 | BlendKeys (not assigned; inlined in the two above): rule 2
0x1B1F90 | 0x296 | MATCH (99 -> 0) | ~270 | SphereBoxClass: rule 2 (tryfn's own count started at 108)
0x1C2210 | 0x1BF | MATCH (53 -> 0) | ~110 | Draw2DTextOutlineA: rule 6. DEPENDS ON MERGE ITEM 1 (see there)
0x15F0A0 | 0x1C4 | NONMATCHING (63 -> 16) | ~160 + permuter 330 s | V02: rule 7; left: spill order of `car`
0x15F270 | 0x2D7 | NONMATCHING (137 -> 35) | ~90 + permuter 600 s | Update: rule 7; left: SnapToGroundShort's return slot, eye.y + h order (permuter 34: row[3].y stored after `rad`, not applied)
0x1C23E0 | - | NONMATCHING (190 -> 68) | ~90 | DrawFeCaptionText (not assigned): rule 6; left: the prologue products only
0x1C2D90 | - | NONMATCHING (92 -> 69) | ~110 | Draw2DTextBoxShadowA: font read through ctx->params; left: lastLine kept in AX
0x1B24A0 | 0x248 | NONMATCHING (82 -> 82) | ~155 | nothing moved; list in the annotation
0x1634A0 | - | NONMATCHING (60 -> 60) | 30 + permuter 600 s | RoadWalk; permuter 59 only with junk pointer copies, not applied
0x162A90, 0x1C3DB0, 0x1C35B0 | - | not attempted | 0 | out of budget (sources of the last two read only)
0x11D90, 0x11900 | - | not attempted | 0 | bodies are in shared include/core/matrix.h; 34 / 37 unchanged

DONE as asked by the coordinator (h1k merge item 1): 0x15B170 is now the free function
`extern inline __declspec(noinline) void *FlowSnapCopy(void *dst, const CFlowSnapshot *src)` (returns dst), its annotation
names it, HarnessEntryApply calls it, and CFlowSnapshot::Apply is gone from include/race/flowrecord.h. 0x15B170 stays 0,
nothing else in the TU moved, and race_001 rebuilt (--force) at 37/41.

New rules
1. Vector maths drafted with __m128 locals or splat macros: rewrite it with the CVec4 operators (Vec4Add / Vec4Sub /
   operator*(float)). Each splat becomes its own inlined `float t = s` with its own lea of one shared slot (0x15B320
   82 -> 29); then reassign one variable instead of one long expression (`step = change * omega; step = Vec4Add(vel, step)
   * dt;` 29 -> 0).
2. VC 7.1 does not copy-propagate through elements of a small local array. `CVec4 v[2]; v[0].v = a; v[1].v = b;` keeps the
   register copies and XMM numbers that named locals lose: 0x163440 18 -> 0; 0x1B1F90 108 -> 15 (duplicate factor copies
   lo[0] = lo[1], hi[0] = hi[1]). Not general: v[] made 0x15F270 worse (35 -> 93).
3. The game reloads the second level of a pointer chain but not the first: read the whole chain from its root in each
   inlined call (pass h->m_tbl to both helpers). A `tbl` local merges both loads. 0x162D70 38 -> 0, 0x1632E0 68 -> 1.
4. A length computed twice without merging the squares = `Vec4Sub(a, b).Length()` written out each time, not a named
   difference vector. 0x15A030 80 -> 6.
5. A last reload-order tie at a join can depend only on how many named locals the function has. 0x15A030: any three of six
   independent local removals gave 0, any two left 6. Found by the permuter, then isolated with a full product.
6. CONV_STACK(param) in a REAL callee body linked into the harness costs its callers: it takes the parameter's address,
   and the callers' temporaries then behave as escaped. Look at the callee when a twin of a MATCH will not match with the
   same source: 0x1C2210 is 0x1C5330 row for row, but its callee 0x1C7710 had three pins and 0x1C7430 has none. Without
   pins: 53 -> 25 on the old source, 0 with the twin's form; 0x1C23E0 190 -> 88 with the offsets written out.
   CONV_STACK_ASM is no cure (0x1C2210 stays 85 in the twin's form with it).
7. A vector whose game slot is exactly row 3 of a later matrix IS that matrix's row: `CMatrix pose; pose.row[3] = ...`.
   0x15F0A0 63 -> 30 (with car / live read before the first store, and no block scopes). With the rest of the V02 levers
   0x15F270 went 137 -> 35.
Tool note: tryfn loses the target when a helper sits between the annotation and a function, unless a one-line
prototype follows the annotation (free functions only; a member cannot be redeclared that way).

Merge items
1. src/cg1/render2d/render2d_006.cpp, Draw2DTexturedStrip 0x1C7710: delete CONV_STACK(origin), CONV_STACK(count),
   CONV_STACK(uvs). Tested on a scratch copy: 0x1C7710 stays 0 and render2d_006 has 0 changed functions (29/35).
   UNTIL THIS LANDS 0x1C2210's MATCH (and 0x1C23E0's 68) hold only in the harness: render2d_005.r2d6.cpp switches
   CONV_STACK off for its whole copy of render2d_006, so the harness differs from src/ there, and a whole-program link
   still has the pins. After the edit, remove the #undef / #define from that file and re-run render2d_005.
2. After item 1, re-score every TU with a *.r2d6.cpp extra (frontend/render, frontend/widgets, hud, render, world,
   vehicle, game). Many of them draw through 0x1C7710 with vector temporaries. Not measured; scores can move either way.
   The other CONV_STACK pins in render2d_006 (e.g. lines 34, 202, 1208, 1327, 1435) deserve the same test.
3. src/race/race_001.cpp BlendKeysInline (0x166C90) and other BlendKeys copies: try the CVec4 v[2] / CKeyPair form (rules 2, 3).
4. C_vt_003A93D0.h still declares Solve's old parameter order (unused overload).

Behaviour bugs: none found. Split corrections: none. symbols.csv: no new rows.

Files changed
src/camera/C_vt_003A93D0.cpp, src/camera/cameratuning.cpp, src/cg1/math/math_001.cpp, src/cg1/render2d/render2d_005.cpp,
include/camera/cameratuning.h (CKeyPair added), include/race/flowrecord.h (Apply declaration removed, as asked),
harness/camera/C_vt_003A93D0.drv.cpp, harness/cg1/render2d/render2d_005.r2d6.cpp

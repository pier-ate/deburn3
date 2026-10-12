esc52_frame16 report (2026-10-12)

MEMBERS
100 NONMATCHING functions whose `sub esp` differs from the game's by exactly 0x10/0x20 with the same frame kind
(alignaudit SIZE class over every src TU): build/agent_esc52_frame16/members.txt (diff = game - ours).
  ours bigger: 44 by 0x10, 8 by 0x20; ours smaller: 39 by 0x10, 9 by 0x20.
Per-function 16-byte block map (S = xmm-only block, A = address taken, F = scalar): classes.txt (classify.py).
None in src/vehicle/playercarrumble.cpp.

RULE FOUND (lab-proven; ltcg-matching.md "esc52_frame16", one RULES.md line)
1. For `CVec4 v; v = f();` with f returning through a hidden slot, VC7.1 passes the address of a dead CVec4
   local (v itself or a later-assigned one) as the return slot and then self-copies: no extra slot. This is the
   game's shape in 0x184AD0 (both VelocityAt returns in vel2's slot) and 0x1270D0 (both Transform* returns in d's).
   Lab research/esc52_frame16/retslot.cpp S1-S12: assign / init / .v / __m128 / POD all 3 slots.
2. The sharing is lost when the local's address reaches code LTCG can't see: CONV_STACK(ptrParam) in a callee
   (taking the address of the pointer parameter), CONV_STACK_ASM, or an opaque call down the chain. Then each
   return slot gets its own 16 bytes -> our frame +0x10 (+0x20). retslot3.cpp: L8 (pins) 0x40, L5 (pins+opaque)
   0x40, L10 (same stand-in with `T *volatile p` params) 0x20; pinned and volatile stand-ins compile to identical
   code (linker folded them) and volatile is not mangled.
3. Fix for stand-ins: declare pointer params `T *volatile p` in the stand-in definition instead of CONV_STACK(p).
4. Survey with CONV_STACK force-defined as a no-op (/FI build/agent_esc52_frame16/convnop.h, nopsurvey.sh):
   11 of the 100 frames become equal: 0x16AAC0 0x8A340 0x8C670 0xCA3A0 0xE6320 0x5A010 0x58AD0 0x183EF0 0x184AD0
   0x186C20 0x1270D0. The other 89 are not this cause.
Ruled out for the 0x1270D0/0x184AD0 shape: declaration order, late declaration, const& binding of the return,
`CVec4 d = f().v`, reusing d as the first temporary, `.v` assignment, block-scoped first part (v1270d0*.txt).
Not solved: when the pin is in a REAL src body (corona.cpp FxSub188600/FxSpawnImpact/FxGlassSpray183140/
SpawnSparksAlongLine), `volatile` params change the body (reload per use: FxSub188600 6 -> 62 diff lines, FxImpact
car EAX->ESI copy became ESI direct); reverted. Needs a stack pin that neither escapes nor reloads.

CLASSIFICATION (ours bigger = 52, ours smaller = 48)
- CONV_STACK escape (this rule): the 11 above (10 ours-bigger + 0x8C670).
- Return-slot sharing shape known but blocked by real-body pins: 0x184AD0, 0x183EF0, 0x186C20 (corona chain).
- Spill / register pressure (game spills a CVec4 we keep in XMM, or the reverse; S-block on one side only):
  0x16A4E0 (tp spilled at [esp+0x20]), 0x1019B0, 0x12AC0 (12 vs 1 S-blocks), 0x156D50, 0x1AF280, 0x170B30,
  0x163A90 (spilled 0.5 splat), 0x13DCA0, 0x16C4B0, 0x182CB0, 0x15F270.
- Scope packing of address-taken locals (esc47) / inline-helper reference params (esc51): 0x1C1250, 0xB7E60,
  0xF9410, 0x55400, 0xCF820, 0x5DD40, 0x181130, 0x1B1780, 0x1B26F0 (already listed there).
- Out-of-line vs inlined helper / convention-first: 0x15D340, 0x176150 (MinF out of line), 0x16AAC0, 0x15C130,
  0xE2D80, 0x1A9C50 (inlined CreateVertexBuffer2), 0x157CE0 (first draft, 18 stores).
- Rest: not examined individually (see members.txt / classes.txt).

FUNCTIONS
va | size | status | attempts | note
0x1270D0 | 0xB0 | NONMATCHING (frame = game 0x3C) | ~16 | SpawnDebrisPiece stand-in unpinned; left: T1 shared with pos (game d), *a load order, damage pushed (game EAX)
0x184AD0 | -    | NONMATCHING | 5 | frame fixed only with real-body pins removed (reverted, cost FxSub188600)
0x58AD0  | -    | NONMATCHING (frame = game 0x68) | 1 | SetText stand-in volatile params; body diffs remain (register homes)
0x8A340  | -    | NONMATCHING (frame = game 0xA4) | 1 | SetPromptText stand-in volatile params; other diffs remain
No new MATCH.

TU COUNTS (before -> after; per-function statuses compared with build/agent_esc52_frame16/cmp.py, none lost)
physics/physics_001 2/3 -> 2/3; physics/corona 13/54 -> 13/54 (edits reverted); hud/hud_013 2/4 -> 2/4;
frontend/screens/C_vt_003ABF04 14/21 -> 14/21. Whole tree 2595 matched before and after.
All 61 other member TUs were rebuilt with progress.py --force after the survey (their harness dlls had been
overwritten by the no-op build); no status changed.

FILES CHANGED
- harness/physics/physics_001.drv.cpp (SpawnDebrisPiece stand-in: pos/dir not pinned, copied after the opaque call)
- harness/hud/hud_013.drv.cpp (CHudSprite::SetText: volatile pointer params)
- harness/frontend/screens/C_vt_003ABF04.drv.cpp (CHudSprite::SetPromptText: volatile pointer params)
- src/physics/physics_001.cpp (0x1270D0 note only)
- src/physics/corona.cpp (edited and reverted: identical to before)
- docs/research/ltcg-matching.md (section esc52_frame16), docs/RULES.md (one line)
- research/esc52_frame16/retslot.cpp, retslot2.cpp, retslot3.cpp (labs)

MERGE ITEMS / FURTHER CANDIDATES (for a cheap batch agent)
- Apply rule 3 to the stand-ins behind 0xCA3A0 (C_vt_003AB4C0 harness, 9 pins), 0xE6320 (C_vt_003AB500 harness,
  25 pins), 0x8C670 (screens_030), 0x16AAC0 (ai_005, convention problem first), 0x5A010 (awards: the pin is in src).
  Recipe: find the callee that receives &local CVec2/CVec4 and pins it; switch to `T *volatile p`; run
  `python tools/alignaudit.py src/<tu>.cpp --all` after progress.
- Sweep: every stand-in `CONV_STACK(p)` where p is a pointer/reference to caller data is suspect; references
  (CONV_STACK_ASM on `const CVec4 &`) can't be volatile: change the stand-in param to a pointer only if the
  header allows, otherwise leave.
- Tool idea: alignaudit could print the delta and flag callees with pinned pointer params.

SYMBOLS: none new.

esc70_culprits report

Summary: the most-blamed culprits are mostly suspects. Their blamed neighbours' first differing instruction is
rarely at the culprit's call site. A shared root cause was found and fixed for 5 neighbours. A standalone extern
global that is really a field of an address-taken object is not aliasable under LTCG: its loads float above
pointer stores and stay in registers across calls, while the game orders and reloads them. Fixed by going through
the object, in 4 TUs plus one header member. In the final link, 3 matched neighbours went differs -> masked-equal
and 2 moved their first diff much later. No harness MATCH was lost (whole tree 2615 = before). None of the 7
culprits themselves was matched. About 120 tool calls.

Re-ranked blame table (finallink_esc70, finalclass B rows' nm= suspects; build/agent_esc70/rank.py)
culprit   blamed  note
0xD4700   17      first diffs of its neighbours: mostly elsewhere (0x73AE0 `mov ecx,[ebp+8]`, 0x709E0 store order ...)
0x1C6850  14      several are the g_feTextureId order (0xC3CA0, 0xC6690, 0xB9C30: FIXED below), not Alloc itself
0xCCC90   13      entry ECX as in the game; neighbours differ elsewhere (0x8A940/0x8AA40: 0xECB60 takes &m_18 in ECX)
0xCBE40   12      0xA5D80 (FIXED below: Free-reload), 0x99130, 0xA5500 own bodies
0x15F10   10      not attempted (needs a stand-in pass)
0xB9620   10      not attempted (body)
0xC9240   10      not attempted (scheduler store order, p582)
0x1AE340   9      (not in the task list)

va | size | status | attempts | note
0xCCC90 Func_CCC90 | 0x260 | NONMATCHING (unchanged) | 0 edits | Cause analysed: the game's zero register is EDI (no byte form), so every byte use (m_active store, 0x60 and 0x550CBA tests) is immediate/`mov al;test al,al` and the zero dies before the tail; ours chooses EBX, its byte uses keep it live into the tail, so hi needs EBP (the link's `push ecx/push ebp` frame). The harness also pushes c for D4700 (the game passes c in EDX: the D4700 stand-in convention). Not fixed.
0xCBE40 SetPromptTexts | - | NONMATCHING (unchanged) | 0 | Annotation notes `mov al,1` return (decl void); not attempted.
0xB9620, 0xC9240, 0x15F10, 0x1C6850, 0xD4700 | - | not attempted | 0 | budget went to the shared cause below.
0xA5D80 ShowLoadFailedPrompt | 0xE4 | MATCH (harness, kept); link differs -> masked-equal | 1 | g_fe_5549xx block -> g_widgetMgr.m_w4A30.ReleaseInline()
0xA59A0 ShowTermsText | - | MATCH (kept); link first diff #0 -> #51 | 1 | same block, same fix
0xC6690 C_vt_003AB530::Show | 0x8C | MATCH (kept); link differs -> masked-equal | 1 | g_feTexDict.m_textureId
0xC3CA0 C_vt_003AB518::NextSprite | 0x5A | MATCH (kept); link differs -> masked-equal | 1 | g_feTexDict.m_textureId
0xB9C30 C_vt_003AB4F0::Start | - | MATCH (kept); link first diff #4 -> #17 | 1 | g_feTexDict.m_textureId; left: 0x464658 / 0x557990 load order
0xBA100 C_vt_003AB4F0::Update | - | NONMATCHING (unchanged) | 1 | member did not change the harness; annotation lead added

Final link: finallink_esc70 -> finallink_esc70b, per function (build/agent_esc68/fdcmp.py): 7 better, 3 worse.
Better: 0xA5D80, 0xC3CA0, 0xC6690 (differs -> masked-equal); 0x1594E0, 0x15CDF0, 0x16D200, 0x1B0F00 (from another
agent's concurrent edits). Worse: 0x3A740, 0x15BC50, 0x172E80, all in TUs that p588_lit was editing during the run
(render/cg1 math/ai/entitymgr). No file I touched reaches them.

RULE (esc70, docs/RULES.md + docs/research/final-link.md "esc70")
A standalone `extern` global that is really a field of an address-taken game object is not aliasable under LTCG:
its loads move above stores through pointers and stay in registers across calls. The game's field (g_widgetMgr
widgets: `this` passed to calls and linked into g_feWidgets; g_feTexDict 0x557A20: the `this` of Alloc/Free) is
reloaded after calls and kept in order after pointer stores. The harness can't see it, so harness MATCHes differ
in the final link. Fix: access the field through the object. Evidence: 0xA5D80 (reload of [0x554968] after Free), 0xC6690 (load after
the m_active/m_0B stores), 0xC3CA0 (load before the counter store), in the sublink and in finallink_esc70b.

Tooling: build/agent_esc70/sl.py (esc69's sublink, VA->symbol from finallink src_va.csv; `init` snapshots
build/finallink/obj, `cc <src> <objname> --va ... --show ...` ~15 s/try); build/agent_esc70/inobj.py [lo hi] lists
standalone globals inside an object's address range with use counts; build/agent_esc70/rank.py ranks nm= suspects.

TU counts (progress.py, per function; build/agent_esc70/cmp.py before vs after)
TU                  before  after
C_vt_003AC0C0        9/13    9/13
C_vt_003AB4F0        2/8     2/8
C_vt_003AB518        4/9     4/9
C_vt_003AB530        2/5     2/5
C_vt_003AB5A0        4/9     4/9
C_vt_003AB490        5/13    5/13
C_vt_003AB5D0        6/12    6/12
gameobj             44/53   44/53
render2d_006        15/35   15/35
Whole tree (incremental full run; every TU including feheap.h rebuilt by the header hash): LOST 0, GAINED 0,
2615 matched. 9 TUs failed on transient LNK1104/LNK1141/C1083 races with the concurrent agent and were rebuilt
alone with --force (all back to their counts).

Split corrections: none.
Proposed config/symbols.csv rows: none (no new addresses).

Merge items (batch work, the rule applied across the codebase)
- g_feTextureId (0x557A34, 116 uses in 57 files, ~25 harness definitions `int g_feTextureId;`): convert to
  g_feTexDict.m_textureId, remove the extern from fecommon.h and the harness definitions. Measure the callers in
  a sublink/final link; the harness stays the same.
- g_feHeapLayers (0x557A4C) = g_feTexDict.m_layers (106 uses): same conversion.
- g_fe_554968/55496A/554990/554994 (= g_widgetMgr.m_w4A30 +8/+0xA/+0x30/+0x34; about 165 uses in 11 online
  files): use the widget's fields / ReleaseInline(). Also g_fe_55490A, 554948-55495C (m_w49D0/m_w4A10 fields),
  g_fe_553F44, g_fe_555994-5559A4, g_fe_550E8C, g_feLobby* (0x5560xx: inside m_w5E20/m_w60C0?), see
  `python build/agent_esc70/inobj.py`.
- Check whether 0x557A5C.. (g_feScreenTimer, g_feScreenPhase, g_fe_557A68, g_feCurrentScreen) are members of the
  same object as g_feTexDict (sublink test on one caller) before converting: hundreds of uses.
- 0xCCC90: next step: make the 0x60/m_active/overlay tests non-byte-compare forms so the zero web is dword-only
  (EDI); and fix the D4700 stand-in in harness/frontend/widgets/C_vt_003AB5A0 to take c in EDX.

Files changed:
include/frontend/feheap.h
src/frontend/online/C_vt_003AC0C0.cpp
src/frontend/widgets/C_vt_003AB530.cpp
src/frontend/widgets/C_vt_003AB518.cpp
src/frontend/widgets/C_vt_003AB4F0.cpp
docs/research/final-link.md
docs/RULES.md

tools1104b report (2026-11-04)
==============================

Table (task 3 functions)
va        | size | status | attempts | note
0x3B430   |  -   | MATCH  | 10 builds (2 tryfn rounds) | skids.cpp: cleaned; kept `lastIdx = j` index copy (without: 1 regalloc)
0x12E450  |  -   | MATCH  | 8 builds | physics_002.cpp: cleaned; kept 0.25-term local (without: 4) and two early returns (`||`: 12)
0xC32A0   |  -   | MATCH  | 3 builds (variants.py from build/) | C_vt_003AB4B8.cpp: cleaned; kept texture-id local before Alloc (renamed tmp0 -> texture)
0xB3E70   |  -   | MATCH  | 5 builds | C_vt_003ABE34.cpp: BEHAVIOUR FIX size -1 -> 32.0f; cleaned; NONMATCHING dropped from annotation, old prose condensed

progress.py --no-map per TU after the edits (one at a time): render/skids 9/10, widgets/C_vt_003AB4B8 4/6,
online/C_vt_003ABE34 13/14, physics/physics_002 36/58 -- same counts and MATCH lists as before (diffed)
(build/agent_tools1104b/progress_before.txt). Tree total 3328 unchanged. C_vt_003ABE34's run reported 8 DATA?
MATCHes tree-wide instead of 9: the -1.0 pool read was very likely the datacheck finding that went away.

1. variants.py scratch files
----------------------------
Who writes `_variant_` files: only tools/variants.py (tools/tryfn.py --variants and tools/permuter.py already use
build/variants/tryfn_<pid>/ and build/permuter/<tu>__<va>/w<N>/; neither writes src/). No src file uses a relative
#include and harness.py puts include/ and harness/ on the path, and link_flags/outdir do not depend on the case's
directory, so a TU copy under build/ compiles identically (proved: the 0xC32A0 variants.py run above, 3/3 MATCH from
build/variants/frontend__widgets__C_vt_003AB4B8/run_46408/<n>/C_vt_003AB4B8.cpp; its run dir and build/harness
dirs were removed afterwards).
- tools/variants.py: copies go to build/variants/<tu__>/run_<pid>/<n>/<basename>.cpp; per-variant try/finally
  remove, plus cleanup() of the run dir and its build/harness/build__variants__... dirs registered by atexit,
  SIGINT/SIGBREAK/SIGTERM handlers and a top-level finally. At startup it deletes stale src/**/_variant_<pid>_*.cpp
  whose pid no longer runs. Same CLI, same output lines, same .out files.
- tools/scratchfiles.py (new): is_variant_scratch, variant_pid, pid_alive (Windows OpenProcess +
  GetExitCodeProcess, ERROR_ACCESS_DENIED = alive; POSIX kill 0), stale_variants, remove_stale_variants; CLI
  `python tools/scratchfiles.py [--remove]`. Currently no stale files in src/.
- tools/gate.py: check() drops `_variant_*` paths from git status before every check (an info line asks to delete
  them); all_src() skips them.
- tools/stagebatch.py: changed_paths() never returns a `_variant_*` path (so landbatch/integrate never stage one).
- tools/ltcgfull.py: its src glob had NO filter (a stale variant would duplicate every definition in the full link);
  now skips `_variant_*`.
- tools/progress.py: already filtered; comment updated (the test pins the filter).
Running permuter: unaffected. permuter.py/permuter_core never import variants.py, scratchfiles.py or gate.py and
never write `_variant_` files; I did not edit permuter.py, permuter_core/, harness.py or tryfn.py. progress.py's
change is a comment only. A permuter process that is already running keeps its loaded modules; new code paths
only matter to processes started after this.

2. Promoted esc419 scripts
--------------------------
- tools/tsweep.py (from build/agent_esc419/tsweep.py, rewritten): compiles the TU once (the threshold is a link
  setting), links once per -inlT (default 56,57,58,60,64, fcsw 20, the driver's other HARNESS-LINK flags kept) plus
  the driver's own `drv` baseline, in build/tsweep/<tu>/ (removed unless --keep, so build/harness/ that the audits
  read is untouched), --jobs parallel links, scores every function with harness.compare/score. Prints per setting:
  matched count, LOST/gained MATCHes vs drv, better/worse NONMATCHING scores, then a table of the functions whose
  score changes. Verified: `python tools/tsweep.py render/skids --t 56,60` -> 9/10 at drv/56/60 (= progress).
  The old script drove tryfn once per T (a full rebuild per T, va list by hand).
- tools/inlcmp.py (from build/agent_esc419/inlcmp.py): argparse (filter, --out default build/reports/inlcmp.tsv,
  --threshold-only), functions short()/extra_calls()/driver_inlt()/scan(); new column drv_inlT (the driver's
  -inlT; esc419 noted rows of TUs without one are not threshold cases). Verified on `physics`: 7 rows, corona rows
  drv_inlT 60, physics_002 56.
- research/esc27/harnessn.py replaced (Write) with hn2.py's re-calibrated probe (bisection, quoted
  /d2:"-inlT<n> -inlfcsw20", probe-alone reference); its probe driver moved from build/agent_esc419/probe_drv.cpp
  to research/esc27/probe_drv.cpp (new, tracked), outputs to build/agent_esc27/. esc419 confirmed hn2 supersedes it
  (the old one swept a fixed list with an unquoted /d2: and no fcsw). Re-run of `probe`: flip=19, the same as
  esc419's hn2_probe.log (took ~20 min under the permuter's load: builds are slow right now).
- CLAUDE.md Commands: lines for tsweep.py, inlcmp.py, scratchfiles.py.
- docs/research/ltcg-matching.md "esc419": the build/agent_esc419 paths now cite tools/tsweep.py, tools/inlcmp.py,
  research/esc27/harnessn.py. (The file was being edited concurrently by another agent; my edits applied cleanly to
  the esc419 section only.)

Tests (plain python, all pass):
- tools/test_scratchfiles.py: 14 tests (names, pid parse, pid_alive self/parent/dead/invalid, stale removal only for
  dead pids in a temp tree, variant_path under build/, harness_outdir name, cleanup() removes registered dirs,
  variants.py never writes src/, gate.all_src skips variants but still flags a real file, progress.py and
  ltcgfull.py src globs filter `_variant_`, stagebatch.changed_paths filters).
- tools/test_tsweep.py: 7 tests (link_extra drv/threshold/env-isolation, summarise LOST/gained/worse/link failed,
  table rows, find_tu by path and by va, driver first in cases).
- tools/test_inlcmp.py: 10 tests (short() forms, extra_calls surplus/no-surplus/count/hex, driver_inlt).
- tools/test_gate.py: still 29/29 OK.

3. Tidy of the permuter_tier2_1104 matches
------------------------------------------
Method: tools/tryfn.py --variants (each variant built in its own TU copy, MATCH/score per variant), one artefact per
variant, then the combined clean form; the applied text was re-checked (tryfn 0xB3E70 single run; the other three
applied forms were built verbatim as variants: skids combo_rename_atuse, physics nobraces, C32A0 texture_noscope).

BEHAVIOUR BUG found and fixed: 0xB3E70 - the permuter's match changed `g_feTextBoxParams.size = 32.0f` to `= -1`
(-1.0f). The game stores 32.0 (movss from .rdata 0x3B17C8 = 32.0 at 0xB3F9E, to [0x571DA8] at 0xB3FC1). The harness
masks the pool address, so the MATCH hid it; `= 32.0f` matches too. tools/constdiff.py 6ac3ac13 --changed-only
flags exactly this function (FLOAT old-only [32.0]); the other three keep their constants.

0x3B430 CSkid::AddPoint (render/skids.cpp). Round 1 (one artefact each vs the cosmetic base): cosmetic base
(braces, `prev = prev`, dead `tmp2 = pts`) MATCH; `j = numPoints - 1` (no chained store) MATCH; no tmp4 copy:
score 1 (1 regalloc) -> KEPT as `unsigned long lastIdx = j;` with a `// matching:` comment; `int k = numPoints - 2`
MATCH; `pts = points` (no tmp2) MATCH; no outer scope MATCH. Round 2: combined, renamed tmp4 -> lastIdx, all locals
declared at use (j, pts, d, p) MATCH -> applied.
0x12E450 CPartDyn::Func_12E450 (physics/physics_002.cpp): cosmetic (m_150[1], model self-ops, nested braces)
MATCH; with the model ops MATCH; one definition `float quarter = anchors[1].b.z * 0.25f` (no tmp0 = 0.25f two-step)
MATCH; `Func_129770() || m_150[1] >= -0.5f`: 12 -> two early returns KEPT (comment); quarter written inline: 4 ->
local KEPT (comment); no braces MATCH -> applied.
0xC32A0 C_vt_003AB4B8::MakeBackdrop: tmp0 without scope MATCH, renamed `texture` MATCH (with and without scope) ->
applied `int texture = g_feTexDict.m_textureId;` before Alloc, comment (the inline form was the pre-permuter 12).
0xB3E70 COnlineScreen3ABE34::Func_B3E70: size fix only MATCH; full clean (braces, `Raw<void *>` spacing, the
[ebp-0x54] comment restored, `(&w)->Release()` -> `w.Release()`, `layer + 1`) MATCH; + no `panel += 0` MATCH;
+ `a = -1; b = -1;` MATCH -> applied all. The annotation still said NONMATCHING (the apply did not drop it because
the symbol comes before NONMATCHING); dropped, 18 lines of old NONMATCHING history condensed to 5.

Rules / docs: docs/RULES.md one line (tools1104b: permuter matches can change a float constant; run constdiff on
every permuter landing), docs/research/permuter.md tidy1104 section extended with this round.

Proposals (not done)
- permuter.py --apply should compare float/int literal multisets of the function before and after (the constdiff
  logic) and refuse or warn on a change. Not done now: a permuter run is live and Windows spawn re-imports
  permuter.py in new workers.
- permuter.py --apply should also drop `NONMATCHING` when the annotation carries a symbol before it
  (`// FUNCTION: 0x... ?Sym@@ NONMATCHING`): 0xB3E70 kept it.
- build/harness/ has ~25 leftover build__variants__tryfn_<pid>__* dirs from killed tryfn runs (tryfn cleans in a
  finally; a kill skips it). Harmless (build/), could be swept by scratchfiles.py later.

Files changed
- tools/variants.py, tools/gate.py, tools/stagebatch.py, tools/ltcgfull.py, tools/progress.py (comment)
- new: tools/scratchfiles.py, tools/tsweep.py, tools/inlcmp.py, tools/test_scratchfiles.py, tools/test_tsweep.py,
  tools/test_inlcmp.py, research/esc27/probe_drv.cpp
- research/esc27/harnessn.py (replaced)
- CLAUDE.md (3 Commands lines), docs/RULES.md (1 line), docs/research/ltcg-matching.md (esc419 paths),
  docs/research/permuter.md (tidy1104 addendum)
- src/render/skids.cpp, src/physics/physics_002.cpp, src/frontend/widgets/C_vt_003AB4B8.cpp,
  src/frontend/online/C_vt_003ABE34.cpp
No config/symbols.csv rows. No split corrections. No merge items.

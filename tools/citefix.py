"""ONE-OFF (2026-12-28): point the citations of the removed reports at the pages that hold the same facts now.
usage: python tools/citefix.py            writes; every old text must stand in its file exactly once, or nothing is written"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALIAS = 'docs/RULES.md "Aliasing and escape"'
ALIGN = 'docs/RULES.md "Alignment frames"'
FLOW = "docs/DECOMP_WORKFLOW.md"
CORE = 'ltcg-matching.md "Core maths types"'
TAG = "git tag `decomp-archive`"
R = "docs/research/"
FIX = [
    ("harness/cg1/fs/hddfile.drv.cpp", "(see wave2-cg1-b.md)", f"({FLOW}, stand-in recipe 8)"),
    ("harness/common/pin.h", " Verified in research/phase4/pin_convention.cpp.", ""),
    ("harness/common/pin.h", "across the call (wave1-net.md).", "across the call."),
    ("harness/core/verify_maths.cpp", "// research/phase1/harness/flags/ and case08, rebuilt",
     "// docs/research/flags-investigation.md, rebuilt"),
    ("harness/frontend/fe_standins.h", "(wave1-world-modes-fe.md rule 6)", f"({ALIAS})"),
    ("harness/frontend/online/online_globals.h", "(wave1-world-modes-fe.md rule 6)", f"({ALIAS})"),
    ("harness/frontend/screens/screen_standins.h", "(wave1-world-modes-fe.md rule 6)", f"({ALIAS})"),
    ("harness/frontend/screens/movieupdate.drv.cpp", " yet (see docs/research/pilot-frontend.md).", " yet."),
    ("harness/frontend/widgets/widget_standins.h", "w3a_standins.h and w3b_standins.h\n// (docs/research/consolidation-3.md).",
     "w3a_standins.h and w3b_standins.h."),
    ("harness/frontend/widgets/widget_standins.h", "(see wave3-frontend-2.md)", f"({ALIGN})"),
    ("harness/game/gameobj.drv.cpp", "(docs/research/wave3-frontend-2.md rule 4)", f"({ALIGN})"),
    ("harness/game/gameobj.standins.cpp", "(docs/research/wave4-frontend-online.md)", f"({ALIGN})"),
    ("harness/gamemodes/gamemode.drv.cpp", "here; see docs/research/wave4-gameplay.md.)", "here.)"),
    ("harness/track/gamedata.standins.cpp", "(see wave2-game-assets.md)", f"({ALIAS})"),
    ("harness/track/tournament.standins.cpp", "see wave2-game-assets.md, the loadqueue finding", ALIAS),
    ("harness/track/vec2multiply.drv.cpp", "(pilot-core.md)", '(ltcg-matching.md "Header inline functions")'),
    ("harness/track/vec2subtract.drv.cpp", "(pilot-core.md)", '(ltcg-matching.md "Header inline functions")'),
    ("include/core/defs.h", "(docs/research/pilot-core.md)", '(ltcg-matching.md "Header inline functions")'),
    ("include/core/vec4.h", "(docs/research/pilot-core.md)", f"({CORE})"),
    ("include/net/dirtysock_min.h", "// Names follow DirtySock's public API where the evidence supports them; see\n"
     "// docs/research/wave1-net.md for the evidence and the confidence of each name.",
     "// Names follow DirtySock's public API where the evidence supports them: VoipControl's selectors ('port', 'spkr', 'time')\n"
     "// and the (ref, ..) arguments; -1 = a new id in VoipConnect. VoipMicrophone and VoipSpeaker may be the other way round."),
    ("docs/DECOMP_WORKFLOW.md", "is (`research/phase4/xtu_inline/`)", "is"),
    ("docs/DECOMP_WORKFLOW.md", "functions; wave2-game-assets.md)", "functions)"),
    ("docs/DECOMP_WORKFLOW.md", "(wave2-cg1-b.md: savedevice went from 4 to 8 matches)", "(savedevice went from 4 to 8 matches)"),
    ("docs/PLAN.md", None, None),
    (R + "bss-order.md", "Sources, scripts and the reference implementation are in `research/phase1/bsshash/`. Builds go to\n`build/agent_bsshash/`.",
     f"The reference implementation is `tools/bsspredict.py`; the experiments are in the {TAG}, `research/phase1/bsshash/`."),
    (R + "bss-order.md", "Use `research/phase1/bsshash/predict.py`:", "Use `tools/bsspredict.py`:"),
    (R + "bss-order.md", "`python predict.py a b c` or `python predict.py --dyn", "`python tools/bsspredict.py a b c` or `python tools/bsspredict.py --dyn"),
    (R + "header-constants.md", "research/phase1/bsshash/predict.py `bucket`", "tools/bsspredict.py `bucket`"),
    (R + "ltcg-conventions.md", "- Experiments: `research/phase4/conventions/eNN_*.cpp`, run with `research/phase4/conventions/run.py`.\n"
     "- Probe tool: `research/phase4/convprobe.py` (see [convprobe](#convprobe)).\n"
     "- Pin macros: `research/phase4/conventions/conv.h`.\n"
     "- Reproducible validation: `python research/phase4/conventions/validate.py`.\n"
     "- Builds go to `build/agent_conv/`.",
     "- Probe tool: `tools/convprobe.py` (see [convprobe](#convprobe)); where this page says `research/phase4/convprobe.py`, use that one.\n"
     "- Pin macros: `include/core/conv.h`.\n"
     f"- Experiments (`eNN_*.cpp`, `run.py`) and `validate.py`: in the {TAG}, `research/phase4/conventions/`."),
    (R + "ltcg-conventions.md", "Untested; see docs/research/wave3-render.md.", "Untested."),
    (R + "ltcg-data-layout.md", "Sources: `research/phase1/dataorder2/`. Runner: `run.py` there.",
     f"Sources: `research/phase1/dataorder2/` in the {TAG}. Runner: `run.py` there."),
    (R + "ltcg-matching.md", "case in `research/phase1/harness/` that demonstrates it.",
     f"case that demonstrates it; paths below `research/` and `docs/research/batches/` are in the {TAG}."),
    (R + "flags-investigation.md", "The case files are in `research/phase1/harness/flags/`.",
     f"The case files are in the {TAG}, `research/phase1/harness/flags/`."),
    (R + "phase1-xbe-container.md", "Test source is in\n`research/phase1/minimal/`;", f"Test source is in the {TAG},\n`research/phase1/minimal/`;"),
    (R + "mvp-link.md", " The\ncensus that led here is `mvp-link-census.md`.", ""),
    (R + "emulator.md", "Used for the MVP track (docs/research/mvp-link-census.md):", "Used for the first playable build (docs/research/mvp-link.md):"),
    (R + "classes.md", "cited by name), and the user's answers in `docs/research/frontend-widgets-questions.md`.",
     "cited by name), and the user's answers about the menus."),
    ("docs/RULES.md", "ltcg-matching.md, research/consolidation-3.md\nand the wave/batch reports. One line per rule; the evidence (addresses, cases) is in those docs.",
     f"ltcg-matching.md\nand the reports of the work rounds. One line per rule; the evidence (addresses, cases) is in those docs, the reports in the {TAG}."),
    ("config/docrefs_ignore.txt", "docs/research/batches/* | 0x001bcdd0 | CSV start the docs explicitly call the tail of 0x1BCA20 (see wave2-cg1-a.md)\n", ""),
    (".claude/agents/decomp-escalation.md", "docs/research/ltcg-matching.md, docs/research/consolidation-3.md, and the wave report for the area (docs/research/wave*-*.md, docs/research/batches/*.md).",
     "docs/research/ltcg-matching.md, and the report of an earlier round (`git show decomp-archive:docs/research/batches/<round>.md`)."),
    (".claude/agents/decomp-escalation.md", "every later call expensive (see\ndocs/research/inference-cost.md), and esc5", "every later call expensive, and esc5"),
]

new, bad = {}, 0
for path, old, text in FIX:
    if old is None:
        continue
    if path not in new:
        with open(os.path.join(ROOT, path), encoding="utf-8", newline="") as f:
            new[path] = f.read()
    eol = "\r\n" if "\r\n" in new[path] else "\n"
    old, text = old.replace("\n", eol), text.replace("\n", eol)
    if new[path].count(old) != 1:
        print(f"{path}: {new[path].count(old)} times: {old[:80]!r}")
        bad += 1
        continue
    new[path] = new[path].replace(old, text)
if bad:
    sys.exit("nothing written")
for path, t in new.items():
    with open(os.path.join(ROOT, path), "w", encoding="utf-8", newline="") as f:
        f.write(t)
print(f"{len(new)} files written")

"""The matching rules a worker gets in its prompt or context pack (tools/mkbatch.py, tools/supervisor.py)."""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def worker_rules():
    """docs/RULES.md without what a matching worker never needs: the MVP-promotion section and the one-line MVP-loop
    (xemu) and final-link findings. The full sheet grew to 114 KB (~28k tokens, over the Read tool's limit with the
    pack under it), and every later call of the agent re-reads its context."""
    out, skip = [], False
    for l in open(os.path.join(ROOT, "docs", "RULES.md"), encoding="utf-8").read().splitlines():
        if l.startswith("## "):
            skip = l.startswith("## Promoting MVP drafts")
        if skip or re.match(r"- (MVP\b|Final link|\(esc5[5-7]\b)", l):
            continue
        out.append(l)
    return "\n".join(out) + "\n\n(Left out of this copy: MVP-loop and final-link notes; the full sheet is docs/RULES.md.)\n"


if __name__ == "__main__":
    import sys
    # python tools/rules.py OUT: write the worker copy to OUT (supervisor sessions get it as a system-prompt file)
    with open(sys.argv[1], "w", encoding="utf-8") as f:
        f.write(worker_rules())

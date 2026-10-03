"""Group NONMATCHING notes in src/ by cause, to pick escalation targets mechanically.

usage: python tools/nmclusters.py [--min 3] [--show CAUSE]

Escalations pay off when one root cause covers many functions (esc6: one rule, 7 matches, 23 tool calls).
Each `// FUNCTION: 0x... (NONMATCHING ...)` note is classified by the first matching pattern below; the
clusters are printed biggest first. Extend CAUSES when a new recurring phrase shows up under "other".
"""
import os
import re
import sys

CAUSES = [
    ("inlining (cross-TU / out of line)", r"inlin|out of line|expands"),
    ("pad-slot (push ecx/pop ecx)", r"push ecx|4-byte (stack |frame )?slot|stack slot"),
    ("alignment frame (and esp)", r"and esp|align"),
    ("xmm register choice", r"xmm\d"),
    ("argument order / lea order", r"argument order|lea order|evaluation order|lea of"),
    ("convention (this/arg register)", r"convention|this=e|arrives? in e|this in e|in ebx|in esi|in edi"),
    ("tail call vs call", r"tail[- ]?(call|jmp|jump)"),
    ("block layout / branch", r"block order|block layout|laid out|branch|jl |jg |jne|je "),
    ("scheduling / store order", r"schedul|hoist|order of the|store order|instruction order|set-up order|before|after"),
    ("register allocation", r"register|reload|spill|e[abcd]x|e[sd]i|ebp|swap"),
    ("volatile / aliasing", r"volatile|alias"),
]
NOTE = re.compile(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+).*?NONMATCHING[:\s]*(.*)")


def main():
    lo = int(sys.argv[sys.argv.index("--min") + 1]) if "--min" in sys.argv else 1
    show = sys.argv[sys.argv.index("--show") + 1] if "--show" in sys.argv else None
    groups = {}
    for d, _, fs in os.walk("src"):
        for f in fs:
            if not f.endswith(".cpp") or f.startswith("_variant_"):
                continue
            p = os.path.join(d, f).replace("\\", "/")
            for line in open(p, encoding="utf-8", errors="replace"):
                m = NOTE.search(line)
                if not m:
                    continue
                text = m.group(2)
                cause = next((c for c, rx in CAUSES if re.search(rx, text, re.I)), "other")
                groups.setdefault(cause, []).append((m.group(1), p, text.strip()))
    for cause, items in sorted(groups.items(), key=lambda kv: -len(kv[1])):
        if len(items) < lo:
            continue
        files = sorted({p for _, p, _ in items})
        print(f"{len(items):4}  {cause}  ({len(files)} files)")
        if show and show.lower() in cause.lower():
            for va, p, t in items:
                print(f"      {va}  {p}  {t[:110]}")
    print(f"{sum(map(len, groups.values()))} NONMATCHING notes", file=sys.stderr)


if __name__ == "__main__":
    main()

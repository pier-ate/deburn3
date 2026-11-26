"""Compare the $B3_RNGLOG lines of two port runs (port/render/interp.cpp RngLog, agent 48).

usage: python tools/rnglogcmp.py A/err.log B/err.log [--all]

Each line holds, at a timer hook, the step count (g_frameCount), the world clock and the state of each of the game's
global random generators. The runs are compared at their common step counts (a run that takes one step per Swap logs
every step, the 30 Hz mode every second one). Prints, per generator, the first common step count where the two
states differ (with both runs' frame numbers and world clocks), and the number of common samples that differ.
Step counts restart at a new race task; lines are paired in order within each run of increasing step counts.
--all: every differing sample.
"""
import re
import sys

LINE = re.compile(r"deburn3: rng frame (\d+) steps (-?\d+) time (\S+) (.*)$")


def load(path):
    """[(segment, steps, frame, time, {name: state})]: segment = index of the run of increasing step counts."""
    out, seg, last = [], 0, None
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = LINE.search(line.rstrip())
            if not m:
                continue
            steps = int(m.group(2))
            if last is not None and steps < last:
                seg += 1
            last = steps
            toks = m.group(4).split()
            gens = dict(zip(toks[0::2], toks[1::2]))
            out.append((seg, steps, int(m.group(1)), float(m.group(3)), gens))
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    show_all = "--all" in sys.argv
    if len(args) != 2:
        print(__doc__)
        return 2
    a, b = load(args[0]), load(args[1])
    # the last sample of each (segment, steps): the state after the steps, before the next frame's
    ia = {(s, n): (fr, t, g) for s, n, fr, t, g in a}
    ib = {(s, n): (fr, t, g) for s, n, fr, t, g in b}
    common = sorted(set(ia) & set(ib))
    print(f"{len(a)} / {len(b)} lines, {len(common)} common step counts")
    first, count = {}, {}
    for k in common:
        fa, ta, ga = ia[k]
        fb, tb, gb = ib[k]
        for name in ga:
            if gb.get(name) != ga[name]:
                count[name] = count.get(name, 0) + 1
                if name not in first:
                    first[name] = (k, fa, ta, fb, tb, ga[name], gb.get(name))
                if show_all:
                    print(f"  seg {k[0]} steps {k[1]} {name}: A frame {fa} t {ta:.5f} {ga[name]}  "
                          f"B frame {fb} t {tb:.5f} {gb.get(name)}")
    names = list(a[0][4]) if a else []
    for name in names:
        if name in first:
            k, fa, ta, fb, tb, va, vb = first[name]
            print(f"{name:8s} DIFFERS from seg {k[0]} steps {k[1]} (A frame {fa} t {ta:.5f}, B frame {fb} t {tb:.5f}): "
                  f"{va} vs {vb}; {count[name]} of {len(common)} samples")
        else:
            print(f"{name:8s} same in all {len(common)} common samples")
    return 1 if first else 0


if __name__ == "__main__":
    sys.exit(main())

"""esc27 probe, re-calibrated by esc419 (was build/agent_esc419/hn2.py; tools1104b replaced the esc27 version here).

Finds, by bisection over -inlT (with -inlfcsw20 as in the drivers, the /d2: value quoted), the lowest -inlT at
which research/esc27/probe_inl.cpp's Normalise is expanded in a TU's harness link. 'probe' = the probe alone with
research/esc27/probe_drv.cpp (the smallest program, the +15 bracket) as the reference.
adj(TU) = 15 - (flip(TU) - flip(probe)).

esc419 result: the probe flips at T19 alone, in corona's harness and in physics_002's: every harness link is in the
same program-size bracket (ltcg-matching.md "esc419"). The esc27 version swept a fixed list with an unquoted
`/d2:-inlT<n>` (no fcsw) and mapped the flip through a table of brackets; its numbers are superseded.

usage: python research/esc27/harnessn.py <out.log> probe|0x<va> [...]
"""
import glob
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import capstone  # noqa: E402
import harness  # noqa: E402
import tryfn  # noqa: E402

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
PROBE = os.path.join(ROOT, "research", "esc27", "probe_inl.cpp")
DRV = os.path.join(ROOT, "research", "esc27", "probe_drv.cpp")


def inlined(cases, out, t, extra):
    os.environ["HARNESS_LINKFLAGS"] = '/d2:"-inlT%d -inlfcsw20"%s' % (t, extra)
    dll, mapf = harness.build(cases, tryfn.FLAGS, out)
    base, tva, text = harness.pe_text(dll)
    p = harness.map_symbols(mapf)["_P_esc27Probe"]
    return not any(i.mnemonic == "call" for i in md.disasm(text[p - tva:p - tva + 64], p))


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    logf = open(sys.argv[1], "a")
    for va in sys.argv[2:]:
        extra = ""
        if va == "probe":
            cases, rel = [PROBE, DRV], "probe"
        else:
            src = tryfn.find_src(int(va, 16))
            rel = os.path.splitext(os.path.relpath(src, os.path.join(ROOT, "src")))[0]
            cases = [src] + sorted(glob.glob(os.path.join(ROOT, "harness", rel + ".*.cpp"))) + [PROBE]
            if any("/FORCE:UNRESOLVED" in open(c, errors="replace").read() for c in cases):
                extra = " /FORCE:UNRESOLVED"
        out = os.path.join(ROOT, "build", "agent_esc27", "hn_" + re.sub(r"[\\/]", "_", rel))
        lo, hi = 0, 100          # lo: called, hi: inlined
        try:
            while hi - lo > 1:
                mid = (lo + hi) // 2
                if inlined(cases, out, mid, extra):
                    hi = mid
                else:
                    lo = mid
            logf.write("%s %s flip=%d\n" % (va, rel, hi))
        except (Exception, SystemExit) as e:   # harness.build exits on a build error
            logf.write("%s %s error %s\n" % (va, rel, str(e)[:200]))
        logf.flush()
    logf.write("done\n")


if __name__ == "__main__":
    main()

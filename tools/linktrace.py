"""(k2x) Run one of the compiler-trace tools on a function inside a WHOLE-PROGRAM link instead of its harness link.

    python tools/linktrace.py LINKDIR schedorder 0x2AEA0 [the tool's own options]
    python tools/linktrace.py build/ltcgfull_i22 reloadorder 0x66C40 --rows 40 90
    python tools/linktrace.py build/relink/k2x_1 regorder 0x5F4A0 --cls gpr
      LINKDIR  a finished tools/ltcgfull.py or tools/relink.py folder (its link.rsp is read, nothing in it is written)
      tools: schedorder, reloadorder, regorder, scratchorder, slotorder (all that work from register numbering on)

About 80 s: one breakpoint per function (0x1077C367, the start of the live-range numbering, ESI = the function) looks for the wanted name; only
there the tool's own breakpoints are set, and they are taken out again at the next function. C2.Dll keeps its own heap (the bump allocator of
c2dbg.py never frees, too small for a whole program), so addresses change from run to run and `watch` is of no use. At least 1.8 GB free memory;
one link at a time. Output of the link: build/linktrace/."""
import importlib
import os
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

GATE = 0x1077C367
LIMIT = 230


def link_cmd(folder, out="build/linktrace"):
    """link command of a finished whole-program link folder with its outputs under `out` (flags as tools/relink.py)"""
    import json
    import xdk
    out = os.path.abspath(out)
    os.makedirs(out, exist_ok=True)
    icf = True
    js = os.path.join(folder, "ltcgfull.json")
    if os.path.exists(js):
        icf = json.load(open(js)).get("icf", False)
    return [xdk.TOOLS["link"], "/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:NOREF", *(["/OPT:ICF"] if icf else []), "/LTCG",
            "/FORCE:UNRESOLVED", "/FORCE:MULTIPLE", "/MAP:" + out + "/t.map", "/OUT:" + out + "/t.dll",
            "@" + os.path.abspath(os.path.join(folder, "link.rsp"))]


def patch(folder, want):
    """slotorder.build returns the whole-program link; c2dbg.Debugger sets a tool's breakpoints only inside the function `want`"""
    import c2dbg
    import slotorder
    real_run, state = c2dbg.Debugger.run, dict(on=False, done=False)

    def build(va=None, src=None, case=None, out=None):
        cmd, d = link_cmd(folder), os.path.abspath("build/linktrace")
        for a, b in (("game.dll", "case.dll"), ("game.map", "case.map")):       # the finished link: what the tools list
            shutil.copyfile(os.path.join(folder, a), os.path.join(d, b))
        return cmd, want(va), d

    def start(self, entry, bps):
        def plain(d, _):
            self.delbp(entry)
            for v, f in bps.items():
                self.addbp(v, f)
        return plain

    def run(self, bps, watch=()):
        name = state["name"]
        gate0 = bps.get(GATE)

        def gate(D, x):
            on = name in D.cstr(D.u32(D.u32(x.Esi) + 4))
            if on and not state["on"]:
                for v, f in bps.items():
                    if v != GATE:
                        D.addbp(v, f)
            elif state["on"] and not on:
                for v in bps:
                    if v != GATE:
                        D.delbp(v)
                if 0x1077C421 in bps:               # the tools close a function when the next one starts
                    bps[0x1077C421](D, x)
                state["done"] = True
                c2dbg.k.TerminateProcess(D.h, 0)    # our own link process: the rest of the program is not needed
            state["on"] = on
            if on and gate0:
                gate0(D, x)
        self.limit = max(self.limit, LIMIT)
        return real_run(self, {GATE: gate})
    slotorder.build = build
    c2dbg.Debugger._start = start
    c2dbg.Debugger.run = run
    return state


def symbol(va):
    import harness
    import tsweep
    n = [n for q, n in harness.find_targets([tsweep.find_tu("0x%x" % va)]) if int(q, 16) == va][0].split("(")[0].split()[-1]
    return n if n[0] in "?_" else "?" + "@".join(reversed(n.split("::"))) + "@"


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    folder, tool, va = sys.argv[1:4]
    state = patch(folder, symbol)
    state["name"] = symbol(int(va, 16))
    m = importlib.import_module(tool)
    sys.argv = [tool + ".py"] + sys.argv[3:]
    return m.main()


if __name__ == "__main__":
    sys.exit(main())

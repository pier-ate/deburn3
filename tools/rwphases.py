"""The intermediate code of one function in front of each pass of C2.Dll (13.10.3077), and what each pass changed (rwaN's phases.py).

usage: python tools/rwphases.py <file> <0xva|name> [--choice "0 1 2"] [--diff [--only 1075f94b,..]] [--dump N,..] [--grep REGEX] [--addr]
  (nothing)      one line per pass: number, address of the call that starts it, rows of code
  --diff         what each pass changed, as a diff; --only: these passes
  --dump N,..    the whole code in front of these passes (number or address)
  --grep REGEX   how many rows match, pass by pass: shows where a test, load or jump comes or goes
  --addr         each row with the address of its tuple
<file> and --choice are tools/rwtrace.py's: a part of a path under src/renderware/, a .c file or a template of tools/rwbatch.py. About 5 s.

Use it when the game has a test, load or jump that ours lacks: first find the pass that removes it, then look for the spelling that survives
that pass (docs/research/renderware-matching.md "Rules from the stream engine's last function (rwaN)"). Passes that run in rounds appear once
for every round. The list of passes is not complete. src/ is never written."""
import argparse
import difflib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opsort  # noqa: E402
import rwtrace as T  # noqa: E402

# address of a call that starts a pass (C2.Dll at its base 0x10700000) -> register that holds the function's structure there
CALLS = """1076056a:ebx 107605cb:ebx 107605fd:ebx 10760611:ebx 1076062a:ebx 1076069c:ebx 107606a2:ebx 107606b6:ebx 107606bc:ebx 107606c8:ebx 107606d6:ebx
107606ed:ebx 107606fb:ebx 1075f94b:esi 1075f959:esi 1075f96d:esi 1075f9a1:esi 1075f9cb:esi 1075f9ed:esi 1075fa07:esi 1075fa28:esi 1075fa49:esi
1075fa55:esi 1075fa6f:esi 1075fa88:esi 1075faad:esi 1077056b:edi 10770599:edi 107705d0:edi 107705f2:edi 107705f8:edi 10770610:edi 10770622:edi
1077063e:edi 1077c94a:esi 1077c965:esi 1077c982:esi 1077c989:esi 1077c98f:esi 1077c998:esi 1077c99f:esi 1077c0ab:esi 1077c0c3:esi 1077c0dc:esi
1077c0f5:esi 10774fa7:ebx 10774ff9:ebx 1077501b:ebx 10775042:ebx 10775078:ebx 10775090:ebx 107750b7:ebx 107750d1:ebx 107750eb:ebx 10775133:ebx
107b005a:esi 107b0060:esi 107b0074:esi 107b0082:esi 107b0095:esi 107b009c:esi""".split()
OPS = {0x10: "JMP", 0xF: "JCC", 0x2C3: "LABEL", 0x32: "mov", 0x2CC: "ENTRY", 0x2C6: "EXIT"}


def ptr(v):
    """an address of the running compiler; wider than opsort's, which holds for the operand sort only"""
    return 0x01000000 <= v < 0x7F000000 and v % 4 == 0


def text(d, t, line0=0):
    """one tuple as a row: operation, line, written <- read"""
    w = opsort.words(d, t, 14)
    kind = w[2] & 0xFF
    try:
        src, dst = ([opsort.operand(d, o, 3)[1] for o in opsort.chain(d, q)] if ptr(q) else [] for q in (w[10], w[11]))
    except Exception:                       # noqa: BLE001  an operand kind that opsort does not know
        src, dst = ["?"], ["?"]
    s = "%s l%d %s <- %s" % (OPS.get(w[1], "op%x" % w[1]), (w[5] & 0xFFFF) + line0, ", ".join(dst) or "-", " | ".join(src))
    return s if kind in (0x12, 0x13) else s + "   {k%x %x %x %x %x}" % (kind, w[3], w[6], w[7], w[8])


def listing(d, fn, line0):
    """[(address, row)] of the function structure `fn`"""
    r = d.u32(fn + 8)
    b = d.u32(r) if ptr(r) else 0
    t = d.u32(b + 0x1C) if ptr(b) else 0
    if not ptr(t):
        return []
    n = 0
    while ptr(d.u32(t + 0x10)) and n < 50000:
        t, n = d.u32(t + 0x10), n + 1
    out = []
    while ptr(t) and len(out) < 20000:
        out.append((t, text(d, t, line0)))
        t = d.u32(t)
    return out


def passes(job):
    """[(address of the call, [(tuple, row)])] in the order in which the passes run"""
    log = []

    def at(name, reg):
        return lambda d, x: log.append((name, listing(d, getattr(x, reg.capitalize()), job.line0)))
    keep, opsort.ptr = opsort.ptr, ptr
    try:
        job.run({int(c.split(":")[0], 16): at(*c.split(":")) for c in CALLS})
    finally:
        opsort.ptr = keep
    return log


def changes(log, only=()):
    """[(pass, [diff rows])] of the passes that changed the code"""
    out = []
    for (name, before), (_n, after) in zip(log, log[1:]):
        a, b = [r[1] for r in before], [r[1] for r in after]
        if a != b and (not only or name in only):
            out.append((name, [".." if s.startswith("@@") else s for s in difflib.unified_diff(a, b, lineterm="", n=1) if not s.startswith(("---", "+++"))]))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("file")
    ap.add_argument("function")
    ap.add_argument("--choice", default="")
    ap.add_argument("--diff", action="store_true")
    ap.add_argument("--only", default="")
    ap.add_argument("--dump", default="")
    ap.add_argument("--grep", default="")
    ap.add_argument("--addr", action="store_true")
    a = ap.parse_args(argv)
    job = T.Job(a.file, a.function, [int(x) for x in a.choice.replace(",", " ").split()])
    try:
        log = passes(job)
    finally:
        job.close()
    if a.diff:
        for name, rows in changes(log, [x for x in a.only.split(",") if x]):
            print("== pass %s changed:" % name)
            print("\n".join("   " + s for s in rows))
        return 0
    want = [x for x in a.dump.split(",") if x]
    for i, (name, rows) in enumerate(log):
        head = "== %d before %s: %d rows" % (i, name, len(rows))
        if want:
            if str(i) in want or name in want:
                print(head)
                print("\n".join("   " + ("%08x " % t if a.addr else "") + s for t, s in rows))
        else:
            print(head + (", %d match" % sum(bool(re.search(a.grep, s)) for _t, s in rows) if a.grep else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())

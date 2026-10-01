"""Experiment runner.
usage: python run.py a.cpp[@/extra /flags] [b.cpp ...] [-D V=1] -s SYMSUB [-c N] [--dis] [--base "/O2 ..."] [--link "/X"]
Each file compiles to its own object with the base flags + its @extra flags; linked as a DLL with /LTCG."""
import argparse, os, sys, shlex
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import convprobe as cp
import harness, xdk
ap = argparse.ArgumentParser()
ap.add_argument("files", nargs="+")
ap.add_argument("-D", action="append", default=[])
ap.add_argument("-s", action="append", default=[])
ap.add_argument("-c", type=int, default=0)
ap.add_argument("--dis", action="store_true")
ap.add_argument("--base", default=cp.FLAGS)
ap.add_argument("--link", default="")
ap.add_argument("--tag", default="")
a = ap.parse_args()


def build(files, out):
    os.makedirs(out, exist_ok=True)
    # reuse harness.build for the CRT stub lib by building an empty case first is overkill: build stubs once
    objs = []
    for i, spec in enumerate(files):
        path, _, extra = spec.partition("@")
        obj = os.path.join(out, f"m{i}.obj")
        r = xdk.run("cl", ["/nologo", "/c", *shlex.split(a.base), *shlex.split(extra), "/D_XBOX", "/DNDEBUG",
                           *[f"/D{d}" for d in a.D], f"/I{os.path.join(cp.ROOT, 'include')}",
                           f"/I{os.path.join(cp.ROOT, 'harness')}", os.path.abspath(path), f"/Fo{obj}"],
                    capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stdout + r.stderr)
        objs.append(obj)
    stub = os.path.join(cp.ROOT, "build", "agent_conv", "stubs", "support.lib")
    if not os.path.exists(stub):
        harness.build([os.path.join(HERE, "empty.cpp")], cp.FLAGS, os.path.dirname(stub))
    dll, mapf = os.path.join(out, "case.dll"), os.path.join(out, "case.map")
    r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:REF", "/LTCG", *shlex.split(a.link),
                         f"/MAP:{mapf}", f"/OUT:{dll}", *objs, stub], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return dll, mapf


tag = a.tag or (os.path.splitext(os.path.basename(a.files[0].split("@")[0]))[0] + "_" + "_".join(d.replace("=", "") for d in a.D))
out = os.path.join(cp.ROOT, "build", "agent_conv", "run", tag[:80])
dll, mapf = build(a.files, out)
img, syms = cp.dll_image(dll, mapf)
nm = lambda v: img.names.get(v, hex(v))
label = " ".join(a.D + [f.split("@", 1)[1] for f in a.files if "@" in f]) or "(base)"
for sub in a.s:
    for s in sorted((s for s in syms if sub in s and not s.startswith("__imp")), key=syms.get):
        print(f"{label}: {s[:40]:40s} {cp.fmt_conv(cp.analyse(img, syms[s]))}")
        if a.dis:
            cp.disasm(img, syms[s])
        if a.c:
            cp.show_sites(img, syms[s], a.c, nm)

"""(wb4) The x86 SSE reciprocal estimates (RSQRTSS / RCPSS) of this CPU as tables for the web build.

usage: python tools/x86approx.py          # build tools/x86approx/gen.c with the port's MSVC (x86), run it: writes
                                          # port/web/include/x86approx_table.inc, then runs the check below
       python tools/x86approx.py --check  # port/web/include/x86approx.h's emulation vs the hardware, every float,
                                          # default MXCSR and DAZ + FTZ (~1 min); exit 1 on a mismatch

Why: Emscripten's _mm_rsqrt_ss is an exact 1 / sqrt; the native build's is the CPU's 12-bit estimate, so every
CVec4::Normalise differed in the low bits (docs/research/pc-port-web.md "Race-state parity (wb4)"). The table is the
reference machine's (an Intel CPU here); AMD's estimates differ, and so would a native build run on AMD.
Objects and executables go to build/x86approx/.
"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portbuild  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "tools", "x86approx")
OUT = os.path.join(ROOT, "build", "x86approx")
INC = os.path.join(ROOT, "port", "web", "include")
TABLE = os.path.join(INC, "x86approx_table.inc")


def build(name):
    env, cl, _ = portbuild.find_vs()
    msvc = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(cl))))
    kits = r"C:\Program Files (x86)\Windows Kits\10"
    kver = sorted(os.listdir(os.path.join(kits, "Lib")))[-1]
    env["INCLUDE"] = ";".join([os.path.join(msvc, "include")] +
                              [os.path.join(kits, "Include", kver, d) for d in ("ucrt", "um", "shared")])
    env["LIB"] = ";".join([os.path.join(msvc, "lib", "x86")] +
                          [os.path.join(kits, "Lib", kver, d, "x86") for d in ("ucrt", "um")])
    os.makedirs(OUT, exist_ok=True)
    exe = os.path.join(OUT, name + ".exe")
    r = subprocess.run([cl, "/nologo", "/O2", "/arch:AVX", os.path.join(SRC, name + ".c"), "/Fe" + exe,
                        "/Fo" + os.path.join(OUT, name + ".obj")], env=env, cwd=OUT, capture_output=True, text=True,
                       timeout=300)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return exe


def build_web(name):
    """The same C file for WebAssembly under Node (Emscripten's musl libm)."""
    import webbuild
    os.makedirs(OUT, exist_ok=True)
    js = os.path.join(OUT, name + ".js")
    r = subprocess.run(webbuild.emcc_cmd() + ["-O2", "-ffp-contract=off", "-sENVIRONMENT=node",
                                              os.path.join(SRC, name + ".c"), "-o", js],
                       env=webbuild.emenv(), capture_output=True, text=True, timeout=600)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return [webbuild.node_exe(), js]


def libm():
    """--libm: tools/x86approx/libm.c natively and on WebAssembly; per function the sample blocks that differ, and
    for the first such block the inputs whose float results differ."""
    nat, web = [build("libm")], build_web("libm")
    rn = subprocess.run(nat, capture_output=True, text=True, timeout=1800).stdout.split("\n")
    rw = subprocess.run(web, capture_output=True, text=True, timeout=1800).stdout.split("\n")
    an = {l.split()[0]: l.split()[1:] for l in rn if l.strip()}
    aw = {l.split()[0]: l.split()[1:] for l in rw if l.strip()}
    bad = 0
    # the native float function against a candidate web implementation (libm.c's *d functions)
    for f, g in (("pow12", "pow12d"), ("pow095", "pow095d"), ("powm125", "powm125d"), ("atan2f", "atan2fd"),
                 ("sinf", "sin"), ("cosf", "cos"), ("tanf", "tan"), ("expf", "expfd"), ("logf", "logfd"),
                 ("acosf", "acos"), ("atanf", "atanfd"), ("log10f", "log10")):
        diff = [b for b, (x, y) in enumerate(zip(an.get(f, []), aw.get(g, []))) if x != y]
        print(f"native {f} vs web {g}: {len(diff)} of 256 blocks differ")
    for f in an:
        diff = [b for b, (x, y) in enumerate(zip(an[f], aw.get(f, []))) if x != y]
        if not diff:
            print(f"{f:8s} equal")
            continue
        bad += 1
        b = diff[0]
        dn = subprocess.run(nat + [f, str(b)], capture_output=True, text=True, timeout=600).stdout.split("\n")
        dw = subprocess.run(web + [f, str(b)], capture_output=True, text=True, timeout=600).stdout.split("\n")
        mism = [(x, y) for x, y in zip(dn, dw) if x != y]
        print(f"{f:8s} {len(diff)} of 256 blocks differ; block {b}: {len(mism)} of {len(dn) - 1} inputs, e.g. "
              + ", ".join(f"{x.split()[0]}: native {x.split()[1]} web {y.split()[1]}" for x, y in mism[:3]))
    return 1 if bad else 0


def main():
    if "--libm" in sys.argv:
        return libm()
    if "--qsort" in sys.argv:          # port/web/platform/msvcsort.h vs the native CRT's qsort / rand
        return subprocess.run([build("qsortcheck")], timeout=600).returncode
    if "--check" not in sys.argv:
        r = subprocess.run([build("gen")], capture_output=True, text=True, timeout=600)
        if r.returncode:
            sys.exit("gen failed: " + r.stderr)
        with open(TABLE, "w", encoding="utf-8", newline="\n") as f:
            f.write(r.stdout)
        print("wrote", os.path.relpath(TABLE, ROOT))
    r = subprocess.run([build("check")], timeout=900)
    return r.returncode


if __name__ == "__main__":
    sys.exit(main())

"""Try several source variants of one function and report how close each gets.

usage: python tools/variants.py <tu> <va> <variants-file>

  <tu>             TU path under src/ without extension, e.g. render/render_013
  <va>             the function's original address (its `// FUNCTION:` annotation)
  <variants-file>  blocks separated by lines `=== name`; each block replaces the function definition that
                   follows `// FUNCTION: <va>` in src/<tu>.cpp (up to the next `// FUNCTION:` or EOF)

For each variant, the harness is run with the TU's driver and stand-ins (harness/<tu>.*.cpp). It prints MATCH
or the number of differing lines for <va>. src/ isn't modified: each variant TU is written to
build/variants/<tu>/run_<pid>/<n>/<name>.cpp (no src file uses a relative #include, and the harness puts
include/ and harness/ on the path, so the copy compiles the same as the original), and the run directory plus
its build/harness/ output are removed on exit (finally, atexit, SIGINT/SIGBREAK/SIGTERM). The .out files stay
in build/variants/<tu>/. Until tools1104b the copies sat beside the TU as src/.../_variant_<pid>_<n>.cpp and a
killed run left them behind; at startup any such file whose pid no longer runs is deleted
(tools/scratchfiles.py). (Promoted from the wave-2 render agent's helper.)
"""
import atexit
import glob
import os
import re
import shutil
import signal
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import scratchfiles  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"


def harness_outdir(case):
    """build/harness/<case path relative to ROOT, separators as __> (the directory tools/harness.py builds in)."""
    rel = os.path.relpath(os.path.abspath(case), ROOT)
    return os.path.join(ROOT, "build", "harness", os.path.splitext(rel)[0].replace(os.sep, "__").replace("/", "__"))


def variant_path(tu, k, pid=None):
    """Where variant k of src/<tu>.cpp is written: under build/, never in src/."""
    return os.path.join(ROOT, "build", "variants", tu.replace("/", "__"), f"run_{pid or os.getpid()}", str(k),
                        os.path.basename(tu) + ".cpp")


_CLEAN = []   # (run dir, [harness out dirs]) registered by main


def cleanup():
    while _CLEAN:
        run_dir, outs = _CLEAN.pop()
        for d in outs:
            shutil.rmtree(d, ignore_errors=True)
        shutil.rmtree(run_dir, ignore_errors=True)


def _on_signal(signum, frame):
    cleanup()
    sys.exit(128 + signum)


def install_cleanup():
    atexit.register(cleanup)
    for name in ("SIGINT", "SIGBREAK", "SIGTERM"):
        if hasattr(signal, name):
            try:
                signal.signal(getattr(signal, name), _on_signal)
            except (OSError, ValueError):   # not the main thread
                pass


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    for f in scratchfiles.remove_stale_variants(ROOT):
        print("removed stale", os.path.relpath(f, ROOT), file=sys.stderr)
    install_cleanup()
    tu, va, vf = sys.argv[1].replace("\\", "/").removesuffix(".cpp").removeprefix("src/"), sys.argv[2], sys.argv[3]
    va8 = "0x%08x" % int(va, 16)
    src = open(os.path.join(ROOT, "src", tu + ".cpp"), encoding="utf-8").read()
    i = src.index(f"// FUNCTION: {va8}")
    j = src.find("// FUNCTION:", i + 10)
    j = len(src) if j < 0 else j
    head, tail = src[:i], src[j:]
    ann = src[i:].split("\n", 1)[0]
    blocks = re.split(r"^=== (.*)$", open(vf, encoding="utf-8").read(), flags=re.M)
    hbase = os.path.join(ROOT, "harness", tu)
    drv = hbase + ".drv.cpp"
    extras = [f for f in glob.glob(hbase + ".*.cpp") if not f.endswith(".drv.cpp")]
    outdir = os.path.join(ROOT, "build", "variants", tu.replace("/", "__"))
    os.makedirs(outdir, exist_ok=True)
    run_dir = os.path.dirname(os.path.dirname(variant_path(tu, 0)))
    houts = []
    _CLEAN.append((run_dir, houts))
    for k in range(1, len(blocks), 2):
        name, body = blocks[k].strip(), blocks[k + 1].strip("\n")
        path = variant_path(tu, k // 2)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        houts.append(harness_outdir(path))
        open(path, "w", encoding="utf-8").write(head + ann + "\n" + body + "\n\n" + tail)
        try:
            r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"), path,
                                *([drv] if os.path.exists(drv) else []), *extras, "--flags", FLAGS, "--show"],
                               capture_output=True, text=True, cwd=ROOT)
        finally:
            try:
                os.remove(path)
            except OSError:
                pass
        out = r.stdout + r.stderr
        open(os.path.join(outdir, f"{k // 2}_{re.sub(r'[^A-Za-z0-9_]', '_', name)}.out"), "w").write(out)
        cnt, n, status = 0, None, "?"
        for ln in out.splitlines():
            if ln.startswith("  0x"):
                if ln.lower().startswith(f"  {va8}"):
                    status, n = ln.split(":")[-1].strip(), cnt
                    break
                cnt = 0
            elif ln.startswith("    !"):     # a mismatch row of harness.render_diff
                cnt += 1
        if status == "?":
            status = "ERR " + (out.strip().splitlines() or [""])[-1][:150]
        print(f"{name:40} {status} {0 if status == 'MATCH' else n}")


if __name__ == "__main__":
    try:
        main()
    finally:
        cleanup()

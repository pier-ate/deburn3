"""Try several source variants of one function and report how close each gets.

usage: python tools/variants.py <tu> <va> <variants-file>

  <tu>             TU path under src/ without extension, e.g. render/render_013
  <va>             the function's original address (its `// FUNCTION:` annotation)
  <variants-file>  blocks separated by lines `=== name`; each block replaces the function definition that
                   follows `// FUNCTION: <va>` in src/<tu>.cpp (up to the next `// FUNCTION:` or EOF, so
                   include any globals/#includes between the function and the next annotation). The hex is
                   matched case-insensitively. Leading `#` lines of a block go above the annotation; a block
                   that has its own `// FUNCTION: <va>` line is used as written (wrappers/pragmas above it).
                   Each result line ends with the tryfn score (`score N`) when the function differs.

For each variant, the harness is run with the TU's driver and stand-ins (harness/<tu>.*.cpp). It prints MATCH
or the number of differing lines for <va>. src/ isn't modified: each variant TU is written to
build/variants/<tu>/run_<pid>/<n>/<name>.cpp (the harness puts include/ and harness/ on the path; the TU's
sibling *.inc/*.h files are copied next to it, w30a, for relative includes like `#include "vehicleids.inc"`
in src/assets/assets_010.cpp, so the copy compiles the same as the original), and the run directory plus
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
import srcsets  # noqa: E402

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


def copy_sibling_includes(src_dir, dest_dir):
    """Copy the TU's sibling include files (*.inc, *.h, *.hpp, *.inl next to the .cpp) into the scratch dir.

    A TU can `#include "vehicleids.inc"` relative to its own directory (src/assets/assets_010.cpp, src/camera/
    camera_005.cpp); the copy under build/variants/ would not find them (w30a, f9c). Returns the copied names."""
    done = []
    for ext in ("inc", "h", "hpp", "inl"):
        for f in glob.glob(os.path.join(src_dir, "*." + ext)):
            shutil.copy2(f, os.path.join(dest_dir, os.path.basename(f)))
            done.append(os.path.basename(f))
    return done


def assemble(ann, ann_re, body):
    """The annotation plus one variant body, laid out so harness.py's FUNC_RE finds the right signature.

    FUNC_RE takes the first line after the annotation that holds a `(` (skipping only `//` and blank lines)
    as the signature, so a `#pragma inline_depth(0)` or a wrapper definition placed between the annotation
    and the function became the "symbol" (esc550: "symbol not found"). If the block carries its own
    `// FUNCTION: <va>` line, everything above it (wrappers, pragmas) goes above the annotation as written;
    otherwise leading preprocessor lines move above the annotation and leading comments/blank lines stay
    below it (FUNC_RE skips those)."""
    m = ann_re.search(body)
    if m:
        return body
    pre, keep, rest = [], [], body.split("\n")
    while rest and (not rest[0].strip() or rest[0].lstrip().startswith(("#", "//"))):
        ln = rest.pop(0)
        (pre if ln.lstrip().startswith("#") else keep).append(ln)
    return "".join(p + "\n" for p in pre) + ann + "\n" + "\n".join(keep + rest)


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    for f in scratchfiles.remove_stale_variants(ROOT):
        print("removed stale", os.path.relpath(f, ROOT), file=sys.stderr)
    install_cleanup()
    tu, va, vf = sys.argv[1].replace("\\", "/").removesuffix(".cpp").removeprefix("src/"), sys.argv[2], sys.argv[3]
    va8 = "0x%08x" % int(va, 16)
    src = open(os.path.join(ROOT, "src", tu + ".cpp"), encoding="utf-8").read()
    # esc553: the annotation's hex is matched case-insensitively (src has both 0x00057FA0 and 0x0004a470)
    ann_re = re.compile(r"^[ \t]*//[ \t]*FUNCTION:[ \t]*0x0*%x\b" % int(va, 16), re.M | re.I)
    m = ann_re.search(src)
    if not m:
        sys.exit(f"src/{tu}.cpp: no `// FUNCTION: {va8}` annotation")
    i = m.start()
    j = src.find("// FUNCTION:", m.end())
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
        copy_sibling_includes(os.path.dirname(os.path.join(ROOT, "src", tu + ".cpp")), os.path.dirname(path))
        houts.append(harness_outdir(path))
        open(path, "w", encoding="utf-8").write(head + assemble(ann, ann_re, body) + "\n\n" + tail)
        try:
            r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"), path,
                                *([drv] if os.path.exists(drv) else []), *extras, "--flags", FLAGS, "--show",
                                # ea3e: the copy under build/ lost the src/eaonline/ path srcsets.py keys on
                                *(["--nogl-tu"] if srcsets.is_nogl_src(os.path.join(ROOT, "src", tu + ".cpp")) else [])],
                               capture_output=True, text=True, cwd=ROOT)
        finally:
            try:
                os.remove(path)
            except OSError:
                pass
        out = r.stdout + r.stderr
        open(os.path.join(outdir, f"{k // 2}_{re.sub(r'[^A-Za-z0-9_]', '_', name)}.out"), "w").write(out)
        cnt, n, status, score, last = 0, None, "?", None, None
        for ln in out.splitlines():
            if ln.startswith("    diff: score "):
                last = ln.split()[2].rstrip(";")
            if ln.startswith("  0x"):
                if ln.lower().startswith(f"  {va8}"):
                    status, n, score = ln.split(":")[-1].strip(), cnt, last
                    break
                cnt, last = 0, None
            elif ln.startswith("    !"):     # a mismatch row of harness.render_diff
                cnt += 1
        if status == "?":
            status = "ERR " + (out.strip().splitlines() or [""])[-1][:150]
        # esc553: also the tryfn/permuter score (the `diff: score N` line above the status line)
        print(f"{name:40} {status} {0 if status == 'MATCH' else n}"
              + ("" if status == "MATCH" or score is None else f"  score {score}"))


if __name__ == "__main__":
    try:
        main()
    finally:
        cleanup()

"""Try several source variants of one function and report how close each gets.

usage: python tools/variants.py <tu> <va> <variants-file>

  <tu>             TU path under src/ without extension, e.g. render/render_013
  <va>             the function's original address (its `// FUNCTION:` annotation)
  <variants-file>  blocks separated by lines `=== name`; each block replaces the function definition that
                   follows `// FUNCTION: <va>` in src/<tu>.cpp (up to the next `// FUNCTION:` or EOF)

For each variant, the harness is run with the TU's driver and stand-ins (harness/<tu>.*.cpp). It prints MATCH
or the number of differing lines for <va>. src/ isn't modified; variant files go to build/variants/.
(Promoted from the wave-2 render agent's helper.)
"""
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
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
    for k in range(1, len(blocks), 2):
        name, body = blocks[k].strip(), blocks[k + 1].strip("\n")
        # keep the variant next to the original so relative #includes still resolve
        path = os.path.join(os.path.dirname(os.path.join(ROOT, "src", tu)), f"_variant_{os.getpid()}_{k // 2}.cpp")
        open(path, "w", encoding="utf-8").write(head + ann + "\n" + body + "\n\n" + tail)
        try:
            r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"), path,
                                *([drv] if os.path.exists(drv) else []), *extras, "--flags", FLAGS, "--show"],
                               capture_output=True, text=True, cwd=ROOT)
        finally:
            os.remove(path)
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
    main()

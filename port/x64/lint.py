"""Lists the places in the converted source where clang warns of code that works by luck with Microsoft's compiler only: the address of a
temporary that is gone, a variable read before it is set, a missing return value (docs/research/pc-port-web.md, "What clang does differently").

usage: python port/x64/lint.py [filter ..]      after port/x64/build.py; -> build/port64/lint.txt
"""
import collections
import concurrent.futures
import os
import re
import subprocess
import sys

import build
import convert

FLAGS = ["-Wdangling", "-Waddress-of-temporary", "-Wreturn-stack-address", "-Wuninitialized", "-Wsometimes-uninitialized", "-Wreturn-type",
         "-Wsequence-point", "-Warray-bounds", "-Wshift-count-overflow", "-Wtautological-undefined-compare", "-Wdivision-by-zero", "-Wvarargs",
         "-Wclass-varargs", "-Wformat", "-Wpointer-to-int-cast"]


def lint(u):
    kind, rel, _ = u
    env, _ = convert.setup()
    path = os.path.join(build.OUT, "x64" if kind == "src" else "p", rel)
    cmd = [c for c in convert.compile_cmd(path, rel, "-O0", "-fsyntax-only", port=kind != "src") if c not in ("-w", "-Wno-everything")]
    r = subprocess.run([*cmd, "-Wno-everything", *FLAGS], env=env, capture_output=True, timeout=200)
    return [(rel, m.group(2), m.group(4), m.group(3)) for m in
            re.finditer(r"^(.*?):(\d+)(?::\d+)?\)?: warning: (.*?) \[(-W[^\]]*)\]", r.stderr.decode("latin-1").replace("\r", ""), re.M)
            if "Program Files" not in m.group(1)]


def main():
    convert.setup()
    us = [u for u in build.units(sys.argv[1:]) if u[0] != "host"]
    with concurrent.futures.ProcessPoolExecutor(18) as ex:
        rows = sorted({x for r in ex.map(lint, us, chunksize=4) for x in r}, key=lambda x: (x[2], x[0], int(x[1])))
    with open(os.path.join(build.OUT, "lint.txt"), "w", encoding="utf-8") as f:
        f.writelines(f"{w}\t{rel}:{line}\t{text}\n" for rel, line, w, text in rows)
    print(dict(collections.Counter(r[2] for r in rows)))


if __name__ == "__main__":
    main()

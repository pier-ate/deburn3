"""(i9v, tools/ since k2t) Offset comments on struct members against the offsets the compiler really gives them.

    python tools/layoutcheck.py [path-substr ..] [--all] [--jobs 2] [--out F]

Reads `// +0xNN` and `/* +0xNN */` comments on the members of every file-scope struct / class in src/ and include/ and
asks the compiler (syntax only, no objects) whether the member is there. Prints WRONG rows (file:line, member, comment,
real offset) and ERR rows for files that do not compile alone. A view whose first member stands at +N has one constant
difference and is not reported; --all lists those rows too. Scratch files go to build/layoutcheck/. The whole tree takes
some minutes: give a substring, or run it in the background.
A wrong comment is harmless, a wrong layout is a wrong field: check which of the two it is before changing anything.
Exit code 1 if there is a WRONG row. Tests: tools/test_layoutcheck.py."""
import argparse
import glob
import os
import re
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
WORK = os.path.join(ROOT, "build", "layoutcheck")
HEAD = re.compile(r"\b(struct|class)\s+(?:__declspec\([^)]*\)*\s*)?(\w+)\s*(?::[^{;]*)?\{")
MEM = re.compile(r"^\s*(?:volatile\s+|const\s+|mutable\s+|unsigned\s+|signed\s+|struct\s+|class\s+|enum\s+)*[\w:]+"
                 r"(?:\s+(?:const|int|short|char|long)\b)*[\s*&]+(\w+)\s*((?:\[[^\]]*\]\s*)*)(?::\s*\d+\s*)?;"
                 r"\s*(?://+|/\*)\s*\+?(0x[0-9A-Fa-f]+)\b(.*)")
ROW = re.compile(r":\d+ (\w+)::\w+ comment (0x\w+) real (-?0x\w+)")
BITFIELD = re.compile(r"\w\s*:\s*\d+\s*;")


def strip(t):
    """Comments and strings blanked for brace counting; same length."""
    return re.sub(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'",
                  lambda m: re.sub(r"[^\n]", " ", m.group()), t, flags=re.S)


def structs(t):
    """(struct, member, commented offset, line number, array part, line text) of every commented member."""
    s = strip(t)
    depth, d = [0] * (len(s) + 1), 0
    for k, c in enumerate(s):
        depth[k] = d
        d += (c == "{") - (c == "}")
    for m in HEAD.finditer(s):
        ex = s[:m.start()].rstrip()
        if depth[m.start()] != 0 or ex.endswith(">") or ex.endswith("typedef"):
            continue
        k = m.end()
        while k < len(s) and depth[min(k + 1, len(s))] > 0:
            k += 1
        ln = t.count("\n", 0, m.end()) + 1
        pos = m.end()
        base = depth[m.start()] + 1
        for line in t[m.end():k].split("\n"):
            q = MEM.match(line)
            if q and depth[min(pos, len(s))] == base:
                yield m[2], q[1], int(q[3], 16), ln, q[2], line.strip()
            pos += len(line) + 1
            ln += 1


def findings(rows, show_all=False):
    """The rows whose difference is not the constant one of their struct (a view that starts at +N)."""
    d = {}
    for b in rows:
        q = ROW.search(b)
        d.setdefault(q[1], []).append((int(q[2], 16) - int(q[3], 16), b))
    out = []
    for r in d.values():
        good = Counter(x for x, _ in r).most_common(1)[0][0] if len(r) > 1 else None
        out += [b for x, b in r if (x != good or show_all) and not BITFIELD.search(b)]
    return out


def check(path):
    """(path, number of commented members, rows with a difference, compile error text)"""
    import xdk
    path = path.replace("\\", "/")
    with open(path, encoding="utf-8", errors="replace") as f:
        members = list(structs(f.read()))
    rel = os.path.relpath(path, ROOT).replace("\\", "/")
    if not members:
        return rel, 0, [], ""
    case = os.path.join(WORK, re.sub(r"\W", "_", rel) + ".cpp")
    o = ['#include "%s"' % os.path.abspath(path).replace("\\", "/"), "template<int A, int B> struct OffChk_;",
         "template<int A> struct OffChk_<A, A> { char c; };"]
    n0 = len(o)
    for i, (s, m, v, _ln, _arr, _line) in enumerate(members):
        o.append(f"char offchk_{i}[sizeof(OffChk_<(int)(&reinterpret_cast<const volatile char &>((({s} *)0)->{m})), {v}>)];")
    with open(case, "w", encoding="utf-8") as f:
        f.write("\n".join(o) + "\n")
    r = xdk.run("cl", ["/nologo", "/c", "/Zs", "/w", "/D_XBOX", "/DNDEBUG", "/O2", "/arch:SSE", "/Dprivate=public",
                       "/Dprotected=public", f"/I{ROOT}/include", f"/I{ROOT}/harness",
                       f"/I{os.path.dirname(os.path.abspath(path))}", case], capture_output=True, text=True, timeout=200)
    rows, other = [], []
    lines = (r.stdout + r.stderr).splitlines()
    for k, l in enumerate(lines):
        q = re.search(r"\((\d+)\) : (?:fatal )?error (C\d+)", l)
        if not q:
            continue
        i = int(q[1]) - n0 - 1
        z = re.search(r"A=(-?\d+)", "".join(lines[k:k + 6])) if "OffChk_" in l else None
        if os.path.basename(case).lower() in l.lower() and 0 <= i < len(members) and z:
            s, m, v, ln, _arr, line = members[i]
            row = f"{rel}:{ln} {s}::{m} comment {v:#x} real {int(z[1]):#x}   {line[:110]}"
            if row not in rows:
                rows.append(row)
        elif q[2] != "C2466":               # C2466 (array of size 0) only follows a failed offset check
            other.append(l[:200])
    return rel, len(members), rows, "\n".join(other[:3])


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("paths", nargs="*", metavar="path-substr")
    ap.add_argument("--all", action="store_true", help="also the rows of views that start at +N")
    ap.add_argument("--jobs", type=int, default=2)
    ap.add_argument("--out", help="write the rows to this file as well")
    a = ap.parse_args(argv)
    os.makedirs(WORK, exist_ok=True)
    fs = sorted(glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True)
                + glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
                + glob.glob(os.path.join(ROOT, "src", "**", "*.h"), recursive=True))
    fs = [f for f in fs if "_variant_" not in f and (not a.paths or any(q in f.replace("\\", "/") for q in a.paths))]
    total, out = 0, []
    with ThreadPoolExecutor(max(1, a.jobs)) as ex:
        for rel, n, rows, err in ex.map(check, fs):
            total += n
            new = ["WRONG " + b for b in findings(rows, a.all)]
            if err:
                new.append("ERR " + rel + " " + err.replace("\n", " || ")[:330])
            for b in new:
                print(b, flush=True)
            out += new
    print("done", len(fs), "files", total, "members")
    if a.out:
        with open(a.out, "w", encoding="utf-8") as f:
            f.write("\n".join(out) + "\n")
    return 1 if any(b.startswith("WRONG") for b in out) else 0


if __name__ == "__main__":
    sys.exit(main())

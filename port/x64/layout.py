"""The 64-bit build of the PC port: compares the layout of every class and structure of the game, as the 32-bit build has it, with that in
the converted 64-bit source: its size and the offset of each member, as clang reports them (-fdump-record-layouts-simple).

usage: python port/x64/layout.py [--jobs 16] [filter ..]        exit code 1 if one differs; build/port64/layout.tsv lists them

It finds what the source's own CheckSize lines do not cover. Run port/x64/convert.py first: this reads build/port64/x/.
"""
import concurrent.futures
import os
import re
import subprocess
import sys

import convert

X86 = "--target=i686-pc-windows-msvc"
REC = re.compile(r"^Type: (?:struct |class |union )?(.+?)\n.*?^  Size:(\d+)\n.*?^  FieldOffsets: \[([^\]]*)\]", re.M | re.S)


def dump(path, rel, target):
    cmd = convert.compile_cmd(path, rel, "-fsyntax-only", "-Xclang", "-fdump-record-layouts-simple", target=target)
    r = subprocess.run(cmd, env=convert.setup()[0], capture_output=True, timeout=200)
    text = r.stdout.decode("latin-1").replace("\r\n", "\n")
    out = {}
    for block in text.split("*** Dumping AST Record Layout")[1:]:
        m = REC.search(block)
        if m:
            out[m.group(1)] = int(m.group(2)) // 8, tuple(int(x) // 8 for x in m.group(3).split(",") if x.strip())
    return out


def unit(rel):
    new = os.path.join(convert.OUT, "x64", rel)         # what port/x64/build.py compiled last
    if not os.path.exists(new):
        return rel, 0, [("?", "not converted", "")]
    text, _ = convert.preprocess(rel, None, X86)
    old = os.path.join(convert.OUT, "x32", rel)
    os.makedirs(os.path.dirname(old), exist_ok=True)
    with open(old, "w", encoding="latin-1", newline="\n") as f:
        f.write(text)
    ours = set()
    for a, b in convert.project_regions(text):
        ours.update(re.findall(r"\b(?:struct|class|union)\s+(?:__declspec\([^()]*\)\s*)?(\w+)", text[a:b]))
    a, b = dump(old, rel, X86), dump(new, rel, convert.TARGET)
    diff, n = [], 0
    for name in a.keys() & b.keys():
        if name.split("::")[0] not in ours:
            continue
        n += 1
        x, y = a[name], b[name]
        extra = len(y[1]) - len(x[1])
        if y[1][:extra] in ((0,), (0, 4)):
            y = y[0], y[1][extra:]              # __vt32 (and its padding), which the original's list does not name
        if x != y:
            diff.append((name, f"{x[0]:#x} {[hex(o) for o in x[1]][:40]}", f"{y[0]:#x} {[hex(o) for o in y[1]][:40]}"))
    return rel, n, diff


def main():
    args = sys.argv[1:]
    jobs = 16
    if "--jobs" in args:
        i = args.index("--jobs")
        jobs = int(args[i + 1])
        del args[i:i + 2]
    convert.setup()
    convert.portnoasm.write_headers()
    with concurrent.futures.ProcessPoolExecutor(jobs) as ex:
        res = list(ex.map(unit, convert.portbuild.tus(args)))
    bad = {}
    for rel, _, diff in res:
        for name, x, y in diff:
            bad.setdefault((name, x, y), []).append(rel)
    with open(os.path.join(convert.OUT, "layout.tsv"), "w", encoding="utf-8") as f:
        for (name, x, y), rels in sorted(bad.items()):
            f.write(f"{name}\t{len(rels)}\t{rels[0]}\t{x}\t{y}\n")
    print(f"{sum(r[1] for r in res)} layouts in {len(res)} units compared, {len({k[0] for k in bad})} classes differ")
    for (name, x, y), rels in sorted(bad.items())[:30]:
        print(f"  {name} ({len(rels)} units, {rels[0]}): size {x.split()[0]} -> {y.split()[0]}")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()

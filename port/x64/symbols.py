"""64-bit trial of the PC port: what the converted units (port/x64/convert.py --codegen) still need from elsewhere, and how much of it
has an Xbox address in the 32-bit build's generated list (build/port/data/portdata_abs.asm, tools/portdata.py).

usage: python port/x64/symbols.py        -> build/port64/symbols.tsv (kind, name, first unit)
"""
import collections
import concurrent.futures
import glob
import os
import re
import sys

import convert
import ir32

NAME = r'@("(?:[^"]*)"|[\w.$?@]+)'
DECL = re.compile(rf"^{NAME} = (.*)$|^(declare|define) [^@]*{NAME}\(", re.M)


def address_list():
    """{ir32.key() of a variable: Xbox address}"""
    path = os.path.join(convert.ROOT, "build", "port", "data", "portdata_abs.asm")
    if not os.path.exists(path):        # a worktree without a 32-bit build of its own: the main checkout's
        path = os.path.join(convert.portbuild.repo_paths.INPUT_ROOT, "build", "port", "data", "portdata_abs.asm")
    out = {}
    for m in re.finditer(r"^(\S+) EQU 0([0-9A-F]+)h", open(path, encoding="latin-1").read(), re.M):
        name, va = m.group(1), int(m.group(2), 16)
        k = ir32.key(name[1:] if name.startswith("_") else name)
        if out.setdefault(k, va) != va:
            raise SystemExit(f"{name}: two addresses, {out[k]:#x} and {va:#x}")
    return out


def scan(path):
    text = open(path, encoding="utf-8", errors="surrogateescape").read()
    need, have = {}, set()
    for m in DECL.finditer(text):
        if m.group(1):
            name, rest = m.group(1).strip('"'), m.group(2)
            if re.match(r"(?:\w+ )*?(?:external|extern_weak)\b", rest):
                need[name] = "data"
            else:
                have.add(name)
        elif m.group(3) == "declare":
            need[m.group(4).strip('"')] = "code"
        else:
            have.add(m.group(4).strip('"'))
    return os.path.relpath(path, os.path.join(convert.OUT, "x")), need, have


def main():
    files = glob.glob(os.path.join(convert.OUT, "x", "**", "*.ll"), recursive=True)
    need, have = {}, set()
    with concurrent.futures.ProcessPoolExecutor(12) as ex:
        for rel, n, h in ex.map(scan, files, chunksize=8):
            have |= h
            for k, v in n.items():
                need.setdefault(k, (v, rel))
    known = address_list()
    rows = collections.defaultdict(list)
    for k, (kind, rel) in sorted(need.items()):
        if k in have or k.startswith("llvm."):
            continue
        rows["address" if kind == "data" and ir32.key(k) in known else kind].append((k, rel))
    with open(os.path.join(convert.OUT, "symbols.tsv"), "w", encoding="utf-8", errors="replace") as f:
        for kind, items in rows.items():
            f.writelines(f"{kind}\t{k}\t{rel}\n" for k, rel in items)
    both = [k for k in have if ir32.key(k) in known]
    print(f"{len(files)} units; {len(known)} names with an address")
    print(f"needed from elsewhere: {len(rows['address'])} variables with an address, {len(rows['data'])} variables without, {len(rows['code'])} functions")
    print(f"defined by a unit although they have an address: {len(both)}; e.g. {both[:4]}")
    for kind in ("data", "code"):
        print(kind + ":", ", ".join(k for k, _ in rows[kind][:: max(1, len(rows[kind]) // 25)])[:1800])


if __name__ == "__main__":
    sys.exit(main())

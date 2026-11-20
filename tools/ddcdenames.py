"""Give raw `D_<addr>` names from the decompdecomp project back their names here.

The decompdecomp harness links with /FORCE:UNRESOLVED, so its agents wrote globals and float constants as
undefined `extern "C" T D_<addr>;` declarations (D_003B16E0 for 0.0f, D_004D532C for g_textBank). This repo needs
real names: they read as code, and the final link has to resolve them. Per D_ name in a TU's source:

  named  a global declared here at exactly that address with the same type: every use in the TU's source and
         harness files is renamed to it; the D_ declaration becomes ours (`extern T name;  // 0x..`) or goes, when
         a header the file includes already declares the name;
  float  an .rdata float constant with no name: the uses in the source become the literal (`--floats literal`,
         the default) or a house-style `g_k<addr>` constant (`--floats kname`: the same memory load as the D_ one,
         for a TU whose match a literal changes);
  left   anything else (an address inside a struct, an unnamed global): reported, not touched.

    python tools/ddcdenames.py --tus build/ddcimport_tus_dirty.txt [--floats literal|kname] [--apply]

Judge the result with tools/progress.py: a TU is ready when no D_ name is left in src/<tu>.cpp and it keeps its
matches. Report: build/reports/ddcdenames.json.
"""
from __future__ import annotations

import argparse
import collections
import glob
import json
import os
import re
import struct
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import datadefs  # noqa: E402
from xbe import Xbe  # noqa: E402
from xbedata import read  # noqa: E402

D_USE = re.compile(r"\bD_([0-9A-F]{8})\b")
D_DECL = re.compile(r'^[ \t]*extern[ \t]+(?:"C"[ \t]+)?(?P<spec>[^;{}()]*?)[ \t]*(?P<ptr>[*& \t]*)\bD_(?P<a>[0-9A-F]{8})\b'
                    r'[ \t]*(?P<arr>\[[^\]]*\])?[ \t]*;[^\n]*\n?', re.M)


MULTI_DECL = re.compile(r'^[ \t]*extern[ \t]+(?:"C"[ \t]+)?(?P<spec>[A-Za-z_][A-Za-z0-9_ ]*?)[ \t]+'
                        r'(?P<list>D_[0-9A-F]{8}(?:[ \t]*,[ \t]*D_[0-9A-F]{8})+)[ \t]*;[^\n]*\n?', re.M)


def split_multi(text: str) -> str:
    """`extern "C" int D_a, D_b;` -> one declaration per line, so each can be renamed or dropped on its own."""
    def one(m):
        names = [n.strip() for n in m.group("list").split(",")]
        return "".join(f'extern "C" {m.group("spec")} {n};\n' for n in names)
    return MULTI_DECL.sub(one, text)


def norm_type(spec: str, ptr: str, arr: str | None) -> str:
    spec = re.sub(r"\bconst\b", "", spec)   # `const float` here and `float` there name the same object
    s = " ".join(spec.replace("struct ", "").replace("class ", "").split())
    return f"{s}{ptr.replace(' ', '').replace(chr(9), '')}{'[]' if arr is not None else ''}"


def our_type(d: dict) -> str:
    decl = d["decl"]
    ident = re.findall(r"[A-Za-z_][A-Za-z0-9_:]*", decl)
    stars = decl.split(ident[0])[0] if ident else ""
    return norm_type(d["spec"], stars, "[]" if "[" in decl else None)


def literal(v: float) -> str:
    if v == 0.0:
        return "0.0f" if not str(v).startswith("-") else "(-0.0f)"
    for p in range(1, 10):
        s = f"{v:.{p}g}"
        if struct.unpack("<f", struct.pack("<f", float(s)))[0] == v:
            break
    if "e" not in s and "." not in s:
        s += ".0"
    s += "f"
    return f"({s})" if s.startswith("-") else s


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--tus", required=True, help="file of TUs, one `<subsystem>/<name>` per line")
    ap.add_argument("--floats", choices=("literal", "kname"), default="literal")
    ap.add_argument("--apply", action="store_true")
    args = ap.parse_args()
    tus = [t.strip() for t in open(args.tus, encoding="utf-8") if t.strip()]
    decls = datadefs.declarations()
    amap = datadefs.data_address_map()
    by_addr = collections.defaultdict(list)
    for n, a in amap.items():
        if not n.startswith("D_") and n in decls:
            by_addr[a].append(n)
    x = Xbe(repo_paths.orig("default.xbe"))
    report = {}
    for tu in tus:
        src = os.path.join(ROOT, "src", tu + ".cpp")
        files = [src] + sorted(glob.glob(os.path.join(ROOT, "harness", tu + ".*")))
        texts = {f: split_multi(open(f, encoding="utf-8", errors="replace").read()) for f in files}
        s = texts[src]
        dtype = {}
        for f in files:
            for m in D_DECL.finditer(texts[f]):
                dtype.setdefault(m.group("a"), norm_type(m.group("spec"), m.group("ptr"), m.group("arr")))
        visible = set()
        for h in datadefs.includes_closure(src):
            for n, ds in decls.items():
                if any(d["file"] == os.path.relpath(h, ROOT).replace(os.sep, "/") for d in ds):
                    visible.add(n)
        rep = {"named": {}, "float": {}, "left": {}}
        for a in sorted(set(D_USE.findall(s))):
            va, t = int(a, 16), dtype.get(a, "?")
            pick = [n for n in by_addr.get(va, []) if any(our_type(d) == t for d in decls[n])]
            if pick:
                name = sorted(pick, key=lambda n: (n.startswith("g_k"), len(n)))[0]
                d = next(d for d in decls[name] if our_type(d) == t)
                ours = f"extern {d['spec']} {d['decl']};  // 0x{va:08X}\n"
                for f in files:
                    txt = texts[f]
                    first = [True]

                    def redecl(m, name=name, ours=ours, f=f):
                        if m.group("a") != a:
                            return m.group(0)
                        if f != src or name in visible or not first[0]:
                            return ""
                        first[0] = False
                        return ours
                    txt = D_DECL.sub(redecl, txt)
                    texts[f] = re.sub(r"\bD_" + a + r"\b", name, txt)
                rep["named"][f"D_{a}"] = name
                continue
            raw, sec = read(x, va, 4)
            if sec == ".rdata" and t == "float" and not re.search(r"&\s*D_" + a + r"\b", s):
                v = struct.unpack("<f", raw)[0]
                if args.floats == "literal":
                    texts[src] = D_DECL.sub(lambda m: "" if m.group("a") == a else m.group(0), texts[src])
                    texts[src] = re.sub(r"\bD_" + a + r"\b", literal(v), texts[src])
                    rep["float"][f"D_{a}"] = literal(v)
                else:
                    name = f"g_k{va:06X}"
                    ours = f"extern const float {name};  // 0x{va:08X} ({literal(v).strip('()')})\n"
                    for f in files:
                        first = [True]

                        def kdecl(m, f=f, ours=ours):
                            if m.group("a") != a:
                                return m.group(0)
                            if f != src or name in visible or not first[0]:
                                return ""
                            first[0] = False
                            return ours
                        txt = D_DECL.sub(kdecl, texts[f])
                        texts[f] = re.sub(r"\bD_" + a + r"\b", name, txt)
                    rep["float"][f"D_{a}"] = name
                continue
            rep["left"][f"D_{a}"] = t
        rep["remaining_in_src"] = sorted(set(D_USE.findall(texts[src])))
        report[tu] = rep
        if args.apply:
            for f in files:
                if texts[f] != open(f, encoding="utf-8", errors="replace").read():
                    raw_old = open(f, "rb").read()
                    out = texts[f].replace("\r\n", "\n")
                    if b"\r\n" in raw_old:
                        out = out.replace("\n", "\r\n")
                    open(f, "wb").write(out.encode("utf-8"))
        print(f"{tu:45s} named {len(rep['named']):3d}  float {len(rep['float']):3d}  left {len(rep['left']):3d}"
              f"{'  CLEAN' if not rep['remaining_in_src'] else ''}")
    path = os.path.join(ROOT, "build", "reports", "ddcdenames.json")
    json.dump(report, open(path, "w"), indent=1)
    clean = [t for t, r in report.items() if not r["remaining_in_src"]]
    print(f"{len(clean)} of {len(report)} TUs have no D_ name left in their source (report: {path})")
    if not args.apply:
        print("(report only: --apply writes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

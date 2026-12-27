"""Keep RenderWare's tables in step with its source (rwn1): config/renderware_functions.csv, renderware_audio_functions.csv and the two _data.csv.

usage: python tools/rwnames.py            what in the tables differs from src/renderware/ (exit code 1 if anything does); writes nothing
       python tools/rwnames.py --write    write the four tables
       python tools/rwnames.py --symbols  functions and variables that config/symbols.csv calls something else than the source, and which
                                          folders outside RenderWare use the old name (such a row can only be renamed together with its users)

Since every function of RenderWare has source, the source is what the tables follow: file and name come from the `// FUNCTION: 0x..` lines, the
size from the compiled function (it matches, so it is the game's), the data ranges from where tools/rwlink.py finds each object's sections.
The first maps, from before there was source, were made by scripts of their own; this replaces them.

confidence is about the NAME, not about the code (all of it matches):
  exact   RenderWare 3.7 (build/rw37, not tracked) defines a function of this name
  high    the name occurs there, but only in a declaration, a call or a comment
  guess   the name is ours, made from what the function does, or public RenderWare knowledge
Without that folder a row whose name has not changed keeps its confidence and a new name becomes a guess. All of audio is a guess: there is no
other source for it and the XBE has no names.
"""
import argparse
import csv
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import rwmatch  # noqa: E402

ROOT = repo_paths.ROOT
RW37 = os.path.join(ROOT, "build", "rw37")
FHEAD, DHEAD = "address size file name confidence evidence".split(), "file section first last count note".split()
ABOUT_CODE = re.compile(r"Ghidra splits|entry of the standard function table|a callback behind")        # parts of `evidence` that are kept
ABOUT_NAME = re.compile(r"public API|identified from its callers")                                    # kept as long as the name is the same
USERS = ("src", "include", "harness", "tools", "port", "config")


def rw37_names(folder=RW37):
    """({functions defined in RenderWare 3.7}, {every identifier in it}), or (None, None) if it is not here"""
    defined, words = set(), set()
    for p in glob.glob(os.path.join(folder, "**", "*.[ch]*"), recursive=True):
        text = open(p, encoding="utf-8", errors="replace").read()
        words.update(re.findall(r"[A-Za-z_]\w+", text))
        defined.update(re.findall(r"(?m)^[A-Za-z_][^;{}()#=]*?\b(\w+)\s*\([^;{}]*\)\s*\{", text))
    return (defined, words) if words else (None, None)


def grade(name, audio, defined, words, old):
    """(confidence, where the name comes from)"""
    if audio:
        return "guess", "name made up from the role"
    if defined is None:
        if old and old["name"] == name and old["confidence"] in ("exact", "high", "guess"):
            return old["confidence"], old["evidence"].split("; ")[0]
        return "guess", "name not looked up in RenderWare 3.7"
    if name in defined:
        return "exact", "name known from RenderWare 3.7"
    if name in words:
        return "high", "name occurs in RenderWare 3.7"
    return "guess", "name made up from the role or public knowledge; not known from RenderWare 3.7"


def function_rows(found, old, symbols, rw37):
    """rows of one function table. found: [(address, size, file, name)], old: {address: row}, symbols: {address: name} of config/symbols.csv"""
    rows = []
    for va, size, file, name in sorted(found):
        o = old.get(va)
        conf, why = grade(name, file.startswith("audio/"), *rw37, o)
        why = [why] + [p for p in (o["evidence"].split("; ") if o else []) if p != why and
                       (ABOUT_CODE.search(p) or o["name"] == name and ABOUT_NAME.search(p))]
        if symbols.get(va, name) != name:
            why.append(symbols[va] + " in config/symbols.csv")
        rows.append([f"0x{va:08X}", str(size), file, name, conf, "; ".join(why)])
    return rows


def data_rows(placed):
    """rows of one data table: the run of each section of each object, and the span of its public variables without a start value (commons)"""
    rows = []
    for p in placed:
        for g in (".bss", ".data", ".rdata"):
            if g in p.runs:
                a, b = p.runs[g]
                n = sum(len(p.members(i)) for i, va in p.at.items() if p.obj.secs[i - 1]["name"] == g and a <= va < b and i not in p.apart)
                rows.append([p.rel, g, f"0x{a:08X}", f"0x{b - 1:08X}", str(n), "the object's section, first to last byte"])
        c = [(d["at"][0], d["size"]) for d in p.f.data if d["how"] == "common" and len(d["at"]) == 1]
        if c:
            rows.append([p.rel, "common", f"0x{min(c)[0]:08X}", f"0x{max(v + s for v, s in c) - 1:08X}", str(len(c)),
                         "public variables without a start value that this file names; other files' stand between them"])
    return rows


def symbol_rows():
    with open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8") as f:
        return [(int(r["address"], 16), r["name"], r["kind"]) for r in csv.DictReader(f)]


def build():
    """{table: (header, rows)} as the source has it now"""
    import rwlink
    placed = rwlink.load()
    bad = [f"{p.rel}: {r['va']:#x} {r['name']}" for p in placed for r in p.f.results if not r["ok"]]
    if bad:
        sys.exit("not every function matches; the tables stay as they are: " + ", ".join(bad[:5]))
    old = {int(r["address"], 16): r for r in rwmatch.table()}
    symbols = {va: n for va, n, k in symbol_rows() if k in ("func", "function")}
    found = [(r["va"], r["size"], p.rel, r["name"]) for p in placed for r in p.f.results]
    rw37, out = rw37_names(), {}
    for half, name in ((False, "renderware"), (True, "renderware_audio")):
        out[name + "_functions.csv"] = FHEAD, function_rows([f for f in found if f[2].startswith("audio/") == half], old, symbols, rw37)
        out[name + "_data.csv"] = DHEAD, data_rows([p for p in placed if p.audio == half])
    return out


def differences(old, new):
    """lines for the rows (lists of texts) of two tables that are not the same; the first column (for data the first two) names a row"""
    n = 2 if new and new[0] and not new[0][0].startswith("0x") else 1
    a, b = {tuple(r[:n]): r for r in old}, {tuple(r[:n]): r for r in new}
    return ["- " + ",".join(a[k]) for k in a if k not in b] + ["+ " + ",".join(b[k]) for k in b if k not in a] + \
        ["  " + " ".join(k) + ": " + "; ".join(f"{x} -> {y}" for x, y in zip(a[k][n:], b[k][n:]) if x != y) for k in b if k in a and a[k] != b[k]]


def users(names):
    """{name: {folder: number of files}} outside RenderWare's own files and the tables of names"""
    out = {}
    for top in USERS:
        for p in glob.glob(os.path.join(ROOT, top, "**", "*.*"), recursive=True):
            q = os.path.relpath(p, ROOT).replace("\\", "/")
            if "/renderware/" in q or "__pycache__" in q or q == "config/symbols.csv" or q.startswith("config/renderware_") or not os.path.isfile(p):
                continue
            if q.endswith((".cpp", ".c", ".h", ".inc", ".py", ".csv", ".txt")):
                for w in names & set(re.findall(r"\w+", open(p, encoding="utf-8", errors="replace").read())):
                    out.setdefault(w, {}).setdefault(top, []).append(q)
    return out


def contradictions(ours, rows):
    """[(address, symbols.csv's name, [our names])] ours: {address: {names}}"""
    return [(va, n, sorted(ours[va])) for va, n, k in rows if va in ours and k != "label" and n not in ours[va]]


def print_symbols():
    ours = {}
    for f in rwmatch.sources() + glob.glob(os.path.join(rwmatch.INC, "renderware", "**", "*.h"), recursive=True):
        for kind, va, name, _l, _n in rwmatch.annotations(f):
            if kind != "EXTERN" and name:
                ours.setdefault(va, set()).add(name)
    L = contradictions(ours, symbol_rows())
    use = users({n for _va, n, _o in L})
    for va, n, o in L:
        print(f"0x{va:08X}\t{n}\t{' '.join(o)}\t" + (" ".join(f"{t}:{len(q)}" for t, q in use[n].items()) if n in use else "free"))
    print(f"{len(L)} names, {sum(n not in use for _v, n, _o in L)} of them used nowhere")


def main(argv=None):
    ap = argparse.ArgumentParser(usage=__doc__)
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--symbols", action="store_true")
    a = ap.parse_args(argv)
    if a.symbols:
        return print_symbols()
    n = 0
    for t, (head, rows) in build().items():
        p = os.path.join(ROOT, "config", t)
        with open(p, encoding="utf-8", newline="") as f:
            L = differences(list(csv.reader(f))[1:], rows)
        n += len(L)
        print(f"config/{t}: {len(rows)} rows, {len(L)} differ" + (", written" if a.write and L else ""))
        print("\n".join(L))
        if a.write and L:
            with open(p, "w", newline="", encoding="utf-8") as f:
                csv.writer(f, lineterminator="\n").writerows([head] + rows)
    return 1 if n and not a.write else 0


if __name__ == "__main__":
    sys.exit(main())

"""Classify harness-MATCH functions that differ in the final link (esc55 classifier, committed in p572).

usage: python tools/finalclass.py [--dir build/finallink_m1] [--out build/reports/finalclass.tsv] [--rebuild-cg]

Needs the output of `python tools/finallink.py --out DIR` + `python tools/finaldiff.py --dir DIR` (DIR/finaldiff.json,
traps.csv, aliases.csv, src_va.csv, blobs/*.obj, default.xbe).

For every function whose harness result is MATCH but whose final-link state is `differs`:
  A  a direct caller or callee (original call graph) is carried-over original code: a blob function, a src function
     that is not emitted (MVP-only draft / inlined away), a trap, or a function some blob *code* object references by
     name (`_f_<va>` inside g_*.obj / code_*.obj: its convention is forced by the blob's call), or the function itself
     is such a blob-referenced one. The boundary neighbours are listed. Since esc64 only a REL32 *call* from a
     g_* game blob or the xcu_init blob counts; addresses taken by them and every RW/EA/XHV reference are the
     original's own boundary (see blob_kinds).
  Aw weak: the only boundary neighbours are callers whose own entry is forced by a blob call.
  B  context complete: every neighbour is compiled from src. The first differing instruction (original vs our link,
     numbers masked) is listed; `nm=` marks neighbours that are not harness MATCH, `diffnb=` neighbours whose own
     link state is `differs` (a B function can differ only because a callee does: fix the root first).
  B0 a B function none of whose neighbours differs in the link: the cause is in the function or its own call sites.
Output: TSV (va, name, tu, bytes, class, neighbours|first diff). Counts and bytes are printed.
The original call graph is cached in build/finalclass_cg.json (delete or --rebuild-cg to refresh).
"""
import argparse, collections, csv, glob, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import capstone  # noqa: E402
import harness  # noqa: E402
import hotlist  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = hotlist.ROOT
G = hotlist.GAME
NUM = re.compile(r"0x[0-9a-f]+|\b\d+\b")


def callgraph(rebuild):
    path = os.path.join(ROOT, "build", "finalclass_cg.json")
    if os.path.exists(path) and not rebuild:
        return {int(k): set(v) for k, v in json.load(open(path)).items()}
    orig = Xbe(repo_paths.orig("default.xbe"))
    starts = [s for s in harness.original_function_starts() if G[0] <= s < G[1]]
    cg = {}
    for i, s in enumerate(starts):
        e = starts[i + 1] if i + 1 < len(starts) else G[1]
        out = set()
        for ins in harness.func_insns(orig.read_va(s, e - s + 64), s, e):
            if ins.mnemonic in ("call", "jmp") and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
                t = ins.operands[0].imm
                if G[0] <= t < G[1] and not s <= t < e:
                    out.add(t)
        cg[s] = out
    json.dump({k: sorted(v) for k, v in cg.items()}, open(path, "w"))
    return cg


def coff_reloc_kinds(path):
    """{symbol: set('rel32' | 'dir32' | ...)} of the relocations in one COFF object's code sections."""
    d = open(path, "rb").read()
    _m, nsec, _ts, symptr, nsym, opt, _ch = struct.unpack_from("<HHIIIHH", d, 0)
    strtab = symptr + nsym * 18

    def symname(i):
        raw = d[symptr + i * 18:symptr + i * 18 + 8]
        if raw[:4] == b"\0\0\0\0":
            so = strtab + struct.unpack_from("<I", raw, 4)[0]
            return d[so:d.index(b"\0", so)].decode("latin-1")
        return raw.rstrip(b"\0").decode("latin-1")

    out = collections.defaultdict(set)
    for s in range(nsec):
        o = 20 + opt + s * 40
        if not struct.unpack_from("<I", d, o + 36)[0] & 0x20:      # IMAGE_SCN_CNT_CODE
            continue
        relptr, nrel = struct.unpack_from("<I", d, o + 24)[0], struct.unpack_from("<H", d, o + 32)[0]
        for k in range(nrel):
            _va, si, ty = struct.unpack_from("<IIH", d, relptr + k * 10)
            out[symname(si)].add({0x14: "rel32", 6: "dir32"}.get(ty, hex(ty)))
    return out


def blob_kinds(d):
    """{va: set(kind)}: which blob objects name _f_<va> (gamecode g_*, code code_*, init xcu*, else data).

    esc64: only a *call* (REL32) from carried-over LTCG code (a g_* game blob or the xcu_init initialiser blob) forces
    a convention the original did not have: kinds 'gamecode' / 'init'. An address taken by that code (DIR32,
    'gamecode-addr' / 'init-addr') was taken in the original too, so the function had the standard convention there
    as well; RenderWare/EA/XHV ('code') were not LTCG in the original either, so their references, calls included,
    are the original's own boundary. Those kinds are reported but do not make a function boundary-affected."""
    refs = collections.defaultdict(set)
    # pass 1 of finallink writes a g_<va>.obj for every function src does not annotate (DISABLED-FUNCTION drafts
    # too); the final pass links only blob_funcs.csv's, so a stale pass-1 object must not count
    linked = {int(r["va"], 16) for r in csv.DictReader(open(os.path.join(d, "blob_funcs.csv")))}
    for o in glob.glob(os.path.join(d, "blobs", "*.obj")):
        b = os.path.basename(o)
        if b.startswith("g_") and int(b[2:8], 16) not in linked:
            continue
        kind = "gamecode" if b.startswith("g_") else "code" if b.startswith("code_") else "init" if b.startswith("xcu") else "data"
        if kind in ("gamecode", "init"):
            for sym, ks in coff_reloc_kinds(o).items():
                m = re.fullmatch(r"_f_([0-9a-f]{8})", sym)
                if m:
                    refs[int(m.group(1), 16)].add(kind if "rel32" in ks else kind + "-addr")
            continue
        for m in set(re.findall(rb"_f_([0-9a-f]{8})", open(o, "rb").read())):
            refs[int(m, 16)].add(kind)
    return refs


def first_diff(orig, ours, r):
    if not r.get("ours"):
        return "no-our-copy"
    o, n = int(r["va"], 16), int(r["ours"], 16)
    a = harness.func_insns(orig.read_va(o, r["size"] + 16), o, o + r["size"])
    b = harness.func_insns(ours.read_va(n, (r.get("our_size") or r["size"]) + 16), n, n + (r.get("our_size") or r["size"]))
    for i, (x, y) in enumerate(zip(a, b)):
        sx, sy = NUM.sub("N", f"{x.mnemonic} {x.op_str}"), NUM.sub("N", f"{y.mnemonic} {y.op_str}")
        if sx != sy:
            return f"#{i}+{x.address - o:#x}: orig `{x.mnemonic} {x.op_str}` ours `{y.mnemonic} {y.op_str}`"
    return f"length {len(a)} vs {len(b)} insns" if len(a) != len(b) else "operands only"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dir", default="build/finallink_m1")
    ap.add_argument("--out", default="build/reports/finalclass.tsv")
    ap.add_argument("--rebuild-cg", action="store_true")
    a = ap.parse_args()
    d = os.path.join(ROOT, a.dir) if not os.path.isabs(a.dir) else a.dir
    fd = json.load(open(os.path.join(d, "finaldiff.json")))
    rows = {int(r["va"], 16): r for r in fd["rows"]}
    callees = callgraph(a.rebuild_cg)
    callers = collections.defaultdict(set)
    for s, cs in callees.items():
        for c in cs:
            callers[c].add(s)
    trapva = {int(t["va"], 16) for t in csv.DictReader(open(os.path.join(d, "traps.csv"))) if t["va"]}
    srcsym = {r["symbol"]: int(r["va"], 16) for r in csv.DictReader(open(os.path.join(d, "src_va.csv")))}
    kinds = blob_kinds(d)
    blobref, initref = set(), set()
    for al in csv.DictReader(open(os.path.join(d, "aliases.csv"))):
        if al["how"] == "src" and al["target"] in srcsym and al["symbol"].startswith("_f_"):
            k = kinds.get(int(al["symbol"][3:], 16), set())
            if "gamecode" in k:
                blobref.add(srcsym[al["target"]])
            elif "init" in k:       # named only by the carried-over .CRT$XCU initialiser blob (constructors)
                initref.add(srcsym[al["target"]])

    def bad(v):
        if v in blobref:
            return "blob-code-calls"
        if v in initref:
            return "init-blob-calls"
        r = rows.get(v)
        if r is None:
            return "nofunc"
        if r["kind"] != "src":
            return "blob"
        if r["state"] == "not emitted":
            return "not-emitted"
        if v in trapva:
            return "trap"
        return None

    orig = Xbe(repo_paths.orig("default.xbe"))
    ours = Xbe(os.path.join(d, "default.xbe"))
    srcfile = {}
    try:
        for f, m in json.load(open(os.path.join(ROOT, "build", "ltcgfull", "ltcgfull.json")))["files"].items():
            for va in m:
                srcfile[int(va, 16)] = f
    except Exception:
        pass
    out, cnt = [], collections.Counter()
    for v, r in sorted(rows.items()):
        if r["harness"] != "MATCH" or r["state"] != "differs":
            continue
        nb = (callees.get(v, set()) | callers.get(v, set())) - {v}
        why = {n: bad(n) for n in nb if bad(n)}
        # esc64: a *caller* whose own entry convention is forced by a blob call still calls this function from LTCG
        # code, so this function's convention is not forced by it ("weak", class Aw); a forced callee changes this
        # function's call site, a forced self its entry
        weak = {n for n, w in why.items() if w in ("blob-code-calls", "init-blob-calls")
                and n not in callees.get(v, set())}
        if v in blobref:
            why[v] = "self-called-by-blob-code"
        elif v in initref:
            why[v] = "self-called-by-init-blob"
        for n in weak:
            why[n] = "caller-" + why[n]
        if why and len(weak) == len(why):
            cls, info = "Aw", " ".join(f"{k:#x}:{w}" for k, w in sorted(why.items()))
        elif why:
            cls, info = "A", " ".join(f"{k:#x}:{w}" for k, w in sorted(why.items()))
        else:
            cls = "B"
            nm = [n for n in nb if rows.get(n, {}).get("harness") != "MATCH"]
            dn = [n for n in nb if rows.get(n, {}).get("state") == "differs"]
            if not dn:
                cls = "B0"      # root: no neighbour differs in the link either, so the cause is in this function
            info = first_diff(orig, ours, r) + (" nm=" + ",".join(f"{n:#x}" for n in sorted(nm)) if nm else "") \
                + (" diffnb=" + ",".join(f"{n:#x}" for n in sorted(dn)) if dn else "")
        cnt[cls] += 1
        cnt[cls + "_bytes"] += r["size"]
        out.append((f"{v:#x}", r["name"], os.path.basename(srcfile.get(v, "?")), r["size"], cls, info))
    os.makedirs(os.path.dirname(os.path.join(ROOT, a.out)), exist_ok=True)
    with open(os.path.join(ROOT, a.out), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["va", "name", "tu", "bytes", "class", "neighbours_or_first_diff"])
        w.writerows(sorted(out, key=lambda x: (x[4], x[3])))
    print(f"A boundary-affected: {cnt['A']} fns {cnt['A_bytes']} bytes")
    print(f"Aw weak (only a caller is blob-called): {cnt['Aw']} fns {cnt['Aw_bytes']} bytes")
    print(f"B context-complete : {cnt['B'] + cnt['B0']} fns {cnt['B_bytes'] + cnt['B0_bytes']} bytes"
          f"  (of which B0 roots, no differing neighbour: {cnt['B0']} fns {cnt['B0_bytes']} bytes)")
    print("wrote", a.out)


if __name__ == "__main__":
    main()

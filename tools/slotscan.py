"""slotscan.py (esc668): NONMATCHING functions whose harness diff is (nearly) stack-slot rows only: leads for esc667
rule 1 (an address-taken local frees its slot at the end of its scope). Reads the last harness builds, no compile.
Columns: score, va, src:line, slot rows, other rows (kinds), game frame vs ours (sub esp), named CVec2/CVec4/CMatrix
locals in the body, how many of them are passed by address or bound to a call argument by name.
usage: python tools/slotscan.py [--all] [--min-share 0.8] [tu-substr ..]  -> build/reports/slotscan.tsv"""
import collections
import json
import os
import re
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)
sys.path.insert(0, TOOLS)
import storescan  # noqa: E402
import harness, datacheck, repo_paths, fieldcheck  # noqa: E401,E402
from xbe import Xbe  # noqa: E402

args = [a for a in sys.argv[1:] if not a.startswith("--")]
allf = "--all" in sys.argv
share = float(sys.argv[sys.argv.index("--min-share") + 1]) if "--min-share" in sys.argv else 0.8
if "--min-share" in sys.argv:
    args = [a for a in args if a != sys.argv[sys.argv.index("--min-share") + 1]]
low = set()
lp = os.path.join(ROOT, "build", "lowprio_tus.txt")
if not allf and os.path.exists(lp):
    low = {l.strip().replace("src/", "").replace("/", "\\") for l in open(lp) if l.strip()}
scores = storescan.load_scores()
led = json.load(open(os.path.join(ROOT, "build", "progress.json")))
tus = led.get("files") or led
orig = Xbe(repo_paths.orig("default.xbe"))
orig_img = (orig.base, orig.base + orig.hdr["size_image"])
starts = harness.original_function_starts()
DECL = re.compile(r"^\s*(?:const\s+)?(CVec2|CVec4|CMatrix|RwV3d|RwV2d)\s+([A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*)\s*(?:;|=|\()", re.M)


def frame(insns):
    for i in insns[:14]:
        t = "%s %s" % (i.mnemonic, i.op_str)
        m = re.match(r"sub esp, (0x[0-9a-f]+|\d+)$", t)
        if m:
            return int(m.group(1), 0)
    return 0


out = []
for rel, entry in sorted(tus.items()):
    if not isinstance(entry, dict) or "results" not in entry or rel in low:
        continue
    relf = rel.replace("\\", "/")
    if args and not any(f in relf for f in args):
        continue
    bad = {int(k, 16) for k, v in entry["results"].items() if v not in ("MATCH", "symbol not found")}
    if not bad:
        continue
    outdir = os.path.join(ROOT, "build", "harness",
                          "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
    dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
    if not os.path.exists(dll):
        continue
    try:
        _files, targets = datacheck.tu_targets(rel)
    except Exception:
        continue
    syms = harness.map_symbols(mapf)
    new_starts = sorted(set(syms.values()))
    _, tva, text = harness.pe_text(dll)
    new_img = (0x10000000, 0x11000000)
    src_lines = None
    for va_s, name in targets:
        va = int(va_s, 16)
        if va not in bad:
            continue
        sva = fieldcheck.resolve_symbol(name, syms)
        if sva is None:
            continue
        o, n = fieldcheck.function_pair(orig, va, starts, text, tva, syms, new_starts, sva)
        if not o or not n or len(o) > 1500:
            continue
        o_lo, o_hi = o[0].address, o[-1].address + o[-1].size
        n_lo, n_hi = n[0].address, n[-1].address + n[-1].size
        rows = harness.diff_rows(o, n, [harness.text(i, o_lo, o_hi) for i in o],
                                 [harness.text(i, n_lo, n_hi) for i in n], orig_img, new_img)
        kinds = collections.Counter(r[0] for r in rows if r[0] != " ")
        tot = sum(kinds.values())
        ns = kinds.get("s", 0)
        # jump displacements / frame size ride along with slot differences
        soft = ns + kinds.get("i", 0)
        if ns < 2 or soft < share * tot:
            continue
        if src_lines is None:
            src_lines = open(os.path.join(ROOT, "src", rel), encoding="utf-8", errors="replace").read().split("\n")
        line, body = storescan.body_of(src_lines, va)
        if isinstance(body, list):
            body = "\n".join(body)
        names = []
        for m in DECL.finditer(body):
            names += [x.strip() for x in m.group(2).split(",")]
        taken = [x for x in names if re.search(r"&\s*%s\b|[(,]\s*%s\s*[,)]" % (x, x), body)]
        out.append((scores.get(va, -1), va, relf, line, ns, dict(kinds), frame(o), frame(n), len(names),
                    " ".join(taken[:10])))
out.sort(key=lambda r: (r[0] if r[0] >= 0 else 9999))
path = os.path.join(ROOT, "build", "reports", "slotscan.tsv")
with open(path, "w", encoding="utf-8") as fh:
    fh.write("score\tva\tsrc\tslot_rows\tkinds\tframe_game\tframe_ours\tvec_locals\ttaken\n")
    for r in out:
        fh.write("%d\t0x%X\t%s:%s\t%d\t%s\t0x%x\t0x%x\t%d\t%s\n" % r)
print("%d rows -> %s" % (len(out), path))

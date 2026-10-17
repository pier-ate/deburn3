"""mixconv: src targets whose ORIGINAL calling convention mixes register and stack parameters and differs from
the one our last harness build gave them: the candidate list for the esc224 parameter-order rule.

For every `// FUNCTION: 0x<va>` target of every src TU that has a progress.py harness build
(build/harness/src__<tu>/case.dll + case.map; run progress.py first, this tool never builds), it runs
convprobe.analyse on the original and on our build and keeps the targets whose original convention has both
register inputs and stack-argument slots, and whose register set, ret or slots differ from ours. Each row gives
the NONMATCHING score (harness.score, same as `harness.py --score`), the game's register map next to ours, the
current declaration order (CONV_STACK params marked), and a suggestion per the esc224 rule
(docs/research/ltcg-matching.md "esc224"):

  all stack params first, register params after, the EAX one last; with the register params declared after the
  stack params the LATER-declared scratch param takes the LOWER register (declare EDX, then ECX, then EAX).

The suggestion names the shape (stack count, register declaration order); which declared parameter is which
register is not recoverable from the machine code, so `template` just puts the first S of the current order on
the stack and the rest in the register slots. Score the real permutations with a knob macro (esc224).

Classes (the esc224 candidate classes):
  scratch   same number of register params, different registers (game EAX/ECX, ours ECX/EDX...): try the order
  short     game has more register params than ours and ours one stack slot extra: try register params last
  saved     callee-saved swap (ESI/EDI/EBX): follows R3's reverse order already; rarely a declaration cause
  other     anything else (extra/missing slots, ret differs)
`tried` = the NONMATCHING note mentions esc224 or a parameter/declaration-order attempt, so batches skip it.

usage:
  python tools/mixconv.py [--jobs N] [--tu SUBSTR] [--va 0xVA ...] [--untried] [--all] [--top N]
    --tu       only TUs whose src path contains SUBSTR
    --va       only these targets (repeatable)
    --untried  stdout and TSV list only NONMATCHING rows not yet tried
    --all      also rows whose convention is the SAME (default: DIFF only)
    --top N    rows printed on stdout (default 40; the TSV has all)
Output: build/reports/mixconv.tsv and a stdout summary. About a minute tree-wide (24 workers' worth of TUs)."""
import argparse
import bisect
import csv
import glob
import json
import os
import re
import sys
import time
from multiprocessing import Pool

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))
sys.path.insert(0, HERE)

OUT = os.path.join(ROOT, "build", "reports", "mixconv.tsv")
SCRATCH = ["eax", "ecx", "edx"]
SAVED = ["ebx", "esi", "edi", "ebp"]
TRIED_RE = re.compile(r"esc224|param(?:eter)?s?[ -]?order|declaration order|order of (?:the )?param|\borders?\b|reorder",
                      re.I)

_W = {}


def _init():
    import convprobe as C
    import harness as H
    from xbe import Xbe
    import repo_paths
    _W["C"], _W["H"] = C, H
    _W["oimg"] = C.xbe_image()
    orig = Xbe(repo_paths.orig("default.xbe"))
    _W["orig"] = orig
    _W["starts"] = H.original_function_starts()
    _W["oimg_range"] = (orig.base, orig.base + orig.hdr["size_image"])


def split_params(s):
    out, depth, cur = [], 0, ""
    for ch in s:
        if ch in "(<[":
            depth += 1
        elif ch in ")>]":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return [p for p in out if p and p != "void"]


def parse_targets(text):
    """(va, sym, name, is_method, [(type, name)], conv_stack names, note) for each FUNCTION in a src file."""
    H = _W["H"]
    res = []
    ms = list(H.FUNC_RE.finditer(text))
    for k, m in enumerate(ms):
        va, sym, _, decl = m.groups()
        sym = sym or H.symbol_hint(decl)
        if sym is None:
            continue
        # parameter list: balanced parens from the end of the match (just after the "(")
        i, depth = m.end(), 1
        while i < len(text) and depth:
            depth += {"(": 1, ")": -1}.get(text[i], 0)
            i += 1
        params = []
        for p in split_params(text[m.end():i - 1]):
            p = p.split("=")[0].strip()
            mm = re.match(r"(.*?)(\w+)\s*(\[[^\]]*\])?$", p)
            params.append((mm.group(1).strip(), mm.group(2)) if mm and mm.group(1).strip() else (p, "?"))
        head = decl[:decl.rindex("(")].strip()
        name = re.split(r"[\s*&]+", head)[-1]
        end = ms[k + 1].start() if k + 1 < len(ms) else len(text)
        body = text[i:min(end, i + 4000)]
        cs = re.findall(r"CONV_STACK\(\s*(\w+)\s*\)", body)
        first = text[m.start():text.index("\n", m.start())]
        note = first.split("//", 1)[1] if first.count("//") else first
        note = note.split("FUNCTION:", 1)[-1]
        note = re.sub(r"^\s*0x[0-9a-fA-F]+\s*", "", note).strip()
        res.append((int(va, 16), sym, name, "::" in name and "static " not in head, params, cs, note))
    return res


def shape(oc, is_method):
    """(this_reg, register params, xmm count, stack slots) of the original."""
    C = _W["C"]
    regs = list(oc["reg_in"])
    this = None
    if is_method and "ecx" in regs:
        this = "ecx"
        regs.remove("ecx")
    return this, regs, len(oc["xmm_in"]), len(C.arg_slots(oc))


def classify(oc, nc):
    C = _W["C"]
    o, n = oc["reg_in"], nc["reg_in"]
    osv, nsv = [r for r in o if r in SAVED], [r for r in n if r in SAVED]
    osc, nsc = [r for r in o if r in SCRATCH], [r for r in n if r in SCRATCH]
    if osc == nsc and osv != nsv and len(osv) == len(nsv):
        return "saved"
    if len(o) == len(n) and (osc != nsc):
        return "scratch"
    if len(o) > len(n) and len(C.arg_slots(nc)) > len(C.arg_slots(oc)):
        return "short"
    return "other"


def suggest(oc, is_method, params):
    this, regs, nx, slots = shape(oc, is_method)
    if not params:
        return "", ""
    scratch = [r for r in regs if r in SCRATCH]
    saved = [r for r in regs if r in SAVED]
    # declare scratch register params highest register first (EDX, ECX, EAX: EAX last); saved follow R3's order
    decl_regs = sorted(scratch, key=lambda r: -SCRATCH.index(r)) + sorted(saved, key=lambda r: SAVED.index(r))
    fl = [i for i, (t, _) in enumerate(params) if re.fullmatch(r"(const\s+)?(float|double)", t.strip())][:nx]
    gp = [i for i in range(len(params)) if i not in fl]
    s = slots
    want = f"{s} stack, then {'/'.join(r.upper() for r in decl_regs) or '-'}" + (f"; {nx} xmm" if nx else "")
    if len(gp) != s + len(regs):
        return want + f" (declares {len(gp)} non-float params, game has {s + len(regs)}: check slots)", ""
    tpl = [f"{params[i][1]}" for i in gp[:s]]
    tpl += [f"{params[i][1]}={r.upper()}" for i, r in zip(gp[s:], decl_regs)]
    tpl += [f"{params[i][1]}=xmm" for i in fl]
    return want, "(" + ", ".join(tpl) + ")"


def job(src):
    C, H = _W["C"], _W["H"]
    rel = os.path.relpath(src, ROOT).replace(os.sep, "/")
    outdir = os.path.join(ROOT, "build", "harness", os.path.splitext(rel)[0].replace("/", "__"))
    dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
    if not (os.path.exists(dll) and os.path.exists(mapf)):
        return []
    try:
        text = open(src, encoding="utf-8", errors="replace").read()
        targets = parse_targets(text)
    except Exception:
        return []
    oimg = _W["oimg"]
    mixed = []
    for t in targets:
        try:
            oc = C.analyse(oimg, t[0])
        except Exception:
            continue
        if oc and oc["reg_in"] and C.arg_slots(oc):
            mixed.append((t, oc))
    if not mixed:
        return []
    try:
        img, syms = C.dll_image(dll, mapf)
        base, tva, ctext = H.pe_text(dll)
    except Exception:
        return []
    new_starts = sorted(set(syms.values()))
    orig = _W["orig"]
    ostarts = _W["starts"]
    out = []
    for (va, sym, name, is_method, params, cs, note), oc in mixed:
        cand = [s for s in syms if sym in s]
        if len(cand) > 1 and sym in syms:
            cand = [sym]
        if len(cand) != 1:
            continue
        try:
            nc = C.analyse(img, syms[cand[0]])
        except Exception:
            continue
        if not nc:
            continue
        same = C.same_conv(oc, nc)
        row = dict(src=rel, va=va, sym=cand[0], name=name, same=same, note=note, params=params, cs=cs,
                   is_method=is_method, orig=C.fmt_conv(oc), ours=C.fmt_conv(nc),
                   cls="same" if same else classify(oc, nc))
        row["want"], row["tpl"] = suggest(oc, is_method, params)
        row["oregs"] = " ".join(oc["reg_in"]) + (" xmm%d" % len(oc["xmm_in"]) if oc["xmm_in"] else "")
        row["nregs"] = " ".join(nc["reg_in"]) + (" xmm%d" % len(nc["xmm_in"]) if nc["xmm_in"] else "")
        row["oslots"] = len(C.arg_slots(oc))
        row["nslots"] = len(C.arg_slots(nc))
        row["score"] = None
        out.append(row)
        row["_score_args"] = (va, syms[cand[0]], tva, ctext, new_starts, base)
    return out


def score_job(arg):
    """Harness score of one target (done in a worker: the Levenshtein is the slow part)."""
    H = _W["H"]
    va, sva, tva, ctext, new_starts, base = arg
    orig, ostarts = _W["orig"], _W["starts"]
    i = bisect.bisect_right(ostarts, va)
    o_end = ostarts[i] if i < len(ostarts) else None
    j = bisect.bisect_right(new_starts, sva)
    n_end = new_starts[j] if j < len(new_starts) else None
    o = H.func_insns(H.orig_code(orig, va, o_end), va, o_end)
    n = H.func_insns(ctext[sva - tva:], sva, n_end)
    return H.score(o, n, _W["oimg_range"], (base, base + 0x1000000))


def load_status():
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    st = {}
    for f, r in prog.items():
        for va, s in (r.get("results") or {}).items():
            st[int(va, 16)] = s
    return st


def _job(src):
    # the score is computed only for DIFF rows that are not MATCH in progress.py's ledger
    rows = job(src)
    for r in rows:
        a = r.pop("_score_args")
        r["status"] = _STATUS.get(r["va"], "?")
        if r["same"] or r["status"] == "MATCH":
            continue
        try:
            r["score"] = score_job(a)
        except Exception:
            r["score"] = None
    return rows


_STATUS = {}


def _init_all(status):
    _STATUS.update(status)
    _init()


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--jobs", type=int, default=min(12, os.cpu_count() or 4))
    ap.add_argument("--tu", default="")
    ap.add_argument("--va", action="append", default=[])
    ap.add_argument("--untried", action="store_true")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--top", type=int, default=40)
    a = ap.parse_args()
    t0 = time.time()
    srcs = sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True))
    if a.tu:
        srcs = [s for s in srcs if a.tu in s.replace("\\", "/")]
    status = load_status()
    with Pool(a.jobs, initializer=_init_all, initargs=(status,)) as p:
        rows = [r for rs in p.imap_unordered(_job, srcs, chunksize=4) for r in rs]
    want_va = {int(v, 16) for v in a.va}
    if want_va:
        rows = [r for r in rows if r["va"] in want_va]
    total_mixed = len(rows)
    if not a.all:
        rows = [r for r in rows if not r["same"]]
    for r in rows:
        r["tried"] = bool(TRIED_RE.search(r["note"])) if r["status"] != "MATCH" else False
    differing = len(rows)
    nonm = [r for r in rows if r["status"] != "MATCH"]
    untried = [r for r in nonm if not r["tried"]]
    if a.untried:
        rows = untried
    rows.sort(key=lambda r: (r["status"] == "MATCH", r["tried"], r["score"] if r["score"] is not None else 10 ** 9,
                             r["va"]))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    cols = ["va", "name", "tu", "status", "score", "class", "tried", "game_regs", "our_regs", "game_slots",
            "our_slots", "declaration", "conv_stack", "suggested_shape", "template", "note"]
    with open(OUT, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, delimiter="\t", lineterminator="\n")
        w.writerow(cols)
        for r in rows:
            decl = ", ".join(f"{t} {n}" for t, n in r["params"])
            w.writerow([f"{r['va']:#x}", r["name"], r["src"], r["status"],
                        "" if r["score"] is None else r["score"], r["cls"], "yes" if r["tried"] else "",
                        r["oregs"] or "-", r["nregs"] or "-", r["oslots"], r["nslots"],
                        ("this, " if r["is_method"] else "") + decl, " ".join(r["cs"]), r["want"], r["tpl"],
                        r["note"][:300].replace("\t", " ").replace("\n", " ")])
    print(f"mixconv: {total_mixed} targets with mixed register+stack original convention; {differing} differ from our "
          f"build; {len(nonm)} NONMATCHING; {len(untried)} untried ({time.time() - t0:.0f}s) -> "
          f"{os.path.relpath(OUT, ROOT)}")
    byc = {}
    for r in untried:
        byc[r["cls"]] = byc.get(r["cls"], 0) + 1
    print("untried by class: " + ", ".join(f"{k} {v}" for k, v in sorted(byc.items())))
    shown = [r for r in rows if r["status"] != "MATCH" and not r["tried"]] if not a.untried else rows
    print(f"{'va':>9} {'score':>5} {'class':8} {'game regs':16} {'our regs':16} name  |  declaration  =>  template")
    for r in shown[:a.top]:
        decl = ", ".join(n for _, n in r["params"])
        print(f"{r['va']:#9x} {r['score'] if r['score'] is not None else '?':>5} {r['cls']:8} {r['oregs'] or '-':16} "
              f"{r['nregs'] or '-':16} {r['name']}  |  ({decl}){' CONV_STACK ' + ','.join(r['cs']) if r['cs'] else ''}"
              f"  =>  {r['tpl'] or r['want']}  [{r['src']}]")


if __name__ == "__main__":
    main()

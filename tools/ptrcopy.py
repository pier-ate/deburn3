"""ptrcopy.py (esc672): NONMATCHING functions where the game copies a live pointer into a second register for a
group of memory accesses (`mov r2,r1`, then `[r2+..]` accesses while r1 is still read later) and our last harness
build has no such copy at that row. Leads for esc672's rule: two adjacent re-reads of memory that a named local
already holds (`int i = p->q->idx; T *base = p->q;` or `obj[obj->idx]` written through the member twice) become
one temporary that is a register copy of the local; one re-read alone, a second local assigned from the first,
casts, references and inline helpers all fold into the one register. Reads the last harness builds, no compile.
Classes: MISSING (our build has no copy there), MOVED (the same copy elsewhere), REG (other registers), SAME is
not listed. Columns: score, va, src:line, class, game offset, the copy, accesses through the copy / through the
source after it, our row.
usage: python tools/ptrcopy.py [--all] [--tu S] [--va 0x..] [tu-substr ..]  -> build/reports/ptrcopy.tsv"""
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

GPR = ("eax", "ecx", "edx", "ebx", "esi", "edi")
COPY = re.compile(r"^mov (e[a-ds][xi]), (e[a-ds][xi])$")
SUB = {"eax": ("ax", "al", "ah"), "ecx": ("cx", "cl", "ch"), "edx": ("dx", "dl", "dh"), "ebx": ("bx", "bl", "bh"),
       "esi": ("si",), "edi": ("di",)}


def mem_regs(text):
    regs = set()
    for m in re.finditer(r"\[([^\]]+)\]", text):
        regs.update(re.findall(r"e[a-ds][xi]", m.group(1)))
    return regs


def writes(text, reg):
    """True when the instruction (capstone text) redefines reg as a whole."""
    m = re.match(r"^(\w+) (e[a-ds][xi])\b(.*)$", text)
    if not m or m.group(2) != reg:
        return text.startswith("call ") and reg in ("eax", "ecx", "edx")
    return m.group(1) in ("mov", "lea", "movsx", "movzx", "pop", "xor", "sub", "add", "and", "or", "imul", "shl",
                          "shr", "sar", "neg", "not", "inc", "dec", "sbb", "adc", "cdq")


def reads(text, reg):
    m = re.match(r"^(mov|lea|movsx|movzx|pop) (e[a-ds][xi]), (.*)$", text)
    rest = m.group(3) if m else text
    if m and m.group(2) != reg and re.search(r"\b%s\b" % reg, text.split(",")[0]):
        return True
    return re.search(r"\b(%s)\b" % "|".join((reg,) + SUB[reg]), rest) is not None


def copies(texts):
    """[(index, dst, src, accesses through dst, accesses through src after the copy)]"""
    out = []
    for k, t in enumerate(texts):
        m = COPY.match(t)
        if not m or k < 4:
            continue
        dst, src = m.group(1), m.group(2)
        if dst == src:
            continue
        thru_dst = thru_src = 0
        src_alive = True
        dst_alive = True
        for u in texts[k + 1:k + 60]:
            if u.startswith(("ret", "jmp")):
                break
            mr = mem_regs(u)
            if dst_alive and dst in mr:
                thru_dst += 1
            if src_alive and (src in mr or (reads(u, src) and not writes(u, src))):
                thru_src += 1
            # `mov eax,[eax+N]` reads through the register and then ends its life
            if dst_alive and writes(u, dst):
                dst_alive = False
            if src_alive and writes(u, src):
                src_alive = False
            if not dst_alive and not src_alive:
                break
        if thru_dst and thru_src:
            out.append((k, dst, src, thru_dst, thru_src))
    return out


def main():
    argv = sys.argv[1:]
    allf = "--all" in argv
    only_va = int(argv[argv.index("--va") + 1], 16) if "--va" in argv else None
    filt = []
    skip = set()
    for k, a in enumerate(argv):
        if a in ("--tu", "--va"):
            skip.add(k + 1)
            if a == "--tu":
                filt.append(argv[k + 1])
        elif not a.startswith("--") and k not in skip:
            filt.append(a)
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
    out = []
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or "results" not in entry or rel in low:
            continue
        relf = rel.replace("\\", "/")
        if filt and not any(f in relf for f in filt):
            continue
        bad = {int(k, 16) for k, v in entry["results"].items() if v not in ("MATCH", "symbol not found")}
        if only_va is not None:
            bad &= {only_va}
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
            if not o or not n or len(o) > 2500:
                continue
            o_lo, o_hi = o[0].address, o[-1].address + o[-1].size
            n_lo, n_hi = n[0].address, n[-1].address + n[-1].size
            ot = [harness.text(i, o_lo, o_hi) for i in o]
            cands = copies(ot)
            if not cands:
                continue
            rows = harness.diff_rows(o, n, ot, [harness.text(i, n_lo, n_hi) for i in n], orig_img, new_img)
            by_off = {r[1]: r for r in rows if r[1] is not None and r[2]}
            for k, dst, src, nd, ns in cands:
                r = by_off.get(o[k].address - o_lo)
                if r is None or r[0] == " ":
                    continue
                cls = {"<": "MISSING", "x": "MISSING", "i": "MISSING", "o": "MOVED", "r": "REG"}.get(r[0], "OTHER")
                if cls == "MISSING" and r[3] and COPY.match(r[3]):
                    cls = "REG"
                if src_lines is None:
                    src_lines = open(os.path.join(ROOT, "src", rel), encoding="utf-8", errors="replace").read().split("\n")
                line, _body = storescan.body_of(src_lines, va)
                out.append((scores.get(va, -1), va, relf, line, cls, o[k].address - o_lo, ot[k], nd, ns, r[3] or ""))
    order = {"MISSING": 0, "MOVED": 1, "REG": 2, "OTHER": 3}
    out.sort(key=lambda r: (order[r[4]], r[0] if r[0] >= 0 else 9999, r[1], r[5]))
    path = os.path.join(ROOT, "build", "reports", "ptrcopy.tsv")
    with open(path, "w", encoding="utf-8") as fh:
        fh.write("score\tva\tsrc\tclass\tgame_off\tcopy\tthru_copy\tthru_src\tours\n")
        for r in out:
            fh.write("%d\t0x%X\t%s:%s\t%s\t+0x%x\t%s\t%d\t%d\t%s\n" % r)
    counts = {}
    for r in out:
        counts[r[4]] = counts.get(r[4], 0) + 1
    print("%d rows (%s) in %d functions -> %s" % (len(out), ", ".join("%s %d" % kv for kv in sorted(counts.items())),
                                               len({r[1] for r in out}), path))


if __name__ == "__main__":
    main()

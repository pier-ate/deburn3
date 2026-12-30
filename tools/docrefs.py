"""Check that addresses cited in the docs are real.

usage:
  python tools/docrefs.py [--out FILE] [--doc SUBSTR] [--no-names] [--show-ok] [--max-lines N]
  python tools/docrefs.py --cites [STEM] [--out FILE]

--cites (esc650): instead of addresses, check section citations `<doc>.md "<heading>"` for docs/research docs across
docs/ src/ include/ harness/ tools/ config/ (+ CLAUDE.md, PROGRESS.md): a key resolves when it is a substring
(case-insensitive) of a heading of the doc or of its docsplit parts `<doc>-<n>.md` (tools/docsplit.py split
ltcg-matching.md by era). STEM limits it to one doc, e.g. `--cites ltcg-matching`.

Scans docs/**/*.md, PROGRESS.md and CLAUDE.md for virtual addresses and checks them against orig/default.xbe:
  forms handled: `0x3C8A0` / `0x0003c8a0` (4-8 hex digits), `FUN_0003c8a0`, `sub_3C8A0`, ranges `0xA-0xB`
  (any dash, en dash or `..`; endpoints only need to be inside the image).
Classification of a value inside .text (using build/map/functions.csv, config/symbols.csv,
config/function_starts_vtable_agent.csv for function starts, capstone linear decode for instruction boundaries):
  OK         function start (or a range endpoint, or a call/jump/instruction site on an instruction boundary)
  MIDFN      cited like a function (a name right before it, no call-site wording) but only an instruction
             boundary inside function <nearest start>
  MIDINS     inside a function but not on an instruction boundary
  NOFN       in .text but covered by no known function (padding / unknown code)
  OUTSIDE    in the image's VA range but in no section (gap between sections / past vsize)
  NAME       a name directly before the address contradicts config/symbols.csv at that address (warning tier)
Not treated as addresses: values outside [first section, image end), numbers preceded by `+`/`-`/`[..+`,
`esp+0x30`-style, round size-like values that are not function starts, and anything in config/docrefs_ignore.txt
(`doc-glob | 0xVALUE or re:REGEX (matched against the line) | reason`, `#` comments).
Data-section values only need to lie inside a section (and symbols.csv naming them is fine).
Exit code 0 always; the report is the product.
"""
import argparse
import bisect
import csv
import fnmatch
import glob
import os
import re
import sys
from collections import defaultdict

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
IGNORE_FILE = os.path.join(ROOT, "config", "docrefs_ignore.txt")

HEX_RE = re.compile(r"(?<![0-9A-Za-z_])(?:0[xX]([0-9A-Fa-f]{4,8})|(?:FUN|sub|SUB|func)_([0-9A-Fa-f]{5,8}))(?![0-9A-Za-z_])")
SITE_WORDS = re.compile(r"\b(call|calls|called|callers?|jmp|jump|jumps|site|sites|xref|instr(uction)?s?|at|@|inside|"
                        r"within|in the body|body|loop|branch|patch|returns? to|ret|operand|imm|push|mov|lea|cmp|"
                        r"movs?|byte|bytes|offset|handler|case|label|tail|epilogue|prologue|reloc|fixup|"
                        r"hook|anchor)\b|@", re.I)
SIZEWORDS = re.compile(r"\b(size|sizeof|bytes|stride|mask|flags?|count|length|limit|max|min|alignment|align|pitch)\b", re.I)
NOT_FN = re.compile(r"not a (function )?(start|entry)|not (the )?start|is the tail of|tail of|mid-function|"
                    r"misaligned|bogus|stale|wrong|false start|not a function|inside \w|part of|is a size|"
                    r"unresolved|split|tables?\b|byte map|jump|switch|pad(ding)?\b", re.I)
NAME_BEFORE =re.compile(r"([A-Za-z_~`][A-Za-z0-9_:~<>`.]*)\s*[`'\"\(\[]*\s*(?:@\s*|at\s+|=\s*|:\s*)?$")


def load_ignore():
    rules = []
    if not os.path.exists(IGNORE_FILE):
        return rules
    for ln in open(IGNORE_FILE, encoding="utf-8"):
        ln = ln.strip()
        if not ln or ln.startswith("#"):
            continue
        parts = [p.strip() for p in ln.split("|")]
        if len(parts) < 2:
            continue
        pat = parts[1]
        if pat.startswith("re:"):
            rules.append((parts[0], None, re.compile(pat[3:])))
        else:
            rules.append((parts[0], int(pat, 16), None))
    return rules


def ignored(rules, doc, va, line):
    for g, val, rx in rules:
        if not fnmatch.fnmatch(doc, g):
            continue
        if val is not None and val == va:
            return True
        if rx is not None and rx.search(line):
            return True
    return False


class Image:
    def __init__(self):
        self.x = Xbe(repo_paths.orig("default.xbe"))
        self.secs = self.x.sections
        self.lo = min(s["va"] for s in self.secs)
        self.hi = self.x.base + self.x.hdr["size_image"]
        self.text = self.x.section(".text")
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.names = defaultdict(list)  # va -> [name] from symbols.csv
        self.starts = set()
        self.fsize = {}
        fc = repo_paths.build_map("functions.csv")
        if os.path.exists(fc):
            for r in csv.DictReader(open(fc)):
                va = int(r["va"], 16)
                self.starts.add(va)
                self.fsize[va] = int(r["size"])
                self.names_fn = None
        self.fname = {}
        if os.path.exists(fc):
            for r in csv.DictReader(open(fc)):
                self.fname[int(r["va"], 16)] = r["name"]
        sc = os.path.join(ROOT, "config", "symbols.csv")
        self.symkind = {}
        for r in csv.DictReader(open(sc, encoding="utf-8")):
            va = int(r["address"], 16)
            self.names[va].append(r["name"])
            self.symkind[va] = r["kind"]
            if r["kind"].startswith("func"):
                self.starts.add(va)
        vc = os.path.join(ROOT, "config", "function_starts_vtable_agent.csv")
        if os.path.exists(vc):
            for r in csv.DictReader(open(vc)):
                self.starts.add(int(r["va"], 16))
        self.sorted_starts = sorted(s for s in self.starts if self.in_text(s))
        self.bcache = {}

    def in_text(self, va):
        return self.text["va"] <= va < self.text["va"] + self.text["vsize"]

    def section_of(self, va):
        for s in self.secs:
            if s["va"] <= va < s["va"] + s["vsize"]:
                return s["name"]
        for s in self.secs:  # an exclusive section end ("D3D 0x34C2E0-0x360A54") is a legitimate citation
            if va == s["va"] + s["vsize"]:
                return s["name"] + "(end)"
        return None

    def containing(self, va):
        """(start, end) of the function containing va, or None."""
        i = bisect.bisect_right(self.sorted_starts, va) - 1
        if i < 0:
            return None
        s = self.sorted_starts[i]
        nxt = self.sorted_starts[i + 1] if i + 1 < len(self.sorted_starts) else self.text["va"] + self.text["vsize"]
        # The map's sizes come from a Ghidra split that docs often correct (functions run past it), so the bound
        # is the next known start, not the listed size.
        return (s, nxt) if s <= va < nxt else None

    def nearest(self, va):
        i = bisect.bisect_right(self.sorted_starts, va) - 1
        if i < 0:
            return None
        s = self.sorted_starts[i]
        return s, self.label(s)

    def label(self, va):
        n = self.names.get(va)
        if n:
            return n[0]
        return self.fname.get(va, f"FUN_{va:08x}")

    def is_call_site(self, va):
        import struct
        try:
            b = self.x.read_va(va, 5)
        except ValueError:
            return False
        if len(b) == 5 and b[0] in (0xE8, 0xE9):
            return va + 5 + struct.unpack_from("<i", b, 1)[0] in self.starts
        return False

    def boundaries(self, start, end):
        """Instruction start set for [start,end), plus the address where decoding stopped (data / bad bytes)."""
        key = start
        if key in self.bcache:
            return self.bcache[key]
        code = self.x.read_va(start, end - start)
        b = set()
        stop = start
        for ins in self.md.disasm(code, start):
            b.add(ins.address)
            stop = ins.address + ins.size
        res = (b, stop if stop < end else end)
        self.bcache[key] = res
        return res


def name_matches(doc_name, sym_names):
    def norm(n):
        n = n.strip("`'\"").replace("()", "")
        return n.split("::")[-1].lower() if n else n
    d = norm(doc_name)
    for s in sym_names:
        ns = norm(s)
        if d == ns or d in s.lower() or ns in doc_name.lower() or s.lower() in doc_name.lower():
            return True
    return False


def scan_file(path, relname, img, rules, check_names):
    results = []  # dicts
    try:
        lines = open(path, encoding="utf-8", errors="replace").read().split("\n")
    except OSError:
        return results
    incode = False
    for ln_no, line in enumerate(lines, 1):
        if line.lstrip().startswith("```"):
            incode = not incode
        for m in HEX_RE.finditer(line):
            digits = m.group(1) or m.group(2)
            va = int(digits, 16)
            pre = line[:m.start()]
            post = line[m.end():]
            if not (img.lo <= va < img.hi):
                continue
            # offsets / displacements
            if re.search(r"[+\-]\s*$", pre) and not re.search(r"(0x[0-9A-Fa-f]+|\w)\s*[–—-]\s*$", pre):
                continue
            if re.search(r"\+\s*$", pre) or re.search(r"\[[^\]]*[+\-]\s*$", pre):
                continue
            # range endpoint?
            q = r"[`'\"\s]*"
            is_range = bool(re.search(r"(?:0x[0-9A-Fa-f]{4,8}|[0-9A-Fa-f]{6,8})" + q + r"(?:[–—-]|\.\.|to|through)" + q + "$", pre)
                            or re.match(q + r"(?:[–—-]|\.\.)" + q + r"(?:0x[0-9A-Fa-f]{4,8})", post))
            if ignored(rules, relname, va, line):
                results.append(dict(doc=relname, va=va, line=ln_no, kind="IGNORED", text=line))
                continue
            sec = img.section_of(va)
            r = dict(doc=relname, va=va, line=ln_no, text=line.strip(), kind="OK", why="", name="")
            results.append(r)
            if sec is None:
                r["kind"] = "OUTSIDE"
                r["why"] = "in image VA range but in no section"
                continue
            callsite = bool(SITE_WORDS.search(line)) or incode
            if sec == ".text":
                if va in img.starts:
                    pass
                elif is_range:
                    pass
                elif NOT_FN.search(line) or re.match(r"\s*(\)\s*)?(bytes|B\b|entries|dwords)", post) \
                        or re.search(r"(about|size|sizeof|~|length|spans?)\s*[`(]*$", pre, re.I):
                    r["kind"] = "IGNORED"  # the doc itself says it is not a start, or the number is a size
                elif (va & 0xFF) == 0 and not callsite:
                    r["kind"] = "IGNORED"  # round value: region/TU boundary or a size, not a function claim
                else:
                    fn = img.containing(va)
                    if fn is None:
                        if (va & 0xFF) == 0 and not callsite and SIZEWORDS.search(line):
                            r["kind"] = "IGNORED"
                            continue
                        r["kind"] = "NOFN"
                        r["why"] = "in .text but in no known function (padding or unknown code)"
                    else:
                        bs, stop = img.boundaries(*fn)
                        if va in bs or va >= stop:
                            nm = NAME_BEFORE.search(pre)
                            if (va & 0xFF) == 0 and SIZEWORDS.search(line) and not callsite:
                                r["kind"] = "IGNORED"
                            elif nm and not callsite and re.search(r"::|[a-z][A-Z]|^[A-Z]", nm.group(1)) \
                                    and not re.search(r"^(Address|VA|va|addr|at|to|from|and|or|the|in)$", nm.group(1)):
                                r["kind"] = "MIDFN"
                                r["why"] = f"cited as `{nm.group(1)}` but not a function start (instruction boundary inside {img.label(fn[0])})"
                            elif not callsite and (va & 0xFFF) == 0 and SIZEWORDS.search(line):
                                r["kind"] = "IGNORED"
                            elif not callsite:
                                r["kind"] = "SITE"  # silent: inside a function, plausible site
                        elif img.is_call_site(va):
                            pass  # a real E8/E9 to a known function start: the map's start is a bogus split
                        else:
                            if (va & 0xFF) == 0 and SIZEWORDS.search(line) and not callsite:
                                r["kind"] = "IGNORED"
                            else:
                                r["kind"] = "MIDINS"
                                r["why"] = f"inside {img.label(fn[0])} but not on an instruction boundary"
                    if r["kind"] not in ("OK", "SITE", "IGNORED"):
                        near = img.nearest(va)
                        if near:
                            r["near"] = f"nearest start {near[0]:#x} {near[1]}"
            # name contradiction
            if check_names and va in img.names and r["kind"] in ("OK", "SITE"):
                nm = NAME_BEFORE.search(pre)
                nm2 = re.match(r"\s*[`'\"\)]*\s*(?:[-–—:=]|is|=>|->)?\s*[`'\"]?([A-Za-z_~][A-Za-z0-9_:~]*(?:::[A-Za-z0-9_~]+)+)", post)
                for cand in (nm.group(1) if nm else None, nm2.group(1) if nm2 else None):
                    cand = cand.strip("`.,;:'\"") if cand else cand
                    # vtable slot placeholders are not names
                    if cand and re.search(r"C_vt_|::(V|Vfn|Slot)\d+$", cand):
                        continue
                    if cand and "::" in cand and not name_matches(cand, img.names[va]):
                        r["kind"] = "NAME"
                        r["why"] = f"doc says `{cand}`, symbols.csv says `{img.names[va][0]}`"
                        break
    return results


# ---------------------------------------------------------------- section citations (esc650)

CITE_RE = re.compile(r"\b([A-Za-z0-9_.-]+)\.md\)?[,:]?[ \t]*((?:\"[^\"\n]{2,120}\"(?:[ \t]*(?:,|and|/|or)[ \t]*)?)+)")
CITE_KEY = re.compile(r"\"([^\"\n]{2,120})\"")
BOLD_LEAD = re.compile(r"[ \t>]*(?:[-*][ \t]+|\d+[.)][ \t]+)?\*\*([^*\n]+)")
CITE_DIRS = ("docs", "src", "include", "harness", "tools", "config", "research")
CITE_EXT = (".md", ".cpp", ".h", ".hpp", ".c", ".py", ".txt", ".csv", ".inl")


def doc_headings(stem):
    """Headings (any level) and bold openings of paragraphs and list items (`- **XMV movies**: ..`) of
    docs/research/<stem>.md and its docsplit parts <stem>-<n>.md, lower-cased; None if the doc does not exist."""
    base = os.path.join(ROOT, "docs", "research", stem + ".md")
    if not os.path.exists(base):
        return None
    files = [base]
    n = 1
    while os.path.exists(os.path.join(ROOT, "docs", "research", f"{stem}-{n}.md")):
        files.append(os.path.join(ROOT, "docs", "research", f"{stem}-{n}.md"))
        n += 1
    heads = []
    for f in files:
        with open(f, encoding="utf-8", errors="replace") as fh:
            for ln in fh:
                m = BOLD_LEAD.match(ln)
                if ln.startswith("#"):
                    heads.append(ln.lstrip("#").strip().lower())
                elif m:
                    heads.append(m.group(1).lower())
    return heads


def check_cites(only_stem=None):
    """Every `<doc>.md "key"` citation (docs/research docs only) whose key is in none of the doc's headings, across
    the doc's parts. -> (n_cites, [(file, line, stem, key)])."""
    cache, bad, n = {}, [], 0
    files = [os.path.join(ROOT, "CLAUDE.md"), os.path.join(ROOT, "PROGRESS.md")]
    for d in CITE_DIRS:
        for dp, dn, fn in os.walk(os.path.join(ROOT, d)):
            dn[:] = [x for x in dn if x not in ("__pycache__", ".git")]
            files += [os.path.join(dp, f) for f in fn if f.endswith(CITE_EXT)]
    for f in files:
        try:
            lines = open(f, encoding="utf-8", errors="replace").read().splitlines()
        except OSError:
            continue
        rel = os.path.relpath(f, ROOT).replace("\\", "/")
        for i, ln in enumerate(lines, 1):
            for m in CITE_RE.finditer(ln):
                stem = m.group(1).rsplit("/", 1)[-1]
                if only_stem and stem != only_stem:
                    continue
                if stem not in cache:
                    cache[stem] = doc_headings(stem)
                heads = cache[stem]
                if heads is None:
                    continue
                for k in CITE_KEY.findall(m.group(2)):
                    if k.startswith("<"):  # a placeholder: `ltcg-matching.md "<section>"`
                        continue
                    n += 1
                    kl = k.strip().lstrip("#").strip().rstrip(".").strip().lower()
                    # "Performance (wb8)" cites the heading "Performance (wb8, 2026-12-04)"
                    dated = kl[:-1] + "," if kl.endswith(")") else kl
                    if not any(kl in h or dated in h for h in heads):
                        bad.append((rel, i, stem, k))
    return n, bad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out")
    ap.add_argument("--doc")
    ap.add_argument("--no-names", action="store_true")
    ap.add_argument("--show-ok", action="store_true")
    ap.add_argument("--max-lines", type=int, default=3)
    ap.add_argument("--cites", nargs="?", const="", metavar="STEM",
                    help="instead: check section citations `<doc>.md \"<heading>\"` (docs/research docs, their "
                         "docsplit parts included) across docs/ src/ include/ harness/ tools/ config/; STEM limits "
                         "it to one doc, e.g. ltcg-matching")
    a = ap.parse_args()

    if a.cites is not None:
        n, bad = check_cites(a.cites or None)
        text = "\n".join(f"  UNRESOLVED {r}:{i}: {s}.md \"{k}\"" for r, i, s, k in bad)
        text += f"\n\ncites scanned={n} unresolved={len(bad)}"
        if a.out:
            os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
            open(a.out, "w", encoding="utf-8").write(text + "\n")
            print(text.splitlines()[-1])
        else:
            print(text)
        return

    img = Image()
    rules = load_ignore()
    files = sorted(glob.glob(os.path.join(ROOT, "docs", "**", "*.md"), recursive=True))
    files += [os.path.join(ROOT, "PROGRESS.md"), os.path.join(ROOT, "CLAUDE.md")]
    allres = []
    for f in files:
        rel = os.path.relpath(f, ROOT).replace("\\", "/")
        if a.doc and a.doc not in rel:
            continue
        allres += scan_file(f, rel, img, rules, not a.no_names)

    counts = defaultdict(int)
    for r in allres:
        counts[r["kind"]] += 1
    bad = [r for r in allres if r["kind"] in ("OUTSIDE", "NOFN", "MIDINS", "MIDFN", "NAME")]
    grouped = defaultdict(dict)  # doc -> (va,kind) -> record + lines
    for r in bad:
        g = grouped[r["doc"]].setdefault((r["va"], r["kind"]), dict(r, lines=[]))
        g["lines"].append(r["line"])
    out = []
    for doc in sorted(grouped):
        out.append(f"== {doc}")
        for (va, kind), g in sorted(grouped[doc].items(), key=lambda kv: kv[1]["lines"][0]):
            ls = g["lines"]
            lstr = ",".join(map(str, ls[:a.max_lines])) + (f" (+{len(ls) - a.max_lines})" if len(ls) > a.max_lines else "")
            out.append(f"  {kind:7} {va:#010x} line {lstr}: {g['why']}" + (f"; {g['near']}" if g.get("near") else ""))
    scanned = len(allres) - counts["IGNORED"]
    ok = counts["OK"] + counts["SITE"]
    out.append("")
    out.append(f"refs scanned={len(allres)} ok={ok} ignored={counts['IGNORED']} suspicious={len(bad)} "
               + " ".join(f"{k}={counts[k]}" for k in ("OUTSIDE", "NOFN", "MIDINS", "MIDFN", "NAME")))
    text = "\n".join(out)
    if a.out:
        os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
        open(a.out, "w", encoding="utf-8").write(text + "\n")
        print(out[-1])
    else:
        print(text)


if __name__ == "__main__":
    main()

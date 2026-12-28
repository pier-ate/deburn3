"""Tree-wide class/global/method rename to the PS2 prototype names (esc233; builds on tools/renameident.py).

  python tools/renameclasses.py --dry      # report per name: files + occurrences, collisions, doc mapping lines
  python tools/renameclasses.py            # apply

Table: config/class_renames.csv (old,new,kind[,notes]); kind is class, global or method. Report:
build/rename/apply_report.txt. Idempotent: a second run changes nothing.

Rules
 - Code (src/, include/, harness/, tools/smoke_golden/*/golden.json): classes, globals and methods whole-word,
   one pass over an alternation (longest first), so CHud never touches CHudPlayer and nothing cascades.
 - MSVC-decorated names: whole-word already covers ?m@OLD@@ and @OLD@; inside a `?...` token OLD followed by '@'
   is also replaced after a type code (PAU/PAV/PBU/QAU/AAV/U/V/T...), after ??0/??1 (ctor/dtor), ??_7 etc.
   and after W4 (enums).
 - Never touched: #include lines, path-like occurrences (after '/' or '\\', or followed by .h/.cpp/.drv/...).
 - Prelude: harness/src/include files that already use g_game / g_world as a word (harness stand-ins) get them
   renamed to g_gameStub / g_worldStub first, so the new globals do not collide.
 - CSV (config/symbols.csv name+notes; config/vtables.csv notes; config/tu_split.csv evidence;
   config/subsystems/*.csv notes/evidence/name columns): per row with the csv module; unchanged rows keep their
   bytes. Address/source/placeholder_name/provisional_path columns are never rewritten.
 - Docs (docs/*.md, docs/research/*.md, .claude/agents/decomp-worker.md; not docs/research/batches/,
   docs/progress-history/, nor DOC_EXCLUDE): classes and globals whole-word; methods only qualified (::OLD) or
   inside a decorated token, since their old names are common words in prose.
"""
import argparse
import collections
import csv
import glob
import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TABLE = os.path.join(ROOT, "config", "class_renames.csv")
REPORT = os.path.join(ROOT, "build", "rename", "apply_report.txt")

CODE_DIRS = ["src", "include", "harness"]
CODE_EXT = {".cpp", ".h", ".c", ".hpp", ".inl", ".inc", ".txt", ".json", ".def", ".asm"}
GOLDEN = "tools/smoke_golden/*/golden.json"
CSV_COLS = {
    "config/symbols.csv": {"name", "notes", "convention"},   # data rows keep their type in convention
    "config/vtables.csv": {"notes"},
    "config/tu_split.csv": {"evidence"},
}
CSV_GLOB_COLS = ("config/subsystems/*.csv", {"notes", "evidence", "name", "note"})
DOC_GLOBS = ["docs/*.md", "docs/research/*.md", "docs/research/formats/*.md", ".claude/agents/decomp-worker.md"]
DOC_EXCLUDE = {
    "docs/research/frontend-widgets-questions.md",   # the user's question sheet (memwatch parses its headings)
    "docs/research/takedawn.md",                      # discusses the old -> new mapping itself
    "docs/research/ps2-map.md",                       # same
}
# docs/research/classes.md is rewritten too; its "Renamed to the PS2 prototype names" table (old -> new) sits
# between the markers below and is left alone (edited by hand).
KEEP_BEGIN, KEEP_END = "<!-- renameclasses: keep -->", "<!-- /renameclasses: keep -->"
PRELUDE = {"g_game": "g_gameStub", "g_world": "g_worldStub"}
# the harness stand-ins that used g_game / g_world as their own names before esc233 (the collision check of --dry
# lists any new one; add it here)
PRELUDE_FILES = {
    "harness/cg1/timer/timer.drv.cpp", "harness/core/loadqueue.drv.cpp", "harness/fx/crashtags.drv.cpp",
    "harness/vehicle/raceposition.drv.cpp", "harness/world/eventdata.drv.cpp", "harness/world/gamedatareset.drv.cpp",
    "harness/world/texanim.drv.cpp", "harness/world/trafficcars.drv.cpp",
}
W = r"A-Za-z0-9_"
PATH_AFTER = re.compile(r"(\*?\.(h|hpp|cpp|c|drv|standins|txt|json|md|inl)\b)")
TOKEN = re.compile(r"[?@][A-Za-z0-9_@$?]+")   # also "@@3VCls@@A" pieces of /ALTERNATENAME strings


def load_table():
    rows = list(csv.DictReader(open(TABLE, encoding="utf-8", newline="")))
    news = {}
    for r in rows:
        news.setdefault(r["new"], set()).add(r["old"])
    olds = {r["old"] for r in rows}
    clash = [n for n in news if n in olds]
    if clash:
        sys.exit(f"refusing: new names that are also old names: {clash}")
    return rows


def alt(names):
    return "|".join(re.escape(n) for n in sorted(names, key=len, reverse=True))


class Renamer:
    def __init__(self, rows):
        self.cg = {r["old"]: r["new"] for r in rows if r["kind"] in ("class", "global")}
        self.m = {r["old"]: r["new"] for r in rows if r["kind"] == "method"}
        self.all = dict(self.cg, **self.m)
        self.word_all = re.compile(rf"(?<![{W}])({alt(self.all)})(?![{W}])")
        self.word_cg = re.compile(rf"(?<![{W}])({alt(self.cg)})(?![{W}])")
        self.qual_m = re.compile(rf"(?<=::)({alt(self.m)})(?![{W}])")
        # decorated: OLD@ after a type code letter, ??0/??1, ??_X, or W4 (only applied inside ?-tokens)
        self.mangled = re.compile(rf"(?:(?<=[UVT])|(?<=\?[01])|(?<=\?_[0-9A-Z])|(?<=W4))({alt(self.cg)})(?=@)")
        self.tok_word = re.compile(rf"(?<![{W}])({alt(self.all)})(?![{W}])")
        self.hits = collections.Counter()           # (old) -> occurrences
        self.files = collections.defaultdict(set)   # old -> files
        self.skipped = collections.Counter()        # path-like skips per old

    def _sub_word(self, rx, text, path, mapping):
        def rep(m):
            s, e = m.span()
            if s and text[s - 1] in "/\\":
                self.skipped[m.group(1)] += 1
                return m.group(0)
            if PATH_AFTER.match(text, e):
                self.skipped[m.group(1)] += 1
                return m.group(0)
            self.hits[m.group(1)] += 1
            self.files[m.group(1)].add(path)
            return mapping[m.group(1)]
        return rx.sub(rep, text)

    def _sub_tokens(self, text, path, word_inside):
        def tok(m):
            t = m.group(0)

            def rep(mm):
                self.hits[mm.group(1)] += 1
                self.files[mm.group(1)].add(path)
                return self.all[mm.group(1)]
            t = self.mangled.sub(rep, t)
            if word_inside:
                t = self.tok_word.sub(rep, t)
            return t
        return TOKEN.sub(tok, text)

    def line(self, line, path, mode):
        """mode: code (everything whole-word) or doc (methods only qualified or inside tokens)."""
        if re.match(r"\s*#\s*include\b", line):
            return line
        if mode == "code":
            line = self._sub_tokens(line, path, word_inside=False)
            return self._sub_word(self.word_all, line, path, self.all)
        line = self._sub_tokens(line, path, word_inside=True)
        line = self._sub_word(self.qual_m, line, path, self.m)
        return self._sub_word(self.word_cg, line, path, self.cg)


def read(path):
    raw = open(path, "rb").read()
    try:
        return raw.decode("utf-8"), "utf-8"
    except UnicodeDecodeError:
        return raw.decode("latin-1"), "latin-1"


def rel(p):
    return os.path.relpath(p, ROOT).replace("\\", "/")


def code_files():
    out = []
    for d in CODE_DIRS:
        for dp, _, fns in os.walk(os.path.join(ROOT, d)):
            for fn in fns:
                if os.path.splitext(fn)[1].lower() in CODE_EXT:
                    out.append(os.path.join(dp, fn))
    out += glob.glob(os.path.join(ROOT, GOLDEN))
    return sorted(out)


def doc_files():
    out = set()
    for g in DOC_GLOBS:
        for p in glob.glob(os.path.join(ROOT, g)):
            if rel(p) not in DOC_EXCLUDE:
                out.add(p)
    return sorted(out)


def csv_files():
    out = [(os.path.join(ROOT, p), cols) for p, cols in CSV_COLS.items()]
    out += [(p, CSV_GLOB_COLS[1]) for p in sorted(glob.glob(os.path.join(ROOT, CSV_GLOB_COLS[0])))]
    return out


def rewrite_text(path, R, mode, prelude):
    text, enc = read(path)
    lines = text.splitlines(keepends=True)
    out = []
    pre_n = 0
    keep = False
    for ln in lines:
        body = ln.rstrip("\r\n")
        eol = ln[len(body):]
        if KEEP_BEGIN in body:
            keep = True
        if keep:
            keep = KEEP_END not in body
            out.append(ln)
            continue
        if prelude:
            body, k = re.subn(rf"(?<![{W}])(g_game|g_world)(?![{W}])", lambda m: PRELUDE[m.group(1)], body)
            pre_n += k
        out.append(R.line(body, rel(path), mode) + eol)
    return text, "".join(out), enc, pre_n


def rewrite_csv(path, cols, R):
    text, enc = read(path)
    lines = text.splitlines(keepends=True)
    if not lines:
        return text, text, enc
    header = next(csv.reader([lines[0]]))
    idx = [i for i, h in enumerate(header) if h in cols]
    out = [lines[0]]
    for ln in lines[1:]:
        body = ln.rstrip("\r\n")
        eol = ln[len(body):]
        rows = list(csv.reader([body]))
        if len(rows) != 1:
            out.append(ln)
            continue
        row = rows[0]
        new = list(row)
        for i in idx:
            if i < len(new) and new[i]:
                new[i] = R.line(new[i], rel(path), "code")
        if new == row:
            out.append(ln)
        else:
            buf = io.StringIO()
            csv.writer(buf, lineterminator="").writerow(new)
            out.append(buf.getvalue() + eol)
    return text, "".join(out), enc


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--force", action="store_true",
                    help="write despite the declared-new-name refusal (finishing a partly applied table)")
    a = ap.parse_args()
    rows = load_table()
    R = Renamer(rows)
    rep = []
    changed = {}

    # collisions: NEW names that already occur (before the rewrite) in code, excluding the prelude names
    news = {r["new"]: r["kind"] for r in rows}
    decl_hits = []
    coll = collections.defaultdict(list)
    cfiles = code_files()
    texts = {p: read(p)[0] for p in cfiles}
    new_rx = re.compile(rf"(?<![{W}])({alt(news)})(?![{W}])")
    probe = Renamer(rows)                       # which old names would still be rewritten in code
    for p, t in texts.items():
        for ln in t.splitlines():
            probe.line(ln, rel(p), "code")
    new_of = {r["old"]: r["new"] for r in rows}
    pending = {new_of[o] for o in probe.hits}   # new names whose old spelling is still in code (not yet applied)
    for p, t in texts.items():
        c = collections.Counter(new_rx.findall(t))
        for n, k in c.items():
            coll[n].append(f"{rel(p)}:{k}")
        for n in c:
            if news[n] == "method" or n in PRELUDE or n not in pending:
                continue
            if re.search(rf"^\s*(class|struct|union|typedef|enum)\s+(\w+\s+)*{re.escape(n)}\b", t, re.M):
                decl_hits.append(f"{n} declared in {rel(p)}")

    for p in cfiles:
        t = texts[p]
        # only before the first application: once the stubs exist, g_game/g_world are the renamed real globals
        use_pre = rel(p) in PRELUDE_FILES and not re.search(r"\bg_(game|world)Stub\b", t)
        old, new, enc, pre_n = rewrite_text(p, R, "code", bool(use_pre))
        if new != old:
            changed[p] = (new, enc, pre_n)
    for p, cols in csv_files():
        old, new, enc = rewrite_csv(p, cols, R)
        if new != old:
            changed[p] = (new, enc, 0)
    doc_pairs = []
    for p in doc_files():
        old, new, enc, _ = rewrite_text(p, R, "doc", False)
        for ln in old.splitlines():
            for r in rows:
                if r["kind"] != "method" and re.search(rf"(?<![{W}]){re.escape(r['old'])}(?![{W}])", ln) \
                        and re.search(rf"(?<![{W}]){re.escape(r['new'])}(?![{W}])", ln):
                    doc_pairs.append(f"{rel(p)}: {r['old']}/{r['new']}: {ln.strip()[:160]}")
        if new != old:
            changed[p] = (new, enc, 0)

    rep.append(f"renameclasses {'--dry' if a.dry else 'apply'}: {len(changed)} files change")
    if decl_hits:
        rep.append("REFUSE: new names already declared:")
        rep += ["  " + d for d in decl_hits]
    rep.append("\n== per old name: occurrences / files (path-like occurrences skipped)")
    for r in rows:
        o = r["old"]
        fs = R.files.get(o, set())
        by_top = collections.Counter(f.split("/")[0] for f in fs)
        rep.append(f"{r['kind']:6} {o:22} -> {r['new']:32} {R.hits[o]:5} occ {len(fs):4} files "
                   f"{dict(by_top)} skipped-path={R.skipped[o]}")
    rep.append("\n== pre-existing occurrences of NEW names in code (before the rewrite)")
    for n, fl in sorted(coll.items()):
        rep.append(f"{n}: {len(fl)} files: {', '.join(fl[:12])}{' ...' if len(fl) > 12 else ''}")
    rep.append("\n== prelude (g_game/g_world -> *Stub)")
    for p, (_, _, k) in sorted(changed.items()):
        if k:
            rep.append(f"  {rel(p)}: {k}")
    rep.append("\n== doc lines naming an old and its new name together (check)")
    rep += ["  " + d for d in doc_pairs]
    rep.append("\n== files")
    for p in sorted(changed):
        rep.append("  " + rel(p))
    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with open(REPORT, "w", encoding="utf-8") as f:
        f.write("\n".join(rep) + "\n")
    print("\n".join(rep[:3]))
    print(f"report: {rel(REPORT)}")
    if decl_hits and changed and not a.force:
        sys.exit(1)
    if not a.dry:
        for p, (new, enc, _) in changed.items():
            with open(p, "w", encoding=enc, newline="") as f:
                f.write(new)


if __name__ == "__main__":
    main()

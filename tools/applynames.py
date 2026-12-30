"""applynames.py: applies the renames of config/name_renames.csv to src, include, harness, port, config and the few tools that name them.

    python tools/applynames.py --batch 1            # dry run: counts, files, problems
    python tools/applynames.py --batch 1 --apply    # rewrite the files
    options: --root DIR (another tree), --csv FILE, --docs (also docs/**/*.md and PROGRESS.md), --safe (without the variables whose place in
    .bss / .data follows from their name), --verbose, --force

Columns of the list: kind (class, function, method, global, constant, member), scope (owning class of a method or member), old, new,
address, evidence, confidence, batch, order_risk.

- All rows of a batch are applied in ONE pass, so exchanged names (A -> B, B -> A) and chains (A -> B, B -> C) come out right. For the
  same reason a batch must not be applied twice: the tool refuses when the batch already looks applied.
- Only whole identifiers are replaced. A name in a path (after a slash, or with a source file's extension behind it) and the path of an
  #include stay: files are renamed by tools/renamefiles.py.
- Decorated names: an identifier behind `?` or `@` is a whole word anyway; a class is also replaced behind its type code
  (`PAVCls@@`, `UCls@@`, `W4Enum@@`), a constructor's or operator's code (`??0Cls@@`, `??_7Cls@@`) and a back-reference digit. The
  back-references themselves count name fragments, so a rename leaves them right, except where the new name repeats a fragment that
  the symbol has already (`?Reset@Foo@@` with Foo -> Reset): the compiler would then write a digit. Such symbols are reported.
- Methods and members are replaced by identifier, whatever stands in front of them. So a row is refused unless every class outside
  harness/ that declares the old name is the scope, a base or a derived class of it, or the name carries its address (Func_E3980).
  The scope column has the class names of before batch 1; the tool follows the batches that are applied already.
- (pb3) A class row with the scope "class" also turns `struct Old` into `class New` (and U into V in decorated names): the word is a part of the
  decorated name, and that decides the place of a class's static variables. Kind "static": a plain global becomes the static variable
  `scope::new` of a class; its declaration in the class, and a decorated name that mentions it, are work for the hand.
- --no-port leaves port/ alone.
- Batch 4 is work for the hand: the names there are shared by unrelated classes. The tool only prints it.
- Applying batch 1 also appends its C_vt_ classes to config/class_renames.csv, where tools/mvplink.py looks up their vtables.
"""
import argparse
import collections
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIRS = ("src", "include", "harness", "port", "config")
TOOLS = ("tools/smoketest.py", "tools/smoke_golden", "tools/gentables.py", "tools/xemurun.py", "tools/datalayout.py")
EXT = {".cpp", ".h", ".c", ".hpp", ".inc", ".csv", ".txt", ".toml", ".json", ".py", ".rsp", ".def"}
SKIP_DIRS = {"build", "node_modules", ".git", "__pycache__"}
SKIP_FILES = {"config/name_renames.csv", "config/file_renames.csv", "config/class_renames.csv"}
KEEP_COLUMNS = {"config/vtables.csv": ("placeholder_name",)}
HISTORY = "config/class_renames.csv"
KINDS = ("class", "function", "method", "global", "constant", "member", "static")
PATH_AFTER = re.compile(r"(?:\.\w+)*\.(?:cpp|c|h|hpp|inc|obj|cod|txt|md|csv|dll|map)\b|[/\\]\w")
TOKEN = re.compile(r"\?[A-Za-z0-9_@$?]+")
INCLUDE = re.compile(r'\s*#\s*include\s*(?:"[^"]*"|<[^>]*>)')
IDENT = re.compile(r"[A-Za-z_]\w*")
COMMENT = re.compile(r"//[^\n]*|/\*.*?\*/", re.S)
CLASS = re.compile(r"\b(?:class|struct|union)\s+(?:__declspec\([^)]*\)\s*)?([A-Za-z_]\w*)\s*(?::\s*([^{};()]*))?\{")
ADDRESSED = re.compile(r"[0-9A-F]{5}")


def load(path, batch=None):
    rows = []
    with open(path, encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f):
            if r["kind"] not in KINDS:
                raise SystemExit("%s: unknown kind %r" % (path, r["kind"]))
            if batch is None or int(r["batch"]) == batch:
                rows.append(r)
    return rows


class Renamer:
    """Applies one set of rows to a text."""

    def __init__(self, rows):
        self.map = {r["old"]: (r["scope"] + "::" if r["kind"] == "static" else "") + r["new"] for r in rows}
        self.types = {r["old"]: r["new"] for r in rows if r["kind"] == "class"}
        rekeyed = "|".join(re.escape(r["old"]) for r in rows if r["kind"] == "class" and r["scope"] == "class")
        self.keyword = re.compile(r"\bstruct(\s+(?:%s)\b)" % rekeyed) if rekeyed else None
        self.key_code = re.compile(r"(?<![a-z])U(?=(?:%s)@)" % rekeyed) if rekeyed else None
        self.hits = collections.Counter()
        self.paths = collections.Counter()
        self.repeats = set()
        self.word = self._rx(r"(?<!\w)(_?)(%s)(?!\w)", self.map)
        # behind a type code, a constructor / operator code or a back-reference digit; a lower-case letter in front of the code means
        # that the letter belongs to a longer identifier
        self.typed = self._rx(r"(?<![a-z])((?<=\?)_?[0-9A-Z]|(?<=W)4|[UVT]|(?<=@)[0-9])(%s)(?=@)", self.types)

    @staticmethod
    def _rx(pattern, names):
        if not names:
            return None
        return re.compile(pattern % "|".join(sorted(map(re.escape, names), key=len, reverse=True)))

    def _token(self, m):
        def rep(k):
            self.hits[k[2]] += 1
            return k[1] + self.types[k[2]]
        tok = m[0]
        new = self.typed.sub(rep, tok) if self.typed else tok
        final = self.word.sub(lambda k: k[1] + self.map[k[2]], new) if self.word else new
        if final != tok:
            self._check_repeat(tok, final)
        return new

    def _check_repeat(self, tok, new):
        """The first ten different fragments are numbered; a second use of one is written as a digit."""
        def dup(s):
            frag = re.findall(r"(?:^\?\?_?[0-9A-Z]|^\?|(?<![a-z])[UVT]|W4|@)([A-Za-z_]\w*)(?=@)", s)
            return len(frag) - len(set(frag))
        if dup(new) > dup(tok):
            self.repeats.add(new)

    def _words(self, text):
        def rep(m):
            before = text[m.start() - 1:m.start()]
            if before == "\\" or (before == "/" and text[m.start() - 2:m.start()] != "//") or PATH_AFTER.match(text, m.end()):
                self.paths[m[2]] += 1
                return m[0]
            self.hits[m[2]] += 1
            return m[1] + self.map[m[2]]
        return self.word.sub(rep, text) if self.word else text

    def line(self, line):
        m = INCLUDE.match(line)
        if m:
            return m[0] + self._words(line[m.end():])
        if self.keyword:
            line = self.keyword.sub(r"class\1", line)
        if "?" in line:
            if self.key_code:
                line = TOKEN.sub(lambda t: self.key_code.sub("V", t[0]), line)
            line = TOKEN.sub(self._token, line)
        return self._words(line)

    def text(self, text, keep=()):
        lines = text.split("\n")
        if not keep:
            return "\n".join(map(self.line, lines))
        header = next(csv.reader([lines[0].rstrip("\r")]))
        kept = [i for i, c in enumerate(header) if c in keep]
        out = [lines[0]]
        for ln in lines[1:]:
            new = self.line(ln)
            if new != ln:
                eol = "\r" if ln.endswith("\r") else ""
                a, b = next(csv.reader([ln.rstrip("\r")])), next(csv.reader([new.rstrip("\r")]))
                for i in kept:
                    if i < len(a):
                        b[i] = a[i]
                new = csv_line(b) + eol
            out.append(new)
        return "\n".join(out)


def csv_line(cells):
    return ",".join('"%s"' % c.replace('"', '""') if re.search(r'[",\n]', c) else c for c in cells)


def files(root, docs=False):
    out = []

    def walk(top, exts):
        for dp, dn, fn in os.walk(os.path.join(root, top)):
            dn[:] = sorted(d for d in dn if d not in SKIP_DIRS)
            for f in sorted(fn):
                if os.path.splitext(f)[1].lower() in exts:
                    out.append(os.path.relpath(os.path.join(dp, f), root).replace("\\", "/"))
    for d in DIRS:
        walk(d, EXT)
    for t in TOOLS:
        if os.path.isfile(os.path.join(root, t)):
            out.append(t)
        else:
            walk(t, EXT)
    if docs:
        walk("docs", {".md"})
        out.append("PROGRESS.md")
    return [f for f in out if f not in SKIP_FILES and os.path.isfile(os.path.join(root, f))]


def read(root, f):
    with open(os.path.join(root, f), encoding="latin-1", newline="") as h:
        return h.read()


class Classes:
    """The members and bases of every class, read from the text (a rough parse: enough to see who declares a name)."""

    def __init__(self):
        self.members = collections.defaultdict(set)
        self.bases = collections.defaultdict(set)

    def add(self, text):
        text = COMMENT.sub(lambda m: re.sub(r"[^\n]", " ", m[0]), text)
        text = re.sub(r"^[ \t]*#.*(?:\\\r?\n.*)*", "", text, flags=re.M)
        for m in CLASS.finditer(text):
            i, depth, flat = m.end(), 1, []
            while i < len(text) and depth:
                ch = text[i]
                if ch == "{":
                    depth += 1
                elif ch == "}":
                    depth -= 1
                    if depth == 1:
                        flat.append(";")
                elif depth == 1:
                    flat.append(ch)
                i += 1
            for s in re.sub(r"\b(?:public|private|protected)\s*:", " ", "".join(flat)).split(";"):
                s = re.sub(r"__declspec\([^)]*\)", " ", s).split("=")[0].strip()
                if not s or s.startswith(("typedef", "friend", "enum")):
                    continue
                k = re.search(r"([A-Za-z_]\w*)\s*\(", s)
                if k:
                    self.members[m[1]].add(k[1])
                    continue
                for part in s.split(","):
                    k = re.search(r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?::\s*\w+)?\s*$", part.strip())
                    if k:
                        self.members[m[1]].add(k[1])
            self.members[m[1]] |= set()
            self.bases[m[1]] |= set(IDENT.findall(m[2] or "")) - {"public", "private", "protected", "virtual"}

    def family(self, cls):
        kids = collections.defaultdict(set)
        for k, bs in self.bases.items():
            for b in bs:
                kids[b].add(k)

        def close(step):
            seen, todo = {cls}, [cls]
            while todo:
                for x in step.get(todo.pop(), ()):
                    if x not in seen:
                        seen.add(x)
                        todo.append(x)
            return seen
        return close(self.bases) | close(kids)

    def declaring(self, name):
        return {c for c, m in self.members.items() if name in m}


def check(rows, texts):
    """-> (errors, warnings)"""
    errors, warnings = [], []
    where = collections.defaultdict(list)
    classes = Classes()
    for f, t in texts.items():
        for w in set(IDENT.findall(t)):
            where[w].append(f)
        if f.startswith(("src/", "include/")) and f.endswith((".cpp", ".h", ".inc")):
            classes.add(t)
    olds = {r["old"] for r in rows}
    if looks_applied(rows, texts):
        errors.append("this batch looks applied already: most old names are gone and their new names are there")
    twice = [o for o, n in collections.Counter(r["old"] for r in rows).items() if n > 1]
    errors += ["%s is in the batch twice" % o for o in twice]
    free = collections.defaultdict(set)
    for r in rows:
        old, new, scope = r["old"], r["new"], r["scope"]
        if not IDENT.fullmatch(new) or not IDENT.fullmatch(old):
            errors.append("%s -> %s: not an identifier" % (old, new))
        if old not in where and not any(re.search(r"(?<=[UVT014@?])%s(?=@)" % re.escape(old), t) for t in texts.values()):
            warnings.append("%s (%s) does not occur in the tree" % (old, r["kind"]))
        if r["kind"] in ("method", "member"):
            family = classes.family(scope)
            others = classes.declaring(old) - family
            if others and not ADDRESSED.search(old):
                errors.append("%s::%s is also declared in %s: rename it by hand" % (scope, old, ", ".join(sorted(others)[:4])))
            for c in sorted(family):
                if new in classes.members.get(c, ()) and new not in olds:
                    errors.append("%s::%s -> %s: %s has that name already" % (scope, old, new, c))
        else:
            free[new].add(old)
            if new in where and new not in olds:
                code = [f for f in where[new] if not f.startswith("config/")]
                (errors if code else warnings).append("%s -> %s: the name exists in %s" % (old, new, ", ".join((code or where[new])[:3])))
    for new, o in free.items():
        if len(o) > 1:
            errors.append("%s would be the name of %s" % (new, ", ".join(sorted(o))))
    return errors, warnings


def looks_applied(rows, texts):
    """Most old names of the batch are gone (but for paths) and their new names are there; names that are both say nothing."""
    news = {r["new"] for r in rows}
    plain = [r for r in rows if r["old"] not in news]
    ren, words = Renamer(plain), set()
    for f, t in texts.items():
        if f not in KEEP_COLUMNS:
            ren.text(t)
        words.update(IDENT.findall(t))
    done = [r for r in plain if not ren.hits[r["old"]] and r["new"] in words]
    return bool(plain) and len(done) * 2 > len(plain)


def current_scopes(rows, everything, batch, texts):
    """The scope column has the names of before batch 1: follow the class renames of the earlier batches that are in the tree already."""
    for b in range(1, batch):
        earlier = [r for r in everything if int(r["batch"]) == b]
        if looks_applied(earlier, texts):
            new = {r["old"]: r["new"] for r in earlier if r["kind"] == "class"}
            for r in rows:
                r["scope"] = new.get(r["scope"], r["scope"])


def history(root, rows):
    """The C_vt_ rows that config/class_renames.csv does not have yet."""
    path = os.path.join(root, HISTORY)
    if not os.path.exists(path):
        return "", ""
    text = read(root, HISTORY)
    have = {ln.split(",")[0] for ln in text.splitlines()}
    eol = "\r\n" if "\r\n" in text else "\n"
    add = "".join("%s,%s,class,name_renames.csv batch %s%s" % (r["old"], r["new"], r["batch"], eol) for r in rows
                  if r["kind"] == "class" and re.fullmatch(r"C_vt_[0-9A-F]{8}", r["old"]) and r["old"] not in have)
    if add and text and not text.endswith("\n"):
        add = eol + add
    return text, add


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--batch", type=int, required=True, choices=(1, 2, 3, 4, 5))
    ap.add_argument("--no-port", action="store_true", help="leave port/ alone")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--root", default=HERE)
    ap.add_argument("--csv")
    ap.add_argument("--docs", action="store_true")
    ap.add_argument("--safe", action="store_true", help="leave out the variables whose place in .bss / .data follows from their name")
    ap.add_argument("--force", action="store_true", help="apply although the check found errors")
    ap.add_argument("--verbose", action="store_true", help="print the count of every name")
    a = ap.parse_args(argv)
    everything = load(a.csv or os.path.join(a.root, "config", "name_renames.csv"))
    rows = [r for r in everything if int(r["batch"]) == a.batch and not (a.safe and r["order_risk"].startswith(".bss"))]
    if a.batch == 4:
        print("batch 4 is renamed by hand (names shared by unrelated classes):")
        for r in rows:
            print("  %-22s %-16s -> %-26s %s" % (r["scope"], r["old"], r["new"], r["evidence"]))
        return 0
    texts = {f: read(a.root, f) for f in files(a.root, a.docs) if not (a.no_port and f.startswith("port/"))}
    current_scopes(rows, everything, a.batch, texts)
    errors, warnings = check(rows, texts)
    ren = Renamer(rows)
    changed = {}
    for f, t in texts.items():
        new = ren.text(t, KEEP_COLUMNS.get(f, ()))
        if new != t:
            changed[f] = new
    for w in warnings:
        print("note:", w)
    for s in sorted(ren.repeats):
        print("note: the new name repeats a fragment, check the decoration by a build:", s[:150])
    for e in errors:
        print("ERROR:", e)
    for r in rows:
        if r["order_risk"]:
            print("order risk: %s -> %s: %s" % (r["old"], r["new"], r["order_risk"]))
    if a.verbose:
        for r in rows:
            print("%6d  %s -> %s" % (ren.hits[r["old"]], r["old"], r["new"]))
    per = collections.Counter(f.split("/")[0] for f in changed)
    print("batch %d: %d names, %d places in %d files (%s); %d mentions in paths left alone" % (
        a.batch, len(rows), sum(ren.hits.values()), len(changed), ", ".join("%s %d" % k for k in sorted(per.items())), sum(ren.paths.values())))
    if errors and not a.force:
        print("nothing written")
        return 1
    if not a.apply:
        print("dry run: nothing written (--apply writes)")
        return 0
    for f, t in changed.items():
        with open(os.path.join(a.root, f), "w", encoding="latin-1", newline="") as h:
            h.write(t)
    old, add = history(a.root, rows)
    if add:
        with open(os.path.join(a.root, HISTORY), "w", encoding="latin-1", newline="") as h:
            h.write(old + add)
        print("%s: %d rows added" % (HISTORY, add.count("\n")))
    print("written")
    return 0


if __name__ == "__main__":
    sys.exit(main())

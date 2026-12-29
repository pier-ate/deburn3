"""Give source files and headers new names, with everything that belongs to them and every reference.

usage: python tools/renamefiles.py [-v]                 dry run: what would move, what needs a look (exit code 1 on an error)
       python tools/renamefiles.py --apply              do it (then: git add -A, and see docs/research/batches/nf1.md)
       python tools/renamefiles.py --left               after --apply: where an old name still stands
       options: --csv FILE (default config/file_renames.csv), --root DIR (another tree, e.g. a scratch copy)

The list has the columns old, new, evidence, confidence; old and new are paths from the repository root without extension, below
src/ or include/. For a row the tool moves
- src/<old>.* and include/<old>.*,
- harness/<folder>/<stem>.*, and in the names of all harness files a middle part made from a stem (`boost.camera_005_src.cpp`),
- docs/matching-notes/src|include/<old>.md and port/src/<old>.*,
and rewrites #include lines (resolved as files, so a file may go to a folder at another depth), include guards, and the names in
config/, tools/, port/, skills/, .claude/, docs/ and comments. History stays as it is: docs/research/batches/, docs/progress-history/,
PROGRESS.md, research/.

A placeholder like C_vt_003AC044 is also the name of a class: it is a file only with an extension, behind a folder that has such a file,
or as part of an object name (`flow__C_vt_..`). A bare `flow_004` is always the file; without an extension its new name gets the folder in
front (`flow/crasheventtitle`), as most new names are ordinary words. A name that several folders have is decided by the folder of the file
it stands in, then by the address of a function near it; if that does not decide it, it is left and listed ("unclear").

Orders that go by name are compared before and after: the link order of the stand-ins of a harness (tools/progress.py sorts them) and the
order of files without an address of their own in the whole-program links (tools/ltcgfull.py). A changed one is listed ("order").
Tests: tools/test_renamefiles.py."""
import argparse
import bisect
import collections
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PLACEHOLDER = re.compile(r"(?:C_vt_[0-9A-Fa-f]{8}|c_vt_[0-9a-f]{8}|[a-z]\w*_[rs]?\d{3}(?:_panelex)?|eaonline_[0-9a-f]{6}|\w+_3a9aec)$")
CLASSLIKE = re.compile(r"[Cc]_vt_[0-9A-Fa-f]{8}$")
TOPS = ("src", "include", "harness", "config", "tools", "port", "docs", "skills", ".claude")
TOPFILES = ("CLAUDE.md", "README.md", "build/lowprio_tus.txt")
HISTORY = ("docs/research/batches/", "docs/progress-history/", "docs/images/", "docs/research/frontend-widgets-questions.md",
           "docs/quality_reviews.json",                    # (only qualitymap.py --record writes it)
           "config/file_renames.csv", "tools/renamefiles.py", "tools/test_renamefiles.py", ".claude/worktrees/",
           "tools/test_srctext.py")                        # (its example is a file with a placeholder name)
TEXT = (".md", ".cpp", ".h", ".c", ".inc", ".py", ".txt", ".csv", ".json", ".keys", ".toml", ".js", ".mjs", ".ts", ".tsx", ".sh", ".html", ".hlsl",
        ".glsl", ".vert", ".frag", ".cmake", ".tsv", ".bat", ".ps1", ".yml", ".yaml")
ROOTS = ("src/", "include/", "harness/", "docs/matching-notes/src/", "docs/matching-notes/include/", "port/src/", "port/include/")
# names that several folders have, where neither the place nor an address decides (looked up by hand): (file, name) -> the row's old path
CLEAR = {("harness/debug/debug_r519.tables.cpp", "C_vt_003B1160"): "src/vehicle/C_vt_003B1160",
         ("harness/net/netsession.p425.cpp", "online_001"): "src/cg1/online/online_001",
         ("include/assets/vehicledb.h", "online_001"): "src/frontend/online/online_001"}
CLEAR.update({(f"harness/net/net_{x}.drv.cpp", "render_010"): "src/frontend/render/render_010" for x in ("002", "004", "005", "r341")})
CLEAR.update({(f, s): "src/render/" + s for f, s in (
    ("harness/assets/assets_004.render008.cpp", "render_008"), ("harness/physics/corona.streak.cpp", "render_007"),
    ("harness/vehicle/vehicle_004.drv.cpp", "render_008"), ("port/include/xtl.h", "render_004"), ("port/render/interp.cpp", "render_007"),
    ("port/render/wideviews.cpp", "render_007"), ("port/xd3d/state.cpp", "render_010"), ("docs/research/pc-port.md", "render_004"),
    ("docs/research/pc-port.md", "render_007"), ("docs/research/pc-port.md", "render_008"))})
INCLUDE = re.compile(r'^(\s*#\s*include\s*)([<"])([^">]+)([">])')
FILE_POST = re.compile(r"(?:_src|_[0-9A-F]{5,6}_\w+)?(?:\.\w+)*\.(?:cpp|h|inc|obj|o|md|drv)\b|\.drv\b|__")


def join(*p):
    return "/".join(x for x in p if x)


def split(p):
    d, _, b = p.rpartition("/")
    return d, b


def norm(p):
    return os.path.normpath(p).replace("\\", "/")


class Row:
    def __init__(self, old, new, line=0):
        self.root, rest = old.split("/", 1)
        self.newroot, newrest = new.split("/", 1)
        self.folder, self.stem = split(rest)
        self.newfolder, self.newstem = split(newrest)
        self.old, self.new, self.line = old, new, line
        self.target = (self.newfolder, self.newstem)


def read_rows(path):
    with open(path, encoding="utf-8", newline="") as f:
        return [Row(r["old"].strip(), r["new"].strip(), i) for i, r in enumerate(csv.DictReader(f), 2)]


def tree_files(root):
    out = []
    for top in TOPS:
        for d, dirs, fs in os.walk(os.path.join(root, top)):
            dirs[:] = [x for x in dirs if x not in ("__pycache__", "node_modules", ".git", "worktrees", "build")]
            out += [os.path.relpath(os.path.join(d, f), root).replace("\\", "/") for f in fs]
    out += [f for f in TOPFILES if os.path.exists(os.path.join(root, f))]
    return sorted(out)


def rel_root(path):
    """(root, folder, file name) of a file in one of the trees that are laid out like src/, else (None, "", "")."""
    for r in ROOTS:
        if path.startswith(r):
            d, b = split(path[len(r):])
            return r, d, b
    return None, "", ""


class Plan:
    def __init__(self, root, rows, files=None, read=None):
        self.root, self.rows = root, rows
        self.files = tree_files(root) if files is None else sorted(files)
        self.fileset = set(self.files)
        self.lower = {f.lower() for f in self.files}
        self._read = read
        self.errors, self.unclear, self.notes, self.gone, self.owner = [], [], [], [], None
        self.by_stem = collections.defaultdict(list)
        for r in rows:
            self.by_stem[r.stem].append(r)
        self.bare = {s for s in self.by_stem if not CLASSLIKE.match(s) and any(PLACEHOLDER.match(r.stem) for r in self.by_stem[s])}
        alts = "|".join(sorted(map(re.escape, self.by_stem), key=len, reverse=True))
        self.stem_rx = re.compile(r"(?<![A-Za-z0-9])(?:%s)(?![A-Za-z0-9])" % alts) if alts else re.compile(r"(?!)")
        self.part_rx = re.compile(r"(?:^|(?<=_))(%s)(?=_|$)" % alts) if alts else self.stem_rx
        self.moves = {}
        self.check_rows()
        self.plan_moves()
        self.names = collections.defaultdict(set)          # base name of a moved file (with and without its last extension) -> new ones
        for a, b in self.moves.items():
            x, y = split(a), split(b)
            self.names[x[1]].add((x[0], y[0], y[1]))
            if x[1].endswith(".cpp"):
                self.names[x[1][:-4]].add((x[0], y[0], y[1][:-4]))
        final = [self.moves.get(f, f) for f in self.files]
        self.stem_count = collections.Counter(os.path.splitext(split(f)[1])[0].lower() for f in final if f.startswith("src/") and f.endswith(".cpp"))
        self.folders = {rel_root(f)[1] for f in self.files if rel_root(f)[0]}

    def read(self, rel):
        if self._read:
            return self._read(rel)
        with open(os.path.join(self.root, rel), encoding="utf-8", errors="surrogateescape", newline="") as f:
            return f.read()

    # --- moves ---------------------------------------------------------------------------------------------------------------------------

    def check_rows(self):
        seen_old, seen_new = {}, {}
        for r in self.rows:
            if r.root not in ("src", "include") or r.newroot != r.root:
                self.errors.append(f"line {r.line}: {r.old} -> {r.new}: must stay below src/ or include/")
            for seen, key in ((seen_old, r.old.lower()), (seen_new, r.new.lower())):
                if key in seen:
                    self.errors.append(f"line {r.line}: {key} stands twice (line {seen[key]})")
                seen[key] = r.line
            if not any(r.old + e in self.fileset for e in (".cpp", ".c", ".h", ".inc")):
                self.errors.append(f"line {r.line}: no file {r.old}.cpp / .c / .h / .inc")
            if not re.fullmatch(r"[a-z0-9/]+", r.newfolder + r.newstem):
                self.errors.append(f"line {r.line}: {r.new}: lower case letters and digits only")

    def row_for(self, folder, stem, root):
        """The row of a file named by its folder and stem: that of the same root, else src/ before include/."""
        rs = [r for r in self.by_stem.get(stem, ()) if r.folder == folder]
        for want in ("include" if root.endswith("include/") else "src", "src", "include"):
            for r in rs:
                if r.root == want:
                    return r
        return None

    def plan_moves(self):
        for f in self.files:
            root, folder, name = rel_root(f)
            if not root:
                continue
            parts = name.split(".")
            r = self.row_for(folder, parts[0], root)
            nf, np = (folder, list(parts)) if not r else (r.newfolder, [r.newstem] + parts[1:])
            if root == "harness/":
                for i in range(1, len(parts) - 1):
                    np[i] = self.part_name(f, folder, parts[i])
            new = join(root[:-1], nf, ".".join(np))
            if new != f:
                self.moves[f] = new
        taken = collections.defaultdict(list)
        for f in self.files:
            taken[self.moves.get(f, f).lower()].append(f)
        for new, olds in sorted(taken.items()):
            if len(olds) > 1 and all(o.startswith("harness/") for o in olds):      # two stand-ins of one new name: with the folder in front
                for o in olds:
                    d, b = split(self.moves.get(o, o))
                    p, q = b.split("."), split(o)[1].split(".")
                    for i in range(1, len(p)):
                        if o in self.moves and p[i] != q[i]:
                            p[i] = self.part_name(o, rel_root(o)[1], q[i], True)
                    self.moves[o] = join(d, ".".join(p)) if o in self.moves else o
        taken = collections.defaultdict(list)
        for f in self.files:
            taken[self.moves.get(f, f).lower()].append(f)
        for new, olds in sorted(taken.items()):
            if len(olds) > 1:
                self.errors.append(f"{new}: more than one file gets this name: {', '.join(olds)}")
        self.moves = {a: b for a, b in self.moves.items() if a != b}

    def part_name(self, f, folder, part, full=False):
        """The new form of a middle part (`camera_005_src`, `screens_024_85590_screens_024_src`); full: with the folders in front."""
        def new(m):
            r = self.part_row(f, folder, m.group(1))
            return m.group(0) if not r else (split(r.newfolder)[1] + "_" if full else "") + r.newstem
        return self.part_rx.sub(new, part)

    def part_row(self, f, folder, stem):
        """The row of a stem in the middle of a harness file's name: what the file #includes decides, then its folder."""
        rs = self.by_stem[stem]
        if len({r.target for r in rs}) > 1:
            inc = {norm(join(split(f)[0], m.group(3))) for m in map(INCLUDE.match, self.read(f).split("\n")) if m}
            hit = [r for r in rs if r.old + ".cpp" in inc]
            same = [r for r in rs if r.folder == folder]
            rs = hit or same or rs
            if len({r.target for r in rs}) > 1:
                self.unclear.append(f"{f}: the {stem} in the file's name")      # (files merged long ago: stays)
                return None
        return rs[0]

    # --- references ----------------------------------------------------------------------------------------------------------------------

    def resolve_include(self, f, spec):
        """(the file an #include names, the folder the name counts from) or (None, None)."""
        for base in (split(f)[0], "include", "src", "harness", "port/include", "port", ""):
            t = norm(join(base, spec))
            if t in self.fileset:
                return t, base
            if t.lower() in self.lower:
                t = next(x for x in self.fileset if x.lower() == t.lower())
                return t, base
        return None, None

    def include_line(self, f, m):
        """The new name in an #include line, or None if it stays."""
        spec = m.group(3)
        t, base = self.resolve_include(f, spec)
        if not t:
            return None
        nt, nf = self.moves.get(t, t), self.moves.get(f, f)
        own = base == split(f)[0] and not (f.startswith("include/") and spec == t[len("include/"):])
        if nt == t and (not own or split(nf)[0] == split(f)[0]):
            return None
        nb = split(nf)[0] if own else base
        if own and "/" not in spec and split(nt)[0] != nb and nt.startswith("include/"):
            return nt[len("include/"):]
        new = os.path.relpath(nt, nb or ".").replace("\\", "/")
        if not own and new.startswith("../"):
            self.errors.append(f"{f}: include {spec} -> {nt} leaves {base}/")
        return new if new != spec else None

    def candidates(self, f, stem, segs, post):
        """The rows a mention can mean: by the folders in front of it, the extension, then the folder of the file it stands in."""
        rs = self.by_stem[stem]
        if segs:
            path = "/".join(segs)
            exact = [r for r in rs if r.folder == path]
            rs = exact or [r for r in rs if (r.folder + "/").endswith("/" + path + "/")]
        if len({r.target for r in rs}) > 1:
            want = "include" if re.match(r"\.h\b", post) else "src"
            rs = [r for r in rs if r.root == want] or rs
        if len({r.target for r in rs}) > 1:
            here = rel_root(f)[1]
            rs = [r for r in rs if r.folder == here] or rs
        return rs

    def by_address(self, lines, n, rs):
        """The rows of the file that has a function whose address stands in this line, or in one of the two beside it."""
        if self.owner is None:
            self.owner = {}
            for r in self.rows:
                if r.old + ".cpp" in self.fileset:
                    for va in re.findall(r"^\s*// FUNCTION: 0x([0-9A-Fa-f]+)", self.read(r.old + ".cpp"), re.M):
                        self.owner[int(va, 16)] = r
        for k in (0, 1, 2):
            near = "\n".join(lines[max(0, n - 1 - k):n + k])
            hit = {id(o): o for o in (self.owner.get(int(v, 16)) for v in re.findall(r"\b0x([0-9A-Fa-f]{5,8})\b", near)) if o in rs}
            if len(hit) == 1:
                return list(hit.values())
        return rs

    def rewrite_line(self, f, line, n, code, lines=()):
        """The line with new names. `code`: end of the part of a C++ line that is code (0 for text), where a bare name is an identifier;
        `lines`: the whole text, for the addresses near a name that several folders have."""
        out, last = [], 0
        for m in self.stem_rx.finditer(line):
            a, b, stem = m.start(), m.end(), m.group(0)
            if a < last:
                continue
            pre = re.search(r"[A-Za-z0-9_.\-/\\]*$", line[last:a]).group(0)
            post = re.match(r"[A-Za-z0-9_.\-]*", line[b:]).group(0)
            lead = re.search(r"([A-Za-z0-9_]*)$", pre).group(1)                   # what is glued to the stem
            if lead and not (lead.endswith("__") or re.search(r"(?:^|__)(?:rep|add)_$", lead)):
                continue
            if post.startswith("_") and not re.match(r"_src\b|_src\.|__|_[0-9A-F]{5,6}_", post):
                continue
            prefix = pre[:len(pre) - len(lead)].replace("\\", "/")
            dots = ""                                                              # "timer." of `timer.audio_001_src.cpp`
            k = re.search(r"((?:[\w\-]+\.)+)$", prefix)
            if k and not prefix.endswith(".."):
                dots, prefix = k.group(1), prefix[:k.start()]
            segs = [s for s in prefix.split("/") if s not in ("", ".", "..")]
            glued = [s for s in lead.split("__") if s] if lead.endswith("__") else []
            segs, rooted = segs + glued if glued else segs, False
            for r in ("docs/matching-notes/src", "docs/matching-notes/include", "port/src", "port/include", "src", "include", "harness"):
                q = r.split("/")
                for i in range(len(segs) - len(q), -1, -1):
                    if segs[i:i + len(q)] == q:
                        segs, rooted = segs[i + len(q):], True
                        break
            infolder = bool(segs) and any(r.folder == "/".join(segs) or r.folder.endswith("/" + segs[-1]) or r.folder == segs[-1]
                                          for r in self.by_stem[stem])
            full = dots + stem + post
            hit = None                                                             # a moved file of just this name (harness files)
            while full and hit is None:
                hs = self.names.get(full)
                if hs and (dots or full.count(".") > 1):
                    here = split(f)[0]
                    pick = [h for h in hs if segs and h[0].endswith("/".join(segs))] or [h for h in hs if h[0] == here] or list(hs)
                    if len({h[2] for h in pick}) == 1:
                        hit = (full, pick[0])
                        break
                full = full[:-1] if full.endswith((".", "-")) else full.rpartition(".")[0] if full.count(".") > 1 else ""
            isfile = infolder or bool(glued) or hit or FILE_POST.match(post)
            if not isfile and (CLASSLIKE.match(stem) or stem not in self.bare):
                continue
            if not isfile and a < code and not re.search(r"[\"']$", line[last:a]):
                self.notes.append(f"{f}:{n}: `{stem}` in code: an identifier? left")
                continue
            rs, whole = [], segs
            while segs and not rs:                                                 # `rep_x__frontend__render__`, `C:/w/obj/`: from the first known folder
                rs = self.candidates(f, stem, segs, post)
                segs = segs if rs else segs[1:]
            if not rs and rooted and whole and "/".join(whole) in self.folders and re.match(r"(?:\.\w+)*\.(?:cpp|h|inc)\b", post):
                self.gone.append(f"{f}:{n}: {(pre + stem + post)[:90]}")           # a file that is no more, whose stem lives on elsewhere
                continue
            if not rs and whole and (CLASSLIKE.match(stem) and not FILE_POST.match(post)):
                continue
            rs = rs or self.candidates(f, stem, [], post)                          # `game_001/game_002`: a list, not a path
            if len({r.target for r in rs}) > 1:
                rs = self.by_address(lines, n, rs)
            if len({r.target for r in rs}) > 1:
                top = rel_root(f)[1].split("/")[0]
                rs = [r for r in rs if r.old == CLEAR.get((f, stem))] or [r for r in rs if r.folder.split("/")[0] == top] or rs
            if not rs or len({r.target for r in rs}) > 1:
                if rs and hit:
                    rs = [r for r in rs if r.folder == rel_root(hit[1][0] + "/x")[1]] or rs
                if not rs or len({r.target for r in rs}) > 1:
                    self.unclear.append(f"{f}:{n}: {(pre + stem + post)[:90]}: " + (", ".join(r.old for r in rs) or "no such folder"))
                    continue
            r = rs[0]
            start = a - len(pre)
            newpre, tail = pre, r.newstem
            was, now = (rel_root(hit[1][0] + "/x")[1], rel_root(hit[1][1] + "/x")[1]) if hit else (r.folder, r.newfolder)
            if segs and now != was:
                oldp, k = "/".join(segs), len(segs)
                newp = now if len(segs) >= len(was.split("/")) else "/".join(now.split("/")[-k:])
                if glued:
                    oldp, newp = oldp.replace("/", "__"), newp.replace("/", "__")
                i = pre.replace("\\", "/").rfind(oldp)
                newpre = pre[:i] + newp + pre[i + len(oldp):]
            if hit and not glued:
                new = hit[1][2]
                newpre = newpre[:len(newpre) - len(dots)] if dots else newpre
                b2 = a - len(dots) + len(hit[0])
                tail, b = new, b2
                if b2 < m.end():
                    b, tail = m.end(), new
            elif not segs and not dots and not glued and not lead:
                here = rel_root(self.moves.get(f, f))[1]
                word = not FILE_POST.match(post)
                quoted = bool(re.search(r"[\"'{,]$", line[last:start] or " "))
                listed = re.search(r"/\{[^{}]*$", line[:start])                     # `src/ai/{ai_003,ai_004}.cpp`
                if (word and not listed) or (not quoted and here != r.newfolder and self.stem_count[r.newstem.lower()] > 1):
                    tail = split(r.newfolder)[1] + "/" + r.newstem
            out.append(line[last:start] + newpre + tail)
            last = b
        if not out:
            return line
        return "".join(out) + line[last:]

    def rewrite(self, f, text):
        cpp = f.endswith((".cpp", ".h", ".c", ".inc"))
        lines, block = text.split("\n"), False
        for i, line in enumerate(lines):
            m = INCLUDE.match(line) if cpp else None
            if m:
                new = self.include_line(f, m)
                head = m.group(0) if new is None else m.group(1) + m.group(2) + new + m.group(4)
                rest = line[m.end():]
                if new is not None and rest.strip():                               # the comment behind it keeps its column if it can
                    gap = len(rest) - len(rest.lstrip())
                    rest = " " * max(1, gap - (len(head) - len(m.group(0)))) + rest.lstrip()
                lines[i] = head + (self.rewrite_line(f, rest, i + 1, 0, lines) if self.stem_rx.search(rest) else rest)
                continue
            code = 0
            if cpp:
                k = line.find("//")
                code = 0 if block else (len(line) if k < 0 else k)
                if "/*" in line[:code]:
                    code = line.find("/*")
                    block = "*/" not in line[code:]
                elif block and "*/" in line:
                    block = False
            if self.stem_rx.search(line):
                lines[i] = self.rewrite_line(f, line, i + 1, code, lines)
        text = "\n".join(lines)
        if cpp and self.guard_rx:
            text = self.guard_rx.sub(lambda m: self.guards[m.group(0)], text)
        return text

    def find_guards(self):
        """{old include guard: new} of the headers whose guard is made from their name (some files ask for a guard of another's header)."""
        self.guards = {}
        for f in self.moves:
            if not f.endswith(".h"):
                continue
            m = re.search(r"^#ifndef (\w+)\r?\n#define \1\b", self.read(f), re.M)
            root, folder, name = rel_root(f)
            r = self.row_for(folder, name.split(".")[0], root)
            if m and r and r.stem.upper() in m.group(1).upper():
                self.guards[m.group(1)] = re.sub(r"\W", "_", r.newfolder + "/" + r.newstem).upper() + "_H"
        self.guard_rx = re.compile(r"\b(?:%s)\b" % "|".join(map(re.escape, self.guards))) if self.guards else None

    def edits(self):
        """{file: new text} of the files whose text changes."""
        out, guards = {}, collections.defaultdict(list)
        self.find_guards()
        for f in self.files:
            if not f.endswith(TEXT) or f.startswith(HISTORY):
                continue
            t = self.read(f)
            n = self.rewrite(f, t)
            if n != t:
                out[f] = n
            if f.endswith(".h") and f.startswith("include/"):
                m = re.search(r"^#ifndef (\w+)\r?\n#define \1\b", n, re.M)
                if m:
                    guards[m.group(1)].append(f)
        for g, fs in guards.items():
            if len(fs) > 1:
                self.errors.append(f"include guard {g}: {', '.join(fs)}")
        return out

    # --- orders --------------------------------------------------------------------------------------------------------------------------

    def harness_orders(self):
        """[(source file, old order, new order)] of the stand-ins whose link order changes."""
        groups = collections.defaultdict(list)
        for f in self.files:
            if f.startswith("harness/") and f.endswith(".cpp"):
                d, b = split(f)
                groups[join(d, b.split(".")[0])].append(f)
        out = []
        for g, fs in sorted(groups.items()):
            old = [x for x in sorted(fs) if not x.endswith(".drv.cpp")]
            new = sorted(old, key=lambda x: self.moves.get(x, x))
            if old != new and "src/" + g[len("harness/"):] + ".cpp" in self.fileset:
                out.append(("src/" + g[len("harness/"):] + ".cpp", old, new))
        return out

    def link_orders(self, targets, rows):
        """[(old order, new order)] of the runs of files of one row and one lowest address, which stand in the order of their paths.
        targets(path) -> addresses, rows: path -> row (tools/ltcgfull.py source_rows)."""
        srcs = [f for f in self.files if f.startswith("src/") and f.endswith(".cpp") and not split(f)[1].startswith("_variant_")]
        key = {}
        for s in srcs:
            v = targets(s)
            key[s] = (rows.get(s, 1 << 32), min(v) if v else 1 << 32)
        order = lambda name: sorted(srcs, key=lambda s: (key[s], os.path.normpath(name(s))))
        a, b = order(lambda s: s), order(lambda s: self.moves.get(s, s))
        out, i = [], 0
        while i < len(a):
            if a[i] != b[i]:
                j = bisect.bisect_right([key[x] for x in a], key[a[i]])
                out.append((a[i:j], b[i:j]))
                i = j
            else:
                i += 1
        return out

    def apply(self, edits):
        for f, t in edits.items():
            with open(os.path.join(self.root, f), "w", encoding="utf-8", errors="surrogateescape", newline="") as h:
                h.write(t)
        for a, b in self.moves.items():
            os.makedirs(os.path.dirname(os.path.join(self.root, b)), exist_ok=True)
            os.rename(os.path.join(self.root, a), os.path.join(self.root, b))


def left(root, rows):
    """Lines that still have an old name after --apply: (file name of a placeholder kind as a file, any place outside history)."""
    p = Plan.__new__(Plan)
    p.by_stem = {r.stem: [r] for r in rows}
    alts = "|".join(sorted(map(re.escape, p.by_stem), key=len, reverse=True))
    rx = re.compile(r"(?<![A-Za-z0-9])(?:%s)(?![A-Za-z0-9])" % alts)
    out = []
    for f in tree_files(root):
        if f.startswith(HISTORY):
            continue
        if rx.search(split(f)[1]):
            out.append((f, 0, "the file's own name"))
        if not f.endswith(TEXT):
            continue
        with open(os.path.join(root, f), encoding="utf-8", errors="replace") as h:
            for n, line in enumerate(h, 1):
                for m in rx.finditer(line):
                    post = line[m.end():]
                    pre = line[:m.start()]
                    if CLASSLIKE.match(m.group(0)) and not re.match(r"(?:_src)?(?:\.\w+)*\.(?:cpp|h|inc|drv|obj)\b|__", post) \
                            and not re.search(r"(?:src|include|harness|flow|screens|online|widgets|camera|hud|audio|ai|race|vehicle|gamemodes)/$|__$", pre):
                        continue                                                    # the class
                    out.append((f, n, line[max(0, m.start() - 40):m.end() + 30].strip()))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--left", action="store_true")
    ap.add_argument("--csv")
    ap.add_argument("--root", default=os.path.dirname(HERE))
    ap.add_argument("-v", action="store_true", help="print every move and every changed line")
    a = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    root = os.path.abspath(a.root)
    rows = read_rows(a.csv or os.path.join(root, "config", "file_renames.csv"))
    if a.left:
        out = left(root, rows)
        for f, n, t in out:
            print(f"{f}:{n}: {t}")
        print(f"{len(out)} places")
        return 1 if out else 0
    p = Plan(root, rows)
    edits = p.edits()
    if a.v:
        for x, y in p.moves.items():
            print(f"move {x} -> {y}")
        for f, t in edits.items():
            for n, (x, y) in enumerate(zip(p.read(f).split("\n"), t.split("\n")), 1):
                if x != y:
                    print(f"{f}:{n}\n  - {x.strip()[:230]}\n  + {y.strip()[:230]}")
    for title, xs in (("unclear (left as it is)", p.unclear), ("note", p.notes), ("gone (no such file any more)", p.gone if a.v else ())):
        for x in xs:
            print(f"{title}: {x}")
    for s, old, new in p.harness_orders():
        base = lambda xs: " ".join(split(x)[1].split(".", 1)[1] for x in xs)
        print(f"order: harness of {s}: {base(old)}\n    -> {base(new)}")
    try:
        sys.path.insert(0, os.path.join(root, "tools"))
        os.environ["B3_SRC_ROOT"] = root
        import harness
        import ltcgfull
        ties = p.link_orders(lambda s: [int(v, 16) for v, _n in harness.find_targets([os.path.join(root, s)])], ltcgfull.source_rows())
        for old, new in ties:
            print(f"order: whole-program link: {' '.join(old)}\n    -> {' '.join(p.moves.get(x, x) for x in new)}")
    except (ImportError, OSError) as e:
        print(f"order: whole-program link not compared ({e})")
    for e in p.errors:
        print("error:", e)
    count = collections.Counter(x.split("/")[0] for x in p.moves)
    print(f"{len(rows)} rows; {len(p.moves)} files move ({', '.join(f'{k} {v}' for k, v in sorted(count.items()))}); "
          f"{len(edits)} files change their text; {len(p.unclear)} unclear; {len(p.gone)} mentions of files that are gone; {len(p.errors)} errors")
    if p.errors:
        return 1
    if a.apply:
        p.apply(edits)
        print("done; next: git add -A, python tools/renamefiles.py --left")
    else:
        print("dry run: nothing written (--apply does it)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

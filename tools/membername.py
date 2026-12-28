"""One game object, one object of ours: names that lie INSIDE a bigger global become places in it (b6x).

usage: python tools/membername.py [--obj g_world ..] [--name N ..] [--skip-file F] [--tsv build/reports/undefdata.tsv] [--apply] [-v]
           dry run without --apply; --obj / --name restrict the names; --skip-file: names that stay (they cost a match)

src/ declared several hundred members of the game's big static objects as globals of their own (`extern float g_worldTime;` is
CB3World +0x20 of g_world 0x60EA00). In a real link each such name is one more object, or an undefined one that reads zero. This
tool replaces the declaration

    extern float g_worldTime;               // 0x0060EA20 ..
by  #define g_worldTime IN_OBJECT(g_world, 0x20, float *)               // 0x0060EA20 ..

(include/core/inobject.h), so every use stays as it is and reaches the byte the game reaches. The same for a second name of an object
src/ defines under another name and type (class f rows of tools/undefdata.py: `name+0x0 in file`).

What it edits: extern declarations in include/, src/ and port/; definitions of such names in src/ (deleted: they were a second object)
and in harness/ (deleted where the macro is visible, else replaced by it). Containers a harness does not define come from
tools/harness.py's support library. Left with a reason: multi-line declarations, names used in __asm, unnamed struct types.
Where the class has a real member at the offset and the TU sees the class, prefer that by hand.
"""
import argparse
import collections
import csv
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datadefs  # noqa: E402
import undefdata  # noqa: E402

ROOT = undefdata.ROOT
# object: (address, end, class key and name). The end is the last byte the game's own code reaches from the object's base.
OBJECTS = {
    "g_vehicleAudioMgr": (0x40E120, 0x40F1A0, "struct CVehicleAudioMgr"),       # (before g_soundMgr, which holds it: the first hit wins)
    "g_soundMgr": (0x40B310, 0x411E78, "class CSoundMgr"),
    "g_calculatedData": (0x44CFC8, 0x44D240, "struct CB3ProfileCalculatedData"),   # (o5x) 0x1B3A0, 0x1B5C0
    "g_profileCopyA": (0x44D240, 0x44D4B8, "struct CB3ProfileCalculatedData"),     # (p3x) 0x1B5C0: rep movsd, 0x9E dwords
    "g_profileCopyB": (0x44D4B8, 0x44D61A, "struct SProfileUnlocks"),              # (p3x) 0x1B5C0: 0x58 dwords and a word
    "g_eventRequest": (0x463AF0, 0x463C68, "class CEventRequest"),     # (o4x) Reset 0x5E6C0 clears it through one pointer
    "g_frontEndRequest": (0x463C78, 0x464018, "struct CFrontEndRequest"),          # (p3x) 0x61B20, 0x61BF0 (+0x39D), 0x61E40, 0x61FC0
    "g_carSlots": (0x464018, 0x464724, "class CCarSlots"),  # +0x400 the front end's textures, +0x63C the HUD's
    "g_game": (0x4A71A0, 0x4D53C0, "struct CB3Game"),          # +0x2E21E, include/game/raceobj.h
    "g_widgetMgr": (0x54FF30, 0x557568, "class CWidgetMgr"),
    "g_screenMgr": (0x559390, 0x5670B0, "class CScreenMgr"),
    "g_netSession": (0x572980, 0x5A3770, "struct CNetSession"),
    "g_world": (0x60EA00, 0x752D88, "class CB3World"),         # +0x144384: 0x1A9C50, 0x1AA100
}
KEY = {k: v[2].split() for k, v in OBJECTS.items()}
INC = '#include "core/inobject.h"'
KEEP = os.path.join(ROOT, "config", "inobject_keep.txt")         # name [tu ..]: stays an object of its own (in those TUs only)


def rd(p):
    return open(os.path.join(ROOT, p), encoding="utf-8", errors="surrogateescape", newline="").read()


def tree_files():
    out = []
    for d in ("include", "src", "harness", "port"):
        for e in ("h", "cpp", "inc"):
            out += glob.glob(os.path.join(ROOT, d, "**", "*." + e), recursive=True)
    out = [os.path.relpath(p, ROOT).replace(os.sep, "/") for p in out]
    return sorted(f for f in out if "_variant_" not in f)


class Tree:
    def __init__(self):
        self.text = {f: rd(f) for f in tree_files()}
        self.files = set(self.text)
        self._inc, self._clo = {}, {}

    def includes(self, f):
        if f not in self._inc:
            l = []
            for m in re.finditer(r'^\s*#\s*include\s+"([^"]+)"', self.text[f], re.M):
                for base in (os.path.dirname(f), "include", "harness", "src", "port/include", os.path.dirname(f).replace("harness", "src", 1)):
                    p = os.path.normpath(os.path.join(base, m.group(1))).replace(os.sep, "/")
                    if p in self.files:
                        l.append(p)
                        break
            self._inc[f] = l
        return self._inc[f]

    def closure(self, f):
        if f not in self._clo:
            seen, todo = set(), [f]
            while todo:
                for p in self.includes(todo.pop()):
                    if p not in seen:
                        seen.add(p)
                        todo.append(p)
            self._clo[f] = seen - {f}
        return self._clo[f]


def split_statement(code):
    """`extern`-less statement text without `;` -> [(prefix up to the name, name, rest)] per declarator, prefix with the base type."""
    parts = datadefs._split_top(code)
    m = re.match(r"^(.*?)\b([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*|\)\s*(?:\[[^\]]*\]\s*)*(?:\(.*\))?\s*(?:\[[^\]]*\]\s*)*)$", parts[0].strip(), re.S)
    if not m or not m.group(1).strip():
        return None
    base = re.sub(r"[\*&(].*$", "", m.group(1), flags=re.S).rstrip()
    out = [(m.group(1), m.group(2), m.group(3).strip())]
    for p in parts[1:]:
        k = re.match(r"^\s*(\**\s*(?:const\s+)?)([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$", p.strip())
        if not k:
            return None
        out.append((base + " " + k.group(1), k.group(2), k.group(3).strip()))
    return out


def pointer_to(pre, post):
    pre = " ".join(pre.split())
    if not post:
        return pre + ("*" if pre.endswith("*") else " *")
    if post.startswith(")"):
        return pre + "(*)" + post
    return pre + (" " if not pre.endswith("*") else "") + "(*)" + post


def macro(name, obj, off, pre, post):
    pt = pointer_to(pre, post)
    if "," in pt:
        return "#define %s (*(%s)((char *)&%s + %#x))" % (name, pt, obj, off)
    return "#define %s IN_OBJECT(%s, %s, %s)" % (name, obj, "%#x" % off if off else "0", pt.replace("0X", "0x"))


def forward(pre):
    m = re.search(r"\b(struct|class|union)\s+([A-Za-z_]\w*)", pre)
    return "%s %s;" % m.groups() if m else None


class Fix:
    def __init__(self, a):
        self.a = a
        self.t = Tree()
        self.names = undefdata.addrcheck.Names()
        self.why, self.full = collections.OrderedDict(), {}
        self.plan()
        self.out = {}
        self.stat = collections.Counter()

    def plan(self):
        """{name: (object, offset, extern line of the object or None)}"""
        skip = set()
        self.own_tus = collections.defaultdict(set)              # TU -> names it keeps as objects of their own
        for f in [KEEP] + (self.a.skip_file or []):
            for l in open(f, encoding="utf-8") if os.path.exists(f) else []:
                w = l.split("#")[0].split()
                if len(w) == 1:
                    skip.add(w[0])
                for tu in w[1:]:
                    self.own_tus[tu].add(w[0])
        self.map = {}
        for n, a in self.names.exp.items():
            if n in OBJECTS or not re.fullmatch(r"g_\w+|k[A-Z]\w+", n) or n in skip:
                continue
            for o, (lo, hi, _k) in OBJECTS.items():
                if lo <= a < hi and n not in self.map:
                    self.map[n] = (o, a - lo, None)
        decls = datadefs.declarations()
        rows = csv.DictReader(open(self.a.tsv, encoding="utf-8"), delimiter="\t") if os.path.exists(self.a.tsv) else []
        for r in rows:
            m = re.match(r"(\w+)\+(0x[0-9a-f]+) in (\S+)", r["detail"])
            if r["class"] != "f" or not m or r["name"] in self.map or r["name"] in skip or m.group(1) == r["name"] + "Data":
                continue
            o, off, f = m.group(1), int(m.group(2), 16), m.group(3)
            if o in self.map or o in OBJECTS:                    # itself a member by now
                base = self.map.get(o, (o, 0))
                self.map[r["name"]] = (base[0], base[1] + off, None)
                continue
            d = self.definition(f, o)
            if not d:
                self.why[r["name"]] = "no one-line definition of %s in %s" % (o, f)
                continue
            self.map[r["name"]] = (o, off, d)
        self.map = {n: v for n, v in self.map.items() if (not self.a.obj or v[0] in self.a.obj or "others" in self.a.obj and v[0] not in OBJECTS)
                    and (not self.a.name or n in self.a.name)}
        self.decls = decls

    def definition(self, f, o):
        """`extern T o;  // 0x..` made of the definition of o in f, or None."""
        for l in self.t.text[f].split("\n"):
            code = l.split("//")[0].rstrip()
            if re.match(r"(?!extern|static|return|typedef)[A-Za-z_][\w:\s\*]*\b%s\b\s*(\[|=|;)" % o, code):
                p = split_statement(re.sub(r"\s*=.*$", "", code).rstrip("; "))
                k = re.search(r"//\s*(0x[0-9A-Fa-f]{8})", l)
                if p and p[0][1] == o:
                    pre = p[0][0].strip()
                    w = pre.rstrip("* ").split()[-1]
                    if not re.match(r"(struct|class)\b", pre) and w not in undefdata.SCALAR and re.search(r"[A-Z]", w):
                        td = next((m.group(1) for t in self.t.text.values() for m in [re.search(r"\btypedef\s+(?:struct\s+|class\s+)?(\w+)\s+%s\s*;" % w, t)] if m), None)
                        if td:
                            pre, w = re.sub(r"\b%s\b" % w, td, pre), td
                        krx = re.compile(r"\b(struct|class)\s+(?:__declspec\s*\(\s*align\s*\(\s*\w+\s*\)\s*\)\s*)?%s\s*(?://[^\n]*\s*)?(:[^;{(]*)?\{" % w)
                        key = next((m.group(1) for t in self.t.text.values() for m in [krx.search(t)] if m), None)
                        if not key:                              # a typedef: the reader's header must have it
                            key = ""
                        pre = (key + " " + pre).strip()
                    fmt = "extern %s%s%s%%s;%s" % (pre, "" if pre.endswith("*") else " ", o, "  // " + k.group(1) if k else "")
                    self.full[o] = fmt % p[0][2]
                    return fmt % re.sub(r"^\[[^\]]*\]", "[]", p[0][2])        # no bound: a harness may define it longer
        return None

    def visible(self, f, n, before):
        """Is the macro of n defined by a header f includes above the given text (a header itself never relies on that)?"""
        if f.endswith(".h") and not f.startswith("harness") or re.search(r"#\s*(undef|define)\s+%s\b" % n, self.t.text[f]):
            return False
        seen = set()
        for m in re.finditer(r'^\s*#\s*include\s+"([^"]+)"', before, re.M):
            for p in self.t.includes(f):
                if p.endswith("/" + os.path.basename(m.group(1))):
                    seen |= {p} | self.t.closure(p)
        return any(n in self.emits.get(p, ()) for p in seen)

    def harness_objects(self):
        """config/harness_objects.csv: a stand-in of the right decorated name and size for every other object the macros name."""
        game = sorted(set(self.names.exp.values()))
        rows = {}
        for n, (o, _off, decl) in self.map.items():
            if not decl:
                continue
            a = self.names.exp[o]
            k = next((x for x in game if x > a + 3), a + 0x40)
            z = max(min(k - a, 0x4000), self.names.sizes.get(o) or 0, 4)
            body = re.sub(r"^extern\s+", "", self.full[o].split("//")[0]).strip()
            m = re.match(r"(struct|class) (\w+)\s*(.*)$", body)
            if m and m.group(3).startswith("*"):
                text = "%s %s; %s %s" % (m.group(1), m.group(2), m.group(2), m.group(3))
            elif m:
                text = "%s %s { public: char m[%#x]; }; %s %s" % (m.group(1), m.group(2), z, m.group(2), m.group(3))
            else:
                text = body
            rows[o] = re.sub(r"\[[A-Za-z_][^\]]*\]", "[64]", text, count=1)
        return rows

    def run(self):
        names = set(self.map)
        rx = re.compile(r"\b(%s)\b" % "|".join(sorted(map(re.escape, names), key=len, reverse=True))) if names else None
        if not rx:
            return
        # pass 1: which files will hold the macro of which name (headers first: a .cpp that sees one drops its own line)
        self.emits = collections.defaultdict(set)
        order = sorted(self.t.files, key=lambda f: (not f.endswith(".h"), f.startswith("harness"), f))
        for f in order:
            if f.startswith("harness"):
                continue
            for l in self.t.text[f].split("\n"):
                if re.match(r"\s*extern\b(?!\s*\"C\")", l) and rx.search(l.split("//")[0]):
                    self.emits[f] |= set(rx.findall(l.split("//")[0]))
        for f in order:
            t = self.t.text[f]
            if f in (self.a.not_file or []):
                continue
            if rx.search(t) or any(re.sub(r"^(src|harness)/", "", f).startswith(tu + ".") for tu in self.own_tus):
                self.edit(f, rx)

    def edit(self, f, rx):
        nl = "\r\n" if "\r\n" in self.t.text[f] else "\n"
        lines = self.t.text[f].split(nl)
        hs = f.startswith("harness")
        stem = re.sub(r"^(src|harness)/", "", f)
        mine = {n for tu, v in self.own_tus.items() if stem == tu + ".cpp" or hs and stem.startswith(tu + ".") for n in v}
        lines = [x for l in lines for x in (self.explode(l) if rx.search(l.split("//")[0]) else [l])]
        out, need, i, changed = [], [], 0, False
        mark = None
        while i < len(lines):
            l = lines[i]
            code = l.split("//")[0]
            i += 1
            hit = next((m for m in rx.finditer(code) if m.group(1) not in mine), None)
            if not hit:
                out.append(l)
                continue
            if "__asm" in code:
                for n in set(rx.findall(code)):
                    self.why[n + " @" + f] = "used in __asm: line %d" % i
            ext = re.match(r"\s*extern\b(?!\s*\"C\")", code) or re.match(r'\s*extern\s+"C"\s+[\w\s\*]+(\[\w*\]\s*)*;', code)
            head = re.sub(r'^extern\s+"C"\s+(?!\{)', "", code.split("=")[0])
            isdef = not ext and re.match(r"(?!return\b|typedef\b|static\b|using\b|if\b|else\b|for\b|while\b|namespace\b|#)[A-Za-z_][\w:<>\s\*&,\[\]\(\)]*$",
                                         re.sub(r";.*", "", head).rstrip()) and not l[:1].isspace() and rx.search(head) and \
                re.search(r"\w[\w\*&>,\s]*[\*&\s,]\b%s\b"% rx.search(head).group(1), head) and (";" in code or "=" in code) and not re.search(r"^\w+\s*\(", code)
            if not ext and not isdef:
                out.append(l)
                continue
            stmt, tail = code, l[len(code):]
            j = i
            depth = lambda s: s.count("{") - s.count("}")  # noqa: E731
            while (";" not in stmt or depth(stmt) > 0) and j < len(lines) and j < i + 400:
                stmt += "\n" + lines[j].split("//")[0]
                j += 1
            body, _s, after = stmt.partition(";") if "{" not in stmt else (stmt[:stmt.rindex(";")], ";", stmt[stmt.rindex(";") + 1:])
            if ext and "\n" in stmt or after.strip():
                for n in set(rx.findall(code)):
                    self.why[n + " @" + f] = "several statements or lines: line %d" % i
                out.append(l)
                continue
            core = re.sub(r"^\s*extern\s+(\"C\"\s+)?", "", body)
            core = core if ext else self.strip_init(core)
            p = split_statement(core)
            if not p or not any(n in self.map for _a, n, _b in p):
                if p is None:
                    for n in set(rx.findall(code)):
                        self.why[n + " @" + f] = "declarator not understood: line %d: %s" % (i, code.strip()[:80])
                out.append(l)
                continue
            if not ext and len(p) > 1 and "=" in body:
                self.why[p[0][1] + " @" + f] = "initialised list: line %d" % i
                out.append(l)
                continue
            i = j
            changed = True
            keep = [x for x in p if x[1] not in self.map or x[1] in mine]
            for pre, n, post in p:
                if n not in self.map or n in mine:
                    continue
                m = re.match(r"\s*(struct|union)\s+(\w+)\s*\{.*\}\s*", pre, re.S)     # the type is defined in the declaration
                if m:
                    out.append(m.group(0).strip() + ";")
                    pre = m.group(2) + " " + pre[m.end():]
                self.stat["%s %s" % (f.split("/")[0], "extern" if ext else "definition")] += 1
                o, off, decl = self.map[n]
                if hs and not ext and f.endswith(".h") and "=" not in body and any(n in v for v in self.own_tus.values()):
                    out.append("#ifdef OWN_%s\n%s%s%s%s;\n#endif" % (n, pre.strip(), "" if pre.strip().endswith("*") else " ", n, post))
                if self.visible(f, n, "\n".join(out)):
                    continue
                if not ext and f in self.emits and n in self.emits[f]:
                    continue                                     # the file's own extern line becomes the macro
                if hs and not ext and not self.used(f, n, rx):
                    continue
                if mark is None:
                    mark = len(out)
                fw = forward(pre)
                if fw and fw not in need:
                    out.append(fw)
                if decl and decl.split("//")[0] not in need:
                    need.append(decl.split("//")[0])
                    if not re.search(r"^\s*extern\b[^\n]*\b%s\b" % o, "\n".join(out), re.M):
                        out.append(decl)
                text = macro(n, o, off, pre, post) + ("  " if tail and not tail[0].isspace() else "") + self.own(tail, [n])
                if f.endswith(".h") and not hs and any(n in v for v in self.own_tus.values()):
                    text = "#ifndef OWN_%s\n%s\n#else\nextern %s%s%s;  // 0x%08X (config/inobject_keep.txt)\n#endif" % (
                        n, text, pre.strip() + ("" if pre.strip().endswith("*") else " "), n, post, self.names.exp[n])
                out.append(text)
                self.emits[f].add(n) if not hs else None
            if keep:
                b = re.sub(r"[\*&(].*$", "", keep[0][0], flags=re.S).rstrip()
                out.append(("extern " if ext else "") + b + " " + ", ".join(k[0][len(b):].strip() + k[1] + k[2] if k[0].startswith(b) else k[1] + k[2]
                                                                             for k in keep) + ";" + ("  " + self.own(tail, [k[1] for k in keep]).strip() if tail.strip() else ""))
        if mine:                                                 # the headers' macros of these names stay out of this file
            use = [n for n in sorted(mine) if any(n in v for h, v in self.emits.items() if h.endswith(".h"))]
            k = next((k for k, l in enumerate(out) if re.match(r'\s*#\s*include\s+["<]', l)), None)
            if use and k is not None:
                out[k:k] = ["#define OWN_%s" % n + ("            // (b6x) config/inobject_keep.txt" if n == use[0] else "") for n in use]
                changed = True
        if not changed:
            return
        if mark is not None and INC not in "\n".join(out) and not any("include/core/inobject.h" == p for p in self.t.closure(f)):
            first = next((k for k, l in enumerate(out) if re.match(r'\s*#\s*include\s+["<]', l)), None)
            if first is None or first > mark:
                first = mark
            out.insert(first, INC)
        self.out[f] = nl.join(out)

    def own(self, tail, names):
        """The comment with the addresses of `names` and no other (tools/portdata.py binds by order, see defdata.own_addresses)."""
        hits = [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]{6,8}\b", tail)]
        want = [self.names.exp.get(n) for n in names]
        if None in want or hits[:len(want)] == want and len(hits) == len(want) or len(names) == 1 and hits[:1] == want or not hits and len(names) > 1:
            return tail
        return "  // " + ", ".join("0x%08X" % x for x in want) + ("" if hits or not tail.strip() else " " + tail.strip().lstrip("/ "))

    @staticmethod
    def explode(l):
        """One line per statement for `float g_a; int g_b;`, one per declarator for `int g_a = 1, g_b = 2;` (file scope only)."""
        code, tail = l.split("//")[0], l[len(l.split("//")[0]):]
        if l[:1].isspace() or not l or re.match(r"(#|typedef|static|return|class|struct\s+\w+\s*\{|void\b.*\)\s*\{)", l):
            return [l]
        if code.count(";") > 1 and "{" not in code and "(" not in code and not code.split(";")[-1].strip():
            out = [x.strip() + ";" for x in code.split(";")[:-1] if x.strip()]
            return [y for x in out[:-1] + [out[-1] + ("  " + tail if tail else "")] for y in Fix.explode(x)]
        if code.count(";") == 1 and "=" in code and "{" not in code and "(" not in code and "," in code:
            m = re.match(r"((?:extern\s+)?(?:const\s+|unsigned\s+|signed\s+|struct\s+)*\w+)\s+(.*);\s*$", code)
            if m:
                return ["%s %s;" % (m.group(1), x.strip()) for x in m.group(2).split(",")]
        return [l]

    @staticmethod
    def strip_init(s):
        k = re.search(r"=(?!=)", s)
        s = s[:k.start()] if k else s
        return re.sub(r"\((?=\s*[\d.\"-]).*\)\s*$", "", s, flags=re.S)       # direct initialisation

    def used(self, f, n, rx):
        """Does harness file f name n outside its own declarations and definitions?"""
        for l in self.t.text[f].split("\n"):
            c = l.split("//")[0]
            if re.search(r"\b%s\b" % n, c) and not re.match(r"\s*extern\b", c):
                if l[:1].isspace() or re.search(r"[=(,{&]\s*(\([^)]*\)\s*)?&?\s*%s\b" % n, c):
                    return True
        # files that include f
        return any(f in self.t.closure(g) and re.search(r"\b%s\b" % n, self.t.text[g]) for g in self.t.files if g.startswith("harness") and g != f) \
            if f.endswith(".h") else False


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--obj", nargs="*")
    ap.add_argument("--name", nargs="*")
    ap.add_argument("--skip-file", action="append")
    ap.add_argument("--not-file", nargs="*", help="files to leave alone (src/vehicle/playercarphysics.cpp: another batch has it open)")
    ap.add_argument("--tsv",default=undefdata.OUT)
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    x = Fix(a)
    x.run()
    for f, t in sorted(x.out.items()):
        if a.v:
            print(f)
            old = set(x.t.text[f].splitlines())
            for l in t.splitlines():
                if l not in old:
                    print("    + " + l[:170])
        if a.apply:
            open(os.path.join(ROOT, f), "w", encoding="utf-8", errors="surrogateescape", newline="").write(t)
    if a.apply:
        p = os.path.join(ROOT, "config", "harness_objects.csv")
        rows = {r["name"]: r["definition"] for r in csv.DictReader(open(p, encoding="utf-8"))} if os.path.exists(p) else {}
        rows.update(x.harness_objects())
        with open(p, "w", encoding="utf-8", newline="") as h:
            w = csv.writer(h, lineterminator="\n")
            w.writerow(["name", "definition"])
            w.writerows(sorted(rows.items()))
    for n, w in x.why.items():
        print("left: %s: %s" % (n, w))
    print("%d names, %d files%s; %s" % (len(x.map), len(x.out), " written" if a.apply else "", dict(x.stat)))


if __name__ == "__main__":
    main()

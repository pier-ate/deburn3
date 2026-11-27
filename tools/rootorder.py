"""(f42o) Visit order of the whole-program link's roots: an early /GL object that calls listed functions first.

LTCG's stack-alignment pass walks the call graph preorder from the roots, roots in link order (objects on the line,
definition order inside an object), and the FIRST visitor of a provider-capable function decides whether it is
entered aligned (ltcg-matching.md "esc698"). ltcgfull's roots are our TUs in game address order. Where the game's
image shows another first visitor (UpdateOnlineScreen 0x8A730 trusts its entry although the plain virtual 0x88CC0
precedes the `and esp,-8` provider 0x96A90 by address: final-link.md "f42m", "f42o"), the functions of
config/ltcgfull_root_order.txt are called, in file order, from one exported function of a generated object that is
the FIRST object on the link line. A call edge is needed: /EXPORT order, a native reference or a linker
/alternatename do not move a root (toys build/agent_f42o/toy r1, r4). The object knows a function only by its
decorated name, so each one is declared again in a fake class of the same name (decl_for); names this module cannot
declare (class arguments by value, enums, nested scopes, special members) are reported and skipped.

Switch: $B3_LTCGFULL_ROOT_ORDER = "1" (config/ltcgfull_root_order.txt) or a list file; unset / "0" = off (the
default: opt-in, another baseline). tools/ltcgfull.py and tools/relink.py read it (ltcgfull.root_order_obj).

usage:
  python tools/rootorder.py --decl '?Slot0@COnlineScreen3ABF84@@UAEXXZ' ..   # the generated source for these names
  python tools/rootorder.py --list                                           # the config list
  python tools/rootorder.py --candidates [--out build/reports/rootorder.tsv] # leads from the game's image (below)

--candidates: game functions that trust their entry alignment (alignscan: no `and esp`, mode ALIGNED, >= 4 call
sites that need alignment) although the walk in address order (direct call graph, roots = functions without a
direct caller) reaches them first along a path with no realigning function, while another direct caller realigns:
`callee  first_path_root  first_caller  realigning_callers`. A lead list: test each row with a relink
(B3_LTCGFULL_ROOT_ORDER=<file with the realigning caller's root> python tools/relink.py ..) and keep it only for a
gain with nothing lost.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
CONFIG = os.path.join(ROOT, "config", "ltcgfull_root_order.txt")
ENV = "B3_LTCGFULL_ROOT_ORDER"


def setting():
    """None (off) or the list file $B3_LTCGFULL_ROOT_ORDER names ("1" = the config file)."""
    v = os.environ.get(ENV, "0")
    if v in ("", "0"):
        return None
    if v == "1":
        return CONFIG
    return v if os.path.isabs(v) else os.path.join(ROOT, v)


def read_list(path=None):
    """Function addresses of a list file, in file order (`0x<va>` first on the line, `#` comments)."""
    out = []
    with open(path or CONFIG, encoding="utf-8") as f:
        text = f.read()
    for line in text.splitlines():
        p = line.split("#", 1)[0].split()
        if p:
            va = int(p[0], 16)
            if va not in out:
                out.append(va)
    return out


# ---------------------------------------------------------------- decorated name -> declaration
_BASIC = {"X": "void", "C": "signed char", "D": "char", "E": "unsigned char", "F": "short", "G": "unsigned short",
          "H": "int", "I": "unsigned int", "J": "long", "K": "unsigned long", "M": "float", "N": "double",
          "_N": "bool", "_J": "__int64", "_K": "unsigned __int64", "_W": "wchar_t"}
_ACCESS = {"A": ("private", False), "E": ("private", True), "I": ("protected", False), "M": ("protected", True),
           "Q": ("public", False), "U": ("public", True)}
_STATIC = {"C": "private", "K": "protected", "S": "public"}
_CC = {"A": "__cdecl", "E": "", "G": "__stdcall", "I": "__fastcall"}     # E = thiscall (no keyword in VC 7.1)


class Unsupported(Exception):
    pass


class _Parser:
    def __init__(self, s, names):
        self.s, self.i, self.names, self.args, self.tags = s, 0, list(names), [], {}

    def peek(self, n=1):
        return self.s[self.i:self.i + n]

    def take(self, n=1):
        v = self.s[self.i:self.i + n]
        if len(v) < n:
            raise Unsupported("truncated name")
        self.i += n
        return v

    def qname(self):
        """One-level class name (a literal `name@` or a back reference digit) followed by the scope's `@`."""
        if self.peek().isdigit():
            k = int(self.take())
            if k >= len(self.names):
                raise Unsupported("bad name back reference")
            name = self.names[k]
        else:
            j = self.s.index("@", self.i)
            name = self.s[self.i:j]
            self.i = j + 1
            if len(self.names) < 10 and name not in self.names:
                self.names.append(name)
        if self.take() != "@":
            raise Unsupported("nested scope")
        if not re.fullmatch(r"[A-Za-z_]\w*", name):
            raise Unsupported("template or special name")
        return name

    def type(self, by_value_ok=False):
        """(C++ type text, kind) at the cursor; kind 'ref' for references, else 'val'."""
        c = self.take()
        if c == "_":
            c += self.take()
        if c in _BASIC:
            return _BASIC[c], "val"
        if c in "PQA":
            cv = self.take()
            if cv not in "AB":
                raise Unsupported("function pointer or cv-qualified pointer")
            t, _k = self.type(True)
            t = ("const " if cv == "B" else "") + t
            if c == "A":
                return t + " &", "ref"
            return t + (" *const" if c == "Q" else " *"), "val"
        if c in "VU":
            name = self.qname()
            key = "class" if c == "V" else "struct"
            if self.tags.setdefault(name, key) != key:
                raise Unsupported("class key conflict")
            if not by_value_ok:
                raise Unsupported("class by value")
            return name, "val"
        raise Unsupported("type code %r" % c)

    def arglist(self):
        out = []
        if self.peek() == "X":
            self.take()
            return out
        while self.peek() != "@":
            if self.peek() == "Z":
                raise Unsupported("varargs")
            if self.peek().isdigit():
                k = int(self.take())
                if k >= len(self.args):
                    raise Unsupported("bad argument back reference")
                out.append(self.args[k])
                continue
            st = self.i
            t = self.type()
            if self.i - st > 1 and len(self.args) < 10:
                self.args.append(t)
            out.append(t)
        self.take()
        return out


def decl_for(sym):
    """A decorated function name as dict(cls, name, access, virtual, static, cc, ret, args=[(type, kind)],
    tags={class name: 'class'|'struct'}); raises Unsupported for forms this module does not declare."""
    m = re.match(r"\?([A-Za-z_]\w*)@(?:([A-Za-z_]\w*)@)?@", sym)
    if not m:
        raise Unsupported("special member, nested scope or C name")
    name, cls = m.group(1), m.group(2)
    p = _Parser(sym, [name] + ([cls] if cls else []))
    p.i = m.end()
    d = dict(cls=cls, name=name, access="public", virtual=False, static=False, tags=p.tags)
    c = p.take()
    if cls is None:
        if c != "Y":
            raise Unsupported("data or unknown code %r" % c)
    elif c in _ACCESS:
        d["access"], d["virtual"] = _ACCESS[c]
        if p.take() != "A":
            raise Unsupported("const / volatile member")
    elif c in _STATIC:
        d["access"], d["static"] = _STATIC[c], True
    else:
        raise Unsupported("member code %r" % c)
    cc = p.take()
    if cc not in _CC:
        raise Unsupported("calling convention %r" % cc)
    d["cc"] = _CC[cc]
    if (cc == "E") != (cls is not None and not d["static"]):
        raise Unsupported("member with an explicit convention / thiscall non-member")
    if p.peek() == "?":
        raise Unsupported("cv-qualified or class return value")
    d["ret"] = p.type()[0]
    d["args"] = p.arglist()
    if p.take() != "Z" or p.i != len(sym):
        raise Unsupported("trailing codes")
    return d


def source(syms):
    """(C++ text of the root object, [(sym, reason)] skipped) for decorated names in visit order."""
    decls, skipped = [], []
    for s in syms:
        try:
            decls.append((s, decl_for(s)))
        except (Unsupported, ValueError) as e:
            skipped.append((s, str(e)))
    tags, classes = {}, {}
    for s, d in list(decls):
        if any(tags.setdefault(n, k) != k for n, k in d["tags"].items()):
            decls.remove((s, d))
            skipped.append((s, "class key conflict"))
    out = ["// generated by tools/rootorder.py (f42o): the functions LTCG's walk visits first, in call order",
           "#pragma inline_depth(0)",      # nothing is expanded into the root (neutral in relinks f42o_r4 / r5)
           # no data of its own: the object pointer is the exported function's parameter
           'extern "C" __declspec(dllexport) void __cdecl B3RootOrder(void *b3_rootorder_p);']
    for _s, d in decls:
        if d["cls"]:
            classes.setdefault(d["cls"], [])
    for n in sorted(set(tags) - set(classes)):
        out.append("%s %s;" % (tags[n], n))
    for n in classes:
        out.append("%s %s;" % (tags.get(n, "struct"), n))
    calls = []
    for s, d in decls:
        proto = "%s %s%s(%s)" % (d["ret"], d["cc"] + " " if d["cc"] else "", d["name"],
                                 ", ".join(t for t, _k in d["args"]) or "void")
        vals = ", ".join(("*(%s *)b3_rootorder_p" % t[:-2].rstrip()) if k == "ref" else "(%s)0" % t
                         for t, k in d["args"])
        if d["cls"] is None:
            out.append(proto + ";")
            calls.append("    %s(%s);      // %s" % (d["name"], vals, s))
        else:
            line = "%s: %s%s;" % (d["access"], "virtual " if d["virtual"] else "static " if d["static"] else "",
                                  proto)
            if line not in classes[d["cls"]]:
                classes[d["cls"]].append(line)
            if d["static"]:
                calls.append("    %s::%s(%s);      // %s" % (d["cls"], d["name"], vals, s))
            else:
                calls.append("    ((%s *)b3_rootorder_p)->%s::%s(%s);      // %s"
                             % (d["cls"], d["cls"], d["name"], vals, s))
    for n, members in classes.items():
        out.append("%s %s {\n%s\n    friend void __cdecl B3RootOrder(void *);\n};"
                   % (tags.get(n, "struct"), n, "\n".join("    " + m for m in members)))
    out.append('extern "C" __declspec(dllexport) void __cdecl B3RootOrder(void *b3_rootorder_p)\n{\n%s\n}'
               % "\n".join(calls))
    return "\n".join(out) + "\n", skipped


def build(out_dir, syms, flags, run):
    """Write out_dir/rootorder.cpp for the decorated names and compile it (flags = ltcgfull's, run = xdk.run):
    (object path or None, skipped)."""
    text, skipped = source(syms)
    if len(skipped) == len(syms):
        return None, skipped
    src, obj = os.path.join(out_dir, "rootorder.cpp"), os.path.join(out_dir, "rootorder.obj")
    with open(src, "w") as f:
        f.write(text)
    if os.path.exists(obj):
        os.remove(obj)
    r = run("cl", ["/nologo", "/c", *flags, src, "/Fo" + obj], capture_output=True, text=True)
    if not os.path.exists(obj):
        sys.exit("rootorder.cpp failed:\n" + r.stdout + r.stderr)
    return obj, skipped


# ---------------------------------------------------------------- leads from the game's image
def candidates(lo=0x11000, hi=0x1CF000, min_sites=4):
    import alignscan
    sys.setrecursionlimit(100000)
    starts = [f for f in alignscan.starts() if lo <= f < hi]
    sset = set(starts)
    sim, callees, callers = {}, {}, {}
    for f in starts:
        s = sim[f] = alignscan.simulate(f)
        out = []
        for c in sorted(s["calls"], key=lambda c: c[0]) if s else []:
            if c[1] in sset and c[1] != f:
                out.append(c[1])
                callers.setdefault(c[1], set()).add(f)
        callees[f] = out
    parent, root_of = {}, {}

    def walk(f, par, root):
        st = [(f, par)]
        while st:
            g, p = st.pop()
            if g in parent:
                continue
            parent[g], root_of[g] = p, root
            st.extend((c, g) for c in reversed(callees[g]))

    for f in starts:
        if f not in callers:
            walk(f, None, f)
    for f in starts:        # cycles without a root
        if f not in parent:
            walk(f, None, f)
    idx = alignscan.callers_index_cached()

    def realigns(f):
        return bool(sim[f]) and sim[f]["kind"].startswith("realign")

    def chain_realigns(f):
        while f is not None:
            if realigns(f):
                return True
            f = parent[f]
        return False

    rows = []
    for c in starts:
        if not sim[c] or realigns(c) or parent[c] is None:
            continue
        a = alignscan.analyse(c, idx)
        need = [t for t in callees[c] if sim[t] and (realigns(t) or sim[t]["kind"] == "ebp8"
                                                    or alignscan.analyse(t, idx)["mode"] == "ALIGNED")]
        if not a or a["mode"] != "ALIGNED" or len(need) < min_sites or chain_realigns(parent[c]):
            continue
        good = sorted(q for q in callers.get(c, ()) if q != parent[c] and chain_realigns(q))
        if good:
            rows.append((c, root_of[c], parent[c], good, sorted({root_of[q] for q in good})))
    return rows


def main(argv=None):
    import argparse
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--decl", nargs="+", metavar="SYM", help="print the generated source for decorated names")
    ap.add_argument("--list", action="store_true", help="print the list file's addresses")
    ap.add_argument("--candidates", action="store_true", help="leads from the game's image")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "rootorder.tsv"))
    a = ap.parse_args(argv)
    if a.decl:
        text, skipped = source(a.decl)
        print(text)
        for s, why in skipped:
            print("// skipped %s: %s" % (s, why))
    if a.list:
        for va in read_list(setting() or CONFIG):
            print("0x%06X" % va)
    if a.candidates:
        rows = candidates()
        os.makedirs(os.path.dirname(a.out), exist_ok=True)
        with open(a.out, "w") as f:
            f.write("callee\tfirst_root\tfirst_caller\trealigning_callers\ttheir_roots\n")
            for c, r, p, good, roots in rows:
                line = "0x%06X\t0x%06X\t0x%06X\t%s\t%s" % (c, r, p, " ".join("0x%06X" % g for g in good),
                                                          " ".join("0x%06X" % g for g in roots))
                f.write(line + "\n")
                print(line)
        print("%d candidates -> %s" % (len(rows), a.out))
    return 0


if __name__ == "__main__":
    sys.exit(main())

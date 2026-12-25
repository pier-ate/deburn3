"""Write the definitions tools/undefdata.py finds missing into the src/ file that owns each object (b5x).

usage: python tools/defdata.py [DIR] --class b c .. [--tu S ..] [--name N ..] [--skip-file F] [--apply] [--list F]
           dry run without --apply: counts, and the reason for every object it leaves
           --skip-file  names (first word of a line, `#` comments) that must stay as they are: they cost a match
           --list F     writes the names it defined (or would define), `name<TAB>owner<TAB>changed harness files`
       python tools/defdata.py --undo N .. [--apply]     takes definitions out of the blocks again (the harness keeps its
           `extern`; put the driver's definition back by hand or from the copy)

Where they go: one block at the end of the owning .cpp, behind every function, so the compiler sees no value while it compiles
the functions above (a const scalar would otherwise fold) and no symbol gets another number. Order in the block: objects with
bytes in the file by address, zero-initialised ones by address, then those a start-up initialiser fills, in the order of the
game's .CRT$XCU table. The `extern` lines above stay.
What it writes per class (tools/undefdata.py):
  b  `T g_x;`      c, d  `T g_x = value;` for plain scalars and arrays (tables over 64 values go to an .inc file beside the
  source, written by tools/gentables.py's rules: `--check` there)      e  only strings: `const char *g_x = "..";`
  s  the expression the game's initialiser computes (movss / addss / subss / mulss / divss over pool literals and globals);
     a plain literal is wrapped in StartValue() (include/core/startvalue.h), which keeps it a start-up value as in the game
Harness: every TU whose harness contains the owner file (its own, or one that #includes it) must not define the object a second
time, so the definitions in harness/<tu>.*.cpp become `extern` declarations. A definition in a harness file several TUs share
is left alone, and the object with it (reason `shared harness file`).
Left alone, with the reason printed: two declarations of different types, `const` on an object of .data or the reverse,
class types with a constructor and bytes in the file (include/core/vec4init.h), unknown owner, a type the owner cannot see.
"""
import argparse
import bisect
import collections
import glob
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datadefs  # noqa: E402
import tablesize  # noqa: E402
import undefdata  # noqa: E402

ROOT = undefdata.ROOT
BEGIN = "// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ===="
END = "// ==== end of data ===="
POOL = (0x3B1684, 0x3B2354)
ADDR = re.compile(r"//\s*0x([0-9A-Fa-f]{8})\b")


# ------------------------------------------------------------ start-up expressions

def expressions(R, fn, name_of):
    """{address: C expression} of the floats / dwords a straight-line initialiser stores, or None."""
    reg, mem, out = {}, {}, {}
    prec = {}

    def lit(a):
        return undefdata.literal(R.file.read(a, 4), "float")

    def loc(op):
        m = re.search(r"\[(.*)\]", op)
        if not m:
            return None
        s = m.group(1).replace(" ", "")
        if re.fullmatch(r"0x[0-9a-f]+", s):
            return int(s, 16)
        if s == "esp" or s.startswith("esp+"):
            return ("sp", int(s[4:], 0) if "+" in s else 0)
        return None

    def val(op):
        op = op.strip()
        if "[" not in op:
            return reg.get(op) if not re.fullmatch(r"-?(0x[0-9a-f]+|\d+)", op) else undefdata.literal(
                struct.pack("<I", int(op, 0) & 0xFFFFFFFF), "float")
        p = loc(op)
        if p in mem:
            return mem[p]
        if isinstance(p, int):
            if POOL[0] <= p < POOL[1]:
                return lit(p)
            n = name_of(p)
            return n if n else None
        return None

    def paren(e, need):
        return "(" + e + ")" if prec.get(e, 9) < need else e
    ins = R.img.func(fn) or []
    for i in ins:
        o = [x.strip() for x in i.op_str.split(",")] if i.op_str else []
        m = i.mnemonic
        if m == "ret":
            return out
        if m in ("push", "pop", "int3", "nop", "and", "sub") and (not o or "xmm" not in o[0]) and m not in ("mov",):
            if m in ("and", "sub") and o[0] != "esp":
                return None
            continue
        if m == "mov" and o[0] == "ebp" or m == "mov" and o[0] == "esp":
            continue
        if m == "xorps" and o[0] == o[1]:
            reg[o[0]] = "0.0f"
        elif m in ("movss", "movaps", "mov"):
            v = val(o[1])
            if v is None:
                return None
            if "[" in o[0]:
                p = loc(o[0])
                if p is None:
                    return None
                mem[p] = v
                if isinstance(p, int):
                    out[p] = v
            else:
                reg[o[0]] = v
        elif m in ("addss", "subss", "mulss", "divss"):
            x, y = reg.get(o[0]), val(o[1])
            if x is None or y is None:
                return None
            if m == "addss":
                e, pr = "%s + %s" % (x, paren(y, 1)), 1
            elif m == "subss":
                e, pr = "%s - %s" % (x, paren(y, 2)), 1
            elif m == "mulss":
                e, pr = "%s * %s" % (paren(x, 2), paren(y, 3)), 2
            else:
                e, pr = "%s / %s" % (paren(x, 2), paren(y, 3)), 2
            prec[e] = min(pr, prec.get(e, 9))
            reg[o[0]] = e
        else:
            return None
    return None


# ------------------------------------------------------------ text of a definition

def bare(t):
    """C text without its comments."""
    return re.sub(r"/\*.*?\*/", " ", re.sub(r"//[^\n]*", "", t), flags=re.S)


floaty = undefdata.floaty
CODES = {"float": "M", "int": "H", "unsigned int": "I", "short": "F", "unsigned short": "G", "UTF16": "G", "char": "D",
         "signed char": "C", "unsigned char": "E", "bool": "_N", "long": "J", "unsigned long": "K", "CgsID": "_K"}
VECS = {"CVec2": 2, "CVec2f": 2, "CFeTextScale": 2, "CVec4": 4, "CHullVec": 4, "CMatrix": 4}     # class -> floats per element


def cstr(z):
    s = ""
    for c in z:
        s += {10: "\\n", 9: "\\t", 13: "\\r", 34: '\\"', 92: "\\\\"}.get(c) or (chr(c) if 32 <= c < 127 else "\\%03o" % c)
    return '"%s"' % s


class Writer:
    def __init__(self, d):
        self.R = undefdata.Rows(d)
        self.rows, _ = self.R.build()
        self.by_name = {r["name"]: r for r in self.rows}
        self.mangles = collections.Counter(i for _dem, i in {m: v for m, v in undefdata.unresolved(d)[0].items()
                                                             if "__opaque" not in m}.values())
        self.defined = undefdata.defined(set(self.R.names.exp))
        self.incs = {}

    def visible_decl(self, r):
        """The declaration of the object the owner TU sees (its own extern or a header's), else (None, reason)."""
        tu, ds = r["owner"], self.R.decls.get(r["name"], [])
        seen = datadefs.includes_closure(tu)
        own = [d for d in ds if d["file"] == tu] or [d for d in ds if d["file"] in seen]
        if own:
            return own[0], None
        if not ds:
            return None, "no single-line declaration"
        d = ds[0]
        miss = datadefs.missing_names(tu, d["spec"] + " " + d["decl"], r["name"])
        if miss:
            return None, "owner cannot see " + ", ".join(sorted(set(miss)))
        return d, None

    def number(self, tu, x):
        """Value of an array bound: a number, or a constant the TU sees (`kNum = 47`, `#define NUM 47`), else 0."""
        if re.fullmatch(r"0x[0-9a-fA-F]+|\d+", x):
            return int(x, 0)
        self.complete(tu, "int")
        if not re.fullmatch(r"\w+", x):                       # `NUM_ROWS + 1`, `33 * 8`, `0x0C - 0x04`
            v = re.sub(r"[A-Za-z_]\w*", lambda m: str(self.number(tu, m.group(0)) or "x"), re.sub(r"0x[0-9a-fA-F]+", lambda m: str(int(m.group(0), 16)), x))
            return eval(v) if re.fullmatch(r"[\d\s+*()-]+", v) else 0  # noqa: S307
        m = re.search(r"\b%s\s*=\s*(0x[0-9a-fA-F]+|\d+)\s*[,;}\n/]|#\s*define\s+%s\s+(0x[0-9a-fA-F]+|\d+)\b" % (x, x), self.incs[tu])
        if m:
            return int(m.group(1) or m.group(2), 0)
        m = re.search(r"\b%s\s*=\s*([A-Za-z_]\w*)\s*[,;}\n/]" % x, self.incs[tu])
        if m:
            return self.number(tu, m.group(1))
        m = re.search(r"\benum\b[^{;]*\{([^}]*?)(?<!\w)%s\s*[,}/\n]" % x, self.incs[tu])
        if m:                                                 # an enumerator without a value: count from the last one with a value
            n = 0
            for p in re.sub(r"//[^\n]*", "", m.group(1)).split(","):
                k = re.search(r"=\s*(0x[0-9a-fA-F]+|\d+)", p)
                n = int(k.group(1), 0) + 1 if k else n + 1 if p.strip() else n
            return n
        return 0

    def complete(self, tu, t):
        """Does the TU (or a header it includes) hold the body of type t, or a typedef of it?"""
        if tu not in self.incs:
            self.incs[tu] = "\n".join("\n".join(datadefs._lines(os.path.join(ROOT, f))) for f in datadefs.includes_closure(tu) | {tu})
        w = re.escape(t)
        return bool(re.search(r"\b(struct|class|union|enum)\s+(__declspec\s*\([^;{]*?\)\s*\)?\s*)?%s\b\s*(:[^;{]*)?(//[^\n]*)?\s*\{" % w, self.incs[tu])
                    or re.search(r"\btypedef\b[^;]*\b%s\s*;" % w, self.incs[tu]) or t in ("CVec2", "CVec4", "CMatrix", "DWORD", "UTF16"))

    def text(self, r, alias=False):
        """(definition text without the address comment, None) or (None, reason)."""
        if r["owner"] == "?" or not os.path.exists(os.path.join(ROOT, r["owner"])):
            return None, "owner unknown"
        if self.mangles[r["name"]] > 1:
            return None, "declared with different types"
        d, why = self.visible_decl(r)
        if not d:
            return None, why
        spec, decl = d["spec"], d["decl"]
        if "*" in spec:                                          # `const char *const g_x[]`
            k = spec.index("*")
            spec, decl = spec[:k].strip(), spec[k:] + " " + decl
        t = undefdata.plain(spec)
        if r["name"].startswith("g_k") and POOL[0] <= r["addr"] < POOL[1]:
            return None, "a literal of the compiler's own pool, read through a name to keep it opaque"
        dims0 = {tuple(re.findall(r"\[\s*(\w+)\s*\]", x["decl"])[:1]) for x in self.R.decls.get(r["name"], [])} - {()}
        if len({int(x[0], 0) if re.fullmatch(r"0x[0-9a-fA-F]+|\d+", x[0]) else x[0] for x in dims0}) > 1:
            return None, "declared with different bounds"
        if dims0 and re.search(r"\[\s*\]", decl):               # the bound another declaration gives
            decl = re.sub(r"\[\s*\]", "[%s]" % next(iter(dims0))[0], decl, count=1)
            unit = 4 if "*" in decl else undefdata.SCALAR.get(t) or undefdata.SIZES.get(t) or self.R.names.sizes.get(t) or 0
            dd = [x for x in re.findall(r"\[\s*(\w+)\s*\]", decl)]
            if not unit or not all(self.number(r["owner"], x) for x in dd):
                return None, "bound is a named constant: by hand"
            for x in dd:
                unit *= self.number(r["owner"], x)
            r["size"] = unit
        elif "[" in decl and not re.search(r"\[\s*\]", decl):   # the declared bound, named constants resolved
            self.complete(r["owner"], t)
            unit = (4 if "*" in decl else undefdata.SCALAR.get(t) or undefdata.SIZES.get(t) or (self.layout(r["owner"], t) or (0, 0))[1]
                    or self.R.names.sizes.get(t) or 0)
            for x in re.findall(r"\[([^\]]*)\]", decl):
                unit *= self.number(r["owner"], x.strip())
            if unit:
                r["size"] = unit
            elif r["cls"] != "b":
                return None, "bound is a named constant: by hand"
        if t not in undefdata.SCALAR and "*" not in decl and not self.complete(r["owner"], t):
            return None, "owner sees only a forward declaration of " + t
        if t in VECS and "*" not in decl and r["cls"] in "cd":
            return self.vector(r, t)
        ptr = "*" in decl
        const = bool(re.search(r"\bconst\b", decl.split("*")[-1])) if ptr else bool(re.search(r"\bconst\b", spec))
        a, size = r["addr"], r["size"]
        if const and r["cls"] in "bs":
            return None, "const, but zero or written at start-up in the game"
        dims = re.findall(r"\[([^\]]*)\]", decl)
        alias = alias or r["cls"] not in "bs" and const != (r["sec"] == ".rdata")
        unit = 4 if ptr else undefdata.SCALAR.get(t) or undefdata.SIZES.get(t) or (self.layout(r["owner"], t) or (0, 0))[1] or self.R.names.sizes.get(t)
        if dims and not dims[0].strip():
            if not unit:
                return None, "bound unknown"
            for x in dims[1:]:
                if not re.fullmatch(r"\s*(0x[0-9a-fA-F]+|\d+)\s*", x):
                    return None, "bound unknown"
                unit *= int(x, 0)
            n = size // unit
            if not n:
                return None, "bound unknown"
            decl = re.sub(r"\[\s*\]", "[%d]" % n, decl, count=1)
            size = n * unit
        if alias:
            if r["cls"] in "bs":
                return None, None
            return self.aliased(r, t, ptr, dims, size, t in ("char", "int", "unsigned int") and not ptr and size % 4 == 0 and a % 4 == 0
                                and any(floaty(self.R.file.read(a + k, 4)) for k in range(0, size, 4)))
        ext = "extern " if const and not ptr or const else ""
        spec = re.sub(r"\b(?:struct|class)\s+", "", spec)         # `struct CTexture *g_x;`: portbuild.py skips the elaborated form
        head = "%s%s %s" % (ext, spec, decl)
        if r["cls"] == "b":
            return head + ";", None
        if r["cls"] == "s":
            return self.startup(r, t, ptr, dims, spec, decl)
        g = self.R.file.read(a, size)
        if not ptr and t not in undefdata.SCALAR:
            return self.structs(r, t, head, size, dims)
        if r["cls"] == "e":
            if not ptr or t != "char" and t != "const char":
                if not (ptr and re.search(r"\bchar\b", spec)):
                    return None, "pointers to functions or objects: by hand"
            vals = []
            for k in range(0, size, 4):
                p = struct.unpack("<I", g[k:k + 4])[0]
                if not p:
                    vals.append("0")
                    continue
                z = undefdata.addrcheck.cstring(self.R.File_img(), p, False)
                if not (datadefs.RDATA[0] <= p < datadefs.RDATA[1]) or not all(32 <= c < 127 or c in (9, 10, 13) for c in z[:-1]):
                    return None, "pointers to something else than text"
                vals.append(cstr(z[:-1]))
        else:
            if ptr:
                return None, "numbers behind a pointer type"
            if t not in undefdata.SCALAR:
                return None, "class type with bytes in the file: " + t
            z = undefdata.SCALAR[t]
            vals = [self.lit(a + k, g[k:k + z], t) for k in range(0, size, z)]
            if t == "char" and a % 4 == 0 and size % 4 == 0 and any(floaty(g[k:k + 4]) for k in range(0, size, 4)):
                return self.aliased(r, t, ptr, dims, size, True)
            if t in ("int", "unsigned int", "long", "unsigned long") and not re.match(r"g_(vs|ps|blurVS|2dVS|2dPrim)", r["name"]):
                if any(floaty(g[k:k + 4]) for k in range(0, size - 3, 4)):
                    return self.aliased(r, t, ptr, dims, size, True)
        if not dims:
            return "%s = %s;" % (head, vals[0]), None
        nums = [self.number(r["owner"], x) for x in re.findall(r"\[\s*(\w+)\s*\]", decl)]
        if len(nums) != decl.count("[") or not all(nums):
            return None, "bound is a named constant: by hand"
        z = 1
        for x in nums:
            z *= x
        if len(vals) != z:
            return None, "bound is a named constant: by hand"
        inner = nums[1:]
        w = 1
        for x in inner:
            w *= x
        if w > 1 and len(inner) == 1:
            vals = ["{ %s }" % ", ".join(vals[k:k + w]) for k in range(0, len(vals), w)]
        elif w > 1:
            return None, "three dimensions"
        if len(vals) * w > 256:
            return None, "table with %d values" % (len(vals) * w)
        one = "%s = { %s };" % (head, ", ".join(vals))
        if len(one) <= 110:
            return one, None
        lines, cur = ["%s = {" % head], "   "
        for v in vals:
            if len(cur) + len(v) + 2 > 120:
                lines.append(cur)
                cur = "   "
            cur += " %s," % v
        return "\n".join(lines + [cur, "};"]), None

    def lit(self, a, b, t):
        """The value of one element, as StartValue(..) when start-up code writes another one over the file's bytes (0x4053B0)."""
        now = bytes(self.R.gmem[a:a + len(b)])
        if t == "float" and now != b and len(now) == 4:
            return "StartValue(%s)" % undefdata.literal(now, t)
        return undefdata.literal(b, t)

    def layout(self, tu, t, deep=0):
        """[(offset, element type, dims, name)], size, alignment of a plain struct, or None: only fields this file can write
        (numbers, text pointers, such structs), no base, constructor or virtual."""
        m = re.search(r"\b(?:struct|class)\s+%s\b\s*(?://[^\n]*)?\s*\{" % re.escape(t), self.incs[tu])
        if not m or deep > 3:
            return None
        s, i, n = self.incs[tu], m.end(), 1
        while n and i < len(s):
            n += (s[i] == "{") - (s[i] == "}")
            i += 1
        body = re.sub(r"/\*.*?\*/", "", re.sub(r"//[^\n]*", "", s[m.end():i - 1]), flags=re.S)
        while re.search(r"\{[^{}]*\}", body):
            body = re.sub(r"\{[^{}]*\}", ";", body)
        if re.search(r"\bvirtual\b|\bstatic\b|\bunion\b|:\s*\d|(?<![\w~])%s\s*\(" % re.escape(t), body):
            return None
        out, at, al = [], 0, 1
        for st in body.split(";"):
            st = re.sub(r"\b(public|private|protected)\s*:", "", st).strip()
            if not st or "(" in st and not re.search(r"\[[^\]]*\(", st):
                continue
            m = re.match(r"((?:const\s+|unsigned\s+|signed\s+)*\w+(?:\s+(?:int|char|short|long|const)\b)?)\s*(.*)$", st, re.S)
            ft = undefdata.plain(m.group(1))
            if ft in ("unsigned", "UINT", "DWORD"):
                ft = "unsigned int"
            for d in datadefs._split_top(m.group(2)):
                dims = [self.number(tu, x.strip()) for x in re.findall(r"\[([^\]]*)\]", d)]
                nm = re.sub(r"\[.*", "", d.strip(), flags=re.S).strip()
                if not all(dims) or not re.fullmatch(r"\**\s*(const\s+)?\w+", nm):
                    return None
                if "*" in nm:
                    if ft != "char" or nm.count("*") > 1:
                        return None
                    e, z, a = "char*", 4, 4
                elif ft in undefdata.SCALAR:
                    e, z = ft, undefdata.SCALAR[ft]
                    a = z
                else:
                    sub = self.layout(tu, ft, deep + 1)
                    if not sub:
                        return None
                    e, z, a = ft, sub[1], sub[2]
                k = 1
                for x in dims:
                    k *= x
                at = (at + a - 1) // a * a
                out.append((at, e, dims, nm.lstrip("* ")))
                at, al = at + k * z, max(al, a)
        return (out, (at + al - 1) // al * al, al) if out else None

    def fields(self, tu, t, g):
        """`{ .. }` for the bytes g of one plain struct, or None when a value does not fit its field's type."""
        lay, _z, _a = self.layout(tu, t)
        used, out = bytearray(len(g)), []
        for off, e, dims, _nm in lay:
            z = 4 if e == "char*" else undefdata.SCALAR.get(e) or self.layout(tu, e)[1]
            n = 1
            for x in dims:
                n *= x
            used[off:off + n * z] = b"\1" * (n * z)
            vals = []
            if e == "char" and dims and g[off] and re.fullmatch(rb"[ -~]+\0*", g[off:off + n]) and len(g[off:off + n].rstrip(b"\0")) < n:
                out.append(cstr(g[off:off + n].rstrip(b"\0")))
                continue
            if e == "char" and any(g[off:off + n * z]) and (n < 4 or re.match(r"m_|pad|_pad", _nm)):
                return None                                      # bytes nobody has typed yet
            for k in range(off, off + n * z, z):
                b = g[k:k + z]
                if e == "char*":
                    v = self.string(struct.unpack("<I", b)[0])
                elif e in undefdata.SCALAR:
                    if e == "float" and any(b) and not 1e-7 < abs(struct.unpack("<f", b)[0]) < 1e9 or z == 4 and e != "float" and floaty(b):
                        return None
                    v = undefdata.literal(b, e)
                else:
                    v = self.fields(tu, e, b)
                if v is None:
                    return None
                vals.append(v)
            for d in reversed(dims[1:]):
                vals = ["{ %s }" % ", ".join(vals[k:k + d]) for k in range(0, len(vals), d)]
            if dims:
                while len(vals) > 1 and vals[-1] == vals[-2] == "0":
                    vals.pop()
                vals = ["{ %s }" % ", ".join(vals)]
            out.append(vals[0])
        if any(b and not u for b, u in zip(g, used)):
            return None                                          # bytes in a hole of the layout
        return "{ %s }" % ", ".join(out)

    def structs(self, r, t, head, size, dims):
        lay = self.layout(r["owner"], t)
        if not lay:
            return None, "struct with fields to write by hand: " + t
        z = lay[1]
        if size % z:
            return None, "struct size does not divide the table: " + t
        g = self.R.file.read(r["addr"], size)
        vals = [self.fields(r["owner"], t, g[k:k + z]) for k in range(0, size, z)]
        if None in vals:
            return None, "value does not fit its field: " + t
        if not dims:
            return "%s = %s;" % (head, vals[0]), None
        if len(vals) > 300:
            return None, "table with %d values" % len(vals)
        lines, cur = ["%s = {" % head], "   "
        for v in vals:
            if len(cur) + len(v) + 2 > 130 and cur.strip():
                lines.append(cur)
                cur = "   "
            cur += " %s," % v
        return "\n".join(lines + [cur, "};"]), None

    def vector(self, r, t):
        """A class with a constructor and bytes in the file: the bytes under NAMEData; Macros below turns the declaration into
        the macro of the old name (include/core/vec2init.h)."""
        w = VECS[t]
        n = r["size"] // (4 * w)
        if not n or not r["mangled"].startswith("?"):
            return None, "bound unknown"
        g = self.R.file.read(r["addr"], n * 4 * w)
        v = [self.lit(r["addr"] + k, g[k:k + 4], "float") for k in range(0, len(g), 4)]
        vals = [", ".join(v[k:k + w]) for k in range(0, len(v), w)]
        st = "SVec%dInit" % w
        out, why = self.alias(r, st, "", ["{ %s }" % x for x in vals], n > 1 or "[" in r["type"])
        return out.split("\n", 1)[1], why

    @staticmethod
    def alias(r, t, code, vals, arr):
        """The bytes as `t NAMEData` in the section the game has them in, and the linker's alias from the declared name. `code` is
        the element type's decoration."""
        rd = r["sec"] == ".rdata"
        new = "?%sData@@3%s%s%s" % (r["name"], ("QB" if rd else "PA") if arr else "", code, "B" if rd else "A")
        sp = "" if t.endswith("*") else " "
        head = "%s%s%s%sData%s" % ("extern " if rd else "", t.replace("*", "*const ") if "*" in t and rd else "const " + t if rd else t,
                                   "" if "*" in t and rd else sp, r["name"], "[%d]" % len(vals) if arr else "")
        prag = '#pragma comment(linker, "/alternatename:%s=%s")\n' % (r["mangled"], new)
        if not arr:
            return "%s%s = %s;" % (prag, head, vals[0]), None
        one = "%s = { %s };" % (head, ", ".join(vals))
        if len(one) <= 110:
            return prag + one, None
        lines, cur = ["%s = {" % head], "   "
        for x in vals:
            if len(cur) + len(x) + 2 > 120 and cur.strip():
                lines.append(cur)
                cur = "   "
            cur += " %s," % x
        return prag + "\n".join(lines + [cur, "};"]), None

    def aliased(self, r, t, ptr, dims, size, floats=False):
        """The definition of a c / d / e object whose declaration cannot define it (const-ness against the section, float bits
        behind an int or char type) or whose name the harness has to keep: bytes under NAMEData plus the alias."""
        g = self.R.file.read(r["addr"], size)
        if ptr:
            if t != "char" or r["cls"] != "e":
                return None, "pointers to functions or objects: by hand"
            vals = [self.string(struct.unpack("<I", g[k:k + 4])[0]) for k in range(0, size, 4)]
            if None in vals:
                return None, "pointers to something else than text"
            return self.alias(r, "const char *", "QBD" if r["sec"] == ".rdata" else "PBD", vals, bool(dims))
        if floats:
            if size % 4 or not all(floaty(g[k:k + 4]) or not any(g[k:k + 4]) for k in range(0, size, 4)):
                return None, "float bits behind an int or char type, mixed: by hand"
            t = "float"
        z, code = undefdata.SCALAR.get(t), CODES.get(t)
        if not code and self.layout(r["owner"], t):
            key = "U" if re.search(r"\bstruct\s+%s\b" % re.escape(t), self.incs[r["owner"]]) else "V"
            z = self.layout(r["owner"], t)[1]
            vals = [self.fields(r["owner"], t, g[k:k + z]) for k in range(0, size // z * z, z)]
            if None in vals:
                return None, "value does not fit its field: " + t
            return self.alias(r, t, "%s%s@@" % (key, t), vals, bool(dims))
        if not code or size // z > 256:
            return None, "class type with bytes in the file: " + t if not code else "table with %d values" % (size // z)
        return self.alias(r, t, code, [undefdata.literal(g[k:k + z], t) for k in range(0, size, z)], bool(dims) or size > z)

    def string(self, p):
        if not p:
            return "0"
        z = undefdata.addrcheck.cstring(self.R.File_img(), p, False)
        if not datadefs.RDATA[0] <= p < datadefs.RDATA[1] or not all(32 <= c < 127 or c in (9, 10, 13) for c in z[:-1]):
            return None
        return cstr(z[:-1])

    def startup(self, r, t, ptr, dims, spec, decl):
        a = r["addr"]
        fn = next((self.R.by[x] for x in range(a, a + r["size"]) if x in self.R.by), None)
        if ptr:
            return None, "pointer set at start-up"
        n = {"float": 1, "int": 1, "CVec2": 2, "CVec4": 4}.get(t)
        if t == "CVec4" and not dims:
            return None, "start-up CVec4 (no constructor from four floats): by hand"
        m = 1
        if len(dims) == 1 and t in ("float", "CVec2") and re.fullmatch(r"\s*\d+\s*", dims[0]) and int(dims[0]) * n <= 16:
            m = int(dims[0])                                     # `float g_x[3]`, `CVec2 g_uv[2]`: one store per float, as below
            dims = []
        if not n or dims:
            return None, "start-up object of type %s%s" % (t, "[]" if dims else "")
        seen = datadefs.includes_closure(r["owner"])
        own = set(re.findall(r"[A-Za-z_]\w*", open(os.path.join(ROOT, r["owner"]), encoding="utf-8", errors="replace").read()))

        def name_of(p):
            for q, suffix in ((p, ""), (p - 4, ".y")):
                for nm in sorted(self.R.names.by.get(q, ())):
                    ty = [x for x in self.R.decls.get(nm, []) if x["file"] == r["owner"] or x["file"] in seen]
                    kind = undefdata.plain(ty[0]["spec"]) if ty else None
                    if nm not in own or not kind or "[" in ty[0]["decl"] or "*" in ty[0]["decl"]:
                        continue
                    o = self.by_name.get(nm)                 # a name nobody defines yet would read zero
                    if o and (o["cls"] != "s" or o["owner"] != r["owner"]) or not o and nm not in self.defined:
                        continue
                    if kind == "float" and not suffix:
                        return nm
                    if kind == "CVec2":
                        return nm + (suffix or ".x")
            return None
        ex = expressions(self.R, fn, name_of) if fn else None
        vals, computed = [], False
        for k in range(n * m):
            raw = bytes(self.R.gmem[a + 4 * k:a + 4 * k + 4])
            e = (ex or {}).get(a + 4 * k)
            if t == "int":
                if floaty(raw):
                    return None, "float bits behind an int type"
                vals.append(str(struct.unpack("<i", raw)[0]))
                continue
            v = struct.unpack("<f", raw)[0]
            if v != v or v and not 1e-9 < abs(v) < 1e12:
                return None, "start-up value is not a float"
            if e and not re.fullmatch(r"-?[\d.e+-]+f", e):
                computed = True
            vals.append(e or undefdata.literal(raw, "float"))
        if m > 1 or re.search(r"\[", decl):
            if t == "float":
                vals = [v if not re.fullmatch(r"-?[\d.e+-]+f", v) else "StartValue(%s)" % v for v in vals]
            else:
                vals = ["CVec2(%s)" % ", ".join(vals[k:k + 2]) for k in range(0, len(vals), 2)]
            one = "%s %s = { %s };" % (spec, decl, ", ".join(vals))
            if len(one) <= 118:
                return one, None
            return "%s %s = {\n    %s,\n};" % (spec, decl, ",\n    ".join(vals)), None
        if n == 1:
            return "%s %s = %s;" % (spec, decl, vals[0] if computed else "StartValue(%s)" % vals[0]), None
        return "%s %s(%s);" % (spec, decl, ", ".join(vals)), None


# ------------------------------------------------------------ the block in the source

def split_block(text):
    """(text before, [entries], text behind). An entry is the text of one definition, with its address comment."""
    i = text.find(BEGIN)
    if i < 0:
        return text, [], ""
    j = text.index(END, i)
    body = text[i + len(BEGIN):j].strip("\n").split("\n")
    out, cur = [], []
    for l in body:
        if l.startswith("#include") or not l.strip():
            continue
        cur.append(l)
        if l.rstrip().endswith("};") and not l.startswith((" ", "}")) or ";" in l and not l.startswith((" ", "//")):
            out.append("\n".join(cur))
            cur = []
    return text[:i], out, text[j + len(END):].lstrip("\n")


def entry_addr(e):
    m = ADDR.search(e)
    return int(m.group(1), 16) if m else 0


def order_key(R, e):
    a = entry_addr(e)
    fn = R.by.get(a) or R.by.get(a + 4)
    if a < datadefs.BSS[0] and not fn:
        return 0, a
    if fn and fn in R.xfirst:
        return 2, R.xfirst[fn], a
    return 1, a


def put_block(R, path, entries):
    f = os.path.join(ROOT, path)
    with open(f, encoding="utf-8", newline="") as fh:
        raw = fh.read()
    crlf = "\r\n" in raw
    text = raw.replace("\r\n", "\n")
    head, old, tail = split_block(text)
    names = {re.sub(r"\W", "", e.split("//")[0]): e for e in old}
    for e in entries:
        names[re.sub(r"\W", "", e.split("//")[0])] = e
    ent = sorted(names.values(), key=lambda e: order_key(R, e))
    lines = [BEGIN]
    if any("StartValue(" in e for e in ent):
        lines.append('#include "core/startvalue.h"')
    lines += ['#include "core/vec%dinit.h"' % w for w in (2, 4) if any("SVec%dInit " % w in e for e in ent)]
    new = head.rstrip("\n") + "\n\n" + "\n".join(lines + ent + [END]) + "\n" + tail
    if not ent:
        new = head.rstrip("\n") + "\n" + tail
    if crlf:
        new = new.replace("\n", "\r\n")
    with open(f, "w", encoding="utf-8", newline="") as fh:
        fh.write(new)


def entry(r, txt):
    c = "// 0x%08X" % r["addr"]
    prag = ""
    if txt.startswith("#pragma"):
        prag, _, txt = txt.partition("\n")
        prag += "\n"
    first, _, rest = txt.partition("\n")
    return prag + "%-56s %s" % (first, c) + ("\n" + rest if rest else "")


# ------------------------------------------------------------ harness files

class Harness:
    def __init__(self):
        import progress
        h = progress.Hasher()
        self.of_src, self.users_of = collections.defaultdict(set), collections.defaultdict(set)
        self.own = {}
        for src in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
            _rel, files = progress.tu_files(src)
            files = [os.path.normpath(os.path.abspath(x)) for x in files]
            tu = "src/" + os.path.relpath(src, os.path.join(ROOT, "src")).replace(os.sep, "/")
            clo = h.closure(files)
            self.own[tu] = [f for f in files if os.sep + "harness" + os.sep in f]
            for f in clo:
                rel = os.path.relpath(f, ROOT).replace(os.sep, "/")
                if rel.startswith("src/") and rel.endswith(".cpp"):
                    self.of_src[rel].add(tu)
                elif rel.startswith("harness/"):
                    self.users_of[rel].add(tu)
        self.text, self.stmts = {}, {}

    def blocked(self, owner, ident, sites):
        """Why the harness cannot give the object up, or None."""
        if any(".nogl." in s[0] for s in sites):
            return "opaque on purpose (.nogl harness file)"
        for rel, tus in self.users_of.items():
            if tus & self.of_src[owner] and re.search(r"alternatename:[^\n]*\?%s@" % re.escape(ident), self.lines(rel)):
                return "aliased in the harness: by hand"
        return None

    def lines(self, rel):
        if rel not in self.text:
            with open(os.path.join(ROOT, rel), encoding="utf-8", errors="replace", newline="") as f:
                self.text[rel] = f.read()
        return self.text[rel]

    def sites(self, owner, ident):
        """[(harness file, start, end)] of the definitions of ident in every harness that contains the owner file."""
        out = []
        word = re.compile(r"\b%s\b" % re.escape(ident))
        for rel, tus in self.users_of.items():
            if not tus & self.of_src[owner]:
                continue
            t = self.lines(rel)
            if ident not in t:
                continue
            for pos, end in self.statements(rel):
                stmt = bare(t[pos:end])
                if not word.search(stmt) or re.match(r"static\s|typedef\s|return\b|using\s", stmt):
                    continue
                if stmt.startswith("extern") and "=" not in stmt:
                    continue
                lhs = [re.sub(r"\[[^\]]*\]", "", p).split("=")[0] for p in datadefs._split_top(stmt.rstrip(";"))]
                if any(re.search(r"\b%s\s*(\(|$)" % re.escape(ident), p.strip()) for p in lhs) and "{" not in lhs[0]:
                    out.append((rel, pos, end))
        return out

    def statements(self, rel):
        """[(start, end)] of the file-scope statements (`..;`) that begin at column 0 or behind another one on its line."""
        t = self.lines(rel)
        if self.stmts.get(rel, (None,))[0] == len(t) and self.stmts[rel][2] == t:
            return self.stmts[rel][1]
        out, pos, n = [], 0, len(t)
        while pos < n:
            if not (t[pos].isalpha() or t[pos] == "_") or t.startswith('extern "C" {', pos) or t.startswith('extern "C"\n', pos):
                pos = t.find("\n", pos) + 1 or n
                continue
            end = self.stmt_end(t, pos)
            head = t[pos:end]
            if head.endswith(";"):
                out.append((pos, end))
            pos = end
            while pos < n and t[pos] in " \t":
                pos += 1
            if pos < n and not (t[pos].isalpha() or t[pos] == "_"):
                pos = t.find("\n", pos) + 1 or n
        self.stmts[rel] = (len(t), out, t)
        return out

    @staticmethod
    def stmt_end(t, i):
        depth, start, body = 0, i, False
        while i < len(t):
            c = t[i]
            if c == "{" and depth == 0:                    # a function body ends at its brace, an initialiser or a struct does not
                h = re.sub(r"//[^\n]*", "", t[start:i])
                body = "=" not in h.split("(")[0] and not re.match(r"\s*(typedef\s+)?(struct|class|union|enum)\b[^()]*$", h)
            if c == "}" and depth == 1 and body:
                return i + 1
            if t.startswith("//", i):
                i = t.find("\n", i)
                if i < 0:
                    return len(t)
                continue
            if c == '"':
                i += 1
                while i < len(t) and t[i] != '"':
                    i += 2 if t[i] == "\\" else 1
            depth += c in "({["
            depth -= c in ")}]"
            if c == ";" and depth <= 0:
                return i + 1
            i += 1
        return len(t)

    def to_extern(self, rel, s, e, ident):
        t = self.lines(rel)
        stmt = bare(t[s:e]).rstrip().rstrip(";")
        stmt = re.sub(r"^extern\s+", "", stmt)
        sel = re.match(r"__declspec\(selectany\)\s*", stmt)
        if sel:
            stmt = stmt[sel.end():]
        parts = datadefs._split_top(stmt)
        first = re.sub(r"\s+", " ", parts[0])
        m = re.match(r"((?:const\s+|unsigned\s+|volatile\s+|struct\s+|class\s+)*[\w:]+(?:\s+(?:const|int|long|char|short))*)(\s*[\*&\s].*|\s+.*)$", first, re.S)
        if not m:
            return False
        spec, decls = m.group(1), [m.group(2).strip()] + [p.strip() for p in parts[1:]]
        # `T a[2], b;`: _split_top keeps brackets together
        hit = [d for d in decls if re.search(r"\b%s\s*(\[|\(|=|$)" % re.escape(ident), d.split("=")[0] + ("=" if "=" in d else ""))]
        if len(hit) != 1:
            return False
        rest = [d for d in decls if d is not hit[0]]
        d = hit[0].split("=")[0].strip()
        d = re.sub(r"(\b%s)\s*\(.*$" % re.escape(ident), r"\1", d, flags=re.S)
        d = re.sub(r"\[[^\]]*\]", "[]", d, count=1)            # a header may give another bound than the driver did
        new = "extern %s %s;" % (spec, d)
        if rest:
            new = "%s %s;  %s" % (spec, ", ".join(rest), new)
        self.text[rel] = t[:s] + new + t[e:]
        return True


class Macros:
    """Turns `extern CVec2 g_x;  // 0x..` into `extern SVec2Init g_xData;  // 0x..` and `#define g_x ((CVec2 &)g_xData)`. Not a
    linker alias: LTCG takes the loads of a name that no object file defines out of the memory order (0x103150 4 -> 51)."""

    def __init__(self):
        self.text = {}
        files = glob.glob(os.path.join(ROOT, "harness", "**", "*.*"), recursive=True)
        self.harness = {os.path.relpath(f, ROOT).replace(os.sep, "/"): open(f, encoding="utf-8", errors="replace").read()
                        for f in files if f.endswith((".cpp", ".h", ".inc"))}

    def get(self, rel):
        if rel not in self.text:
            with open(os.path.join(ROOT, rel), encoding="utf-8", newline="") as f:
                self.text[rel] = f.read()
        return self.text[rel]

    def rewrite(self, R, r):
        """None when done, else the reason."""
        n, word = r["name"], re.compile(r"\b%s\b" % re.escape(r["name"]))
        files = sorted({d["file"] for d in R.decls.get(n, [])})
        if any(f.startswith("src/") and f != r["owner"] for f in files) or len(files) != 1 and any(f.startswith("include/") for f in files):
            return "vector declared in several files: by hand"
        if len(r["users"]) > 1 and not files[0].startswith("include/"):
            return "vector declared in several files: by hand"
        if files[0].startswith("include/") and any(word.search(t) for t in self.harness.values()):
            return "vector declared in a header and named by the harness: by hand"
        f, new = files[0], self.get(files[0])
        inc = "/" + r["owner"] + '"'
        if any(inc in t and word.search(t) for t in self.harness.values()):
            return "vector named by a harness file that includes the source file: by hand"
        done = 0
        for m in list(re.finditer(r"^([ \t]*)extern[ \t]+((?:const[ \t]+)?(\w+))[ \t]+([^;()\n]*);([^\n]*)", new, re.M))[::-1]:
            if not word.search(m.group(4)):
                continue
            parts = [p.strip() for p in m.group(4).split(",")]
            mine = [p for p in parts if re.match(r"%s\s*(\[|$)" % re.escape(n), p)]
            if len(mine) != 1:
                return "vector declaration not understood"
            rest, spec, t = [p for p in parts if p is not mine[0]], m.group(2), m.group(3)
            dims, st = re.findall(r"\[[^\]]*\]", mine[0]), "SVec%dInit" % VECS[t]
            tail = m.group(5)
            c = "// 0x%08X" % r["addr"]
            arr = "[]" if "[" in r["defn"].split("=")[0] else ""
            const = "const " if r["defn"].startswith("extern const") else ""
            cast = "((%s &)%sData)" % (spec, n) if not dims else "((%s *)%sData)" % (spec, n) if len(dims) == 1 else "((%s (*)%s)%sData)" % (
                spec, "".join(dims[1:]), n)
            if not dims and arr:
                cast = "(*(%s *)%sData)" % (spec, n)
            nl = "\r\n" if new[m.end():m.end() + 2].startswith("\r") or tail.endswith("\r") else "\n"
            tail = tail.rstrip("\r")
            if ADDR.search(tail) and not rest and int(ADDR.search(tail).group(1), 16) == r["addr"]:
                c = tail.strip()
            lines = ["extern %s%s %sData%s;  %s" % (const, st, n, arr, c), "#define %s %s" % (n, cast)]
            if rest:
                lines.insert(0, "extern %s %s;%s" % (spec, ", ".join(rest), own_addresses(tail, parts, rest, r["addr"])))
            if st not in new[:m.start()]:
                lines.insert(0, '#include "core/%s.h"' % st[1:].lower())
            new = new[:m.start()] + nl.join(m.group(1) + x for x in lines) + ("\r" if nl == "\r\n" else "") + new[m.end():]
            done += 1
        if not done:
            return "vector declaration not understood"
        self.text[f] = new
        return None


def own_addresses(tail, parts, rest, gone):
    """The comment of `extern T a, b, c;  // 0x.., 0x.., 0x..` once only `rest` of its `parts` is left: tools/portdata.py binds a
    declaration to the addresses in order, so an address of a name that moved away must go (b6x: g_feBarCentreB got 0x407D30)."""
    hits = list(re.finditer(r"0x[0-9A-Fa-f]{6,8}\b", tail))
    if len(hits) == len(parts):
        return "  // " + ", ".join(h.group(0) for h, p in zip(hits, parts) if p in rest)
    mine = [h for h in hits if int(h.group(0), 16) == gone]
    if not mine or len(hits) < 2:
        return "" if mine else tail
    return re.sub(r"%s\s*[,/]?\s*|\s*[,/]\s*%s(?=\s*$)" % (mine[0].group(0), mine[0].group(0)), "", tail, count=1).rstrip(" ,/")


def note(r):
    return "%s %s %#x" % (r["cls"], r["name"], r["addr"])


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("dir", nargs="?")
    ap.add_argument("--class", dest="cls", nargs="*", default=list("bcdes"))
    ap.add_argument("--tu", nargs="*", default=[])
    ap.add_argument("--name", nargs="*", default=[])
    ap.add_argument("--name-file")
    ap.add_argument("--skip-file")
    ap.add_argument("--skip-tu", nargs="*", default=[], help="owner files another edit is open in")
    ap.add_argument("--alias", action="store_true", help="also write objects whose declared type or const-ness is wrong, through a linker alias")
    ap.add_argument("--undo", nargs="*")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--list")
    ap.add_argument("--verbose", action="store_true")
    a = ap.parse_args(argv)
    if a.undo:
        return undo(a)
    words = lambda p: {l.split()[0] for l in open(p, encoding="utf-8") if l.strip() and l[0] != "#"} if p else set()  # noqa: E731
    skip, only = words(a.skip_file), words(a.name_file) | set(a.name)
    W = Writer(a.dir or undefdata.newest())
    H, M = Harness(), Macros()
    why, blocks, changed, names = collections.defaultdict(list), collections.defaultdict(list), set(), []
    for r in W.rows:
        if r["cls"] not in a.cls or r["name"] in skip or only and r["name"] not in only:
            continue
        if a.tu and not any(s in r["owner"] for s in a.tu):
            continue
        if any(s in r["owner"] for s in a.skip_tu):
            why["owner file left alone (--skip-tu)"].append(r)
            continue
        first, size = None, r["size"]
        for o in r.get("guesses", [r["owner"]]):              # without a proven owner: the first user that can take it
            r["owner"], r["size"] = o, size
            txt, reason = W.text(r)
            doubt = tablesize.distrust(W, r, txt) if txt else None      # b6x: g_fePageIds had 5 of its 10 entries
            if doubt:
                txt, reason = None, "bound may be too short (prove it, then config/undefdata_hints.csv): " + doubt
            if txt:
                if txt.startswith("#pragma") and not a.alias:
                    first = first or "the declaration needs another type or const-ness: by hand (--alias writes a linker alias, which costs matches)"
                    reason = first
                    continue
                vec = re.match(r"(extern const )?SVec\dInit ", txt)
                sites = [] if vec or txt.startswith("#pragma") else H.sites(o, r["name"])
                shared = [s for s in sites if len(H.users_of[s[0]]) > 1 or s[0].endswith(".h")]
                reason = "shared harness file " + shared[0][0] if shared else None if vec or a.alias else H.blocked(o, r["name"], sites)
                if vec and not reason:
                    r["defn"] = txt
                    reason = M.rewrite(W.R, r)
            if not reason:
                break
            first = first or reason
        if reason:
            why[first].append(r)
            continue
        ok, files, before = True, set(), dict(H.text)
        for rel in {s[0] for s in sites}:
            for _ in range(8):
                here = [s for s in H.sites(r["owner"], r["name"]) if s[0] == rel]
                if not here:
                    break
                if not H.to_extern(rel, here[0][1], here[0][2], r["name"]):
                    ok = False
                    break
            files.add(rel)
        if not ok:
            H.text = before
            why["harness definition not understood"].append(r)
            continue
        changed |= files
        blocks[r["owner"]].append(entry(r, txt))
        names.append((r["name"], r["owner"], ",".join(sorted(files))))
    for k, v in sorted(why.items(), key=lambda kv: -len(kv[1])):
        print("%4d  %s%s" % (len(v), k, ": " + ", ".join(note(r) for r in (v if a.verbose else v[:4]))))
    print("%d definitions in %d files; %d harness files%s" % (len(names), len(blocks), len(changed), "" if a.apply else " (dry run)"))
    if a.list:
        with open(a.list, "w", encoding="utf-8") as f:
            f.writelines("%s\t%s\t%s\n" % n for n in names)
    if a.apply:
        for rel in changed:
            with open(os.path.join(ROOT, rel), "w", encoding="utf-8", newline="") as f:
                f.write(H.text[rel])
        for rel, text in M.text.items():
            for w in (2, 4):                                  # the include once, in front of the first use
                inc = re.compile(r'^[ \t]*#include "core/vec%dinit\.h"[^\n]*\n' % w, re.M)
                i = inc.search(text)
                if i:
                    text = text[:i.end()] + inc.sub("", text[i.end():])
            with open(os.path.join(ROOT, rel), "w", encoding="utf-8", newline="") as f:
                f.write(text)
        for tu, ent in blocks.items():
            put_block(W.R, tu, ent)
    elif a.verbose:
        for tu, ent in sorted(blocks.items()):
            print("\n// " + tu)
            print("\n".join(ent))
    return 0


def undo(a):
    R = undefdata.Rows(a.dir or undefdata.newest()) if a.apply else None
    for f in undefdata.src_files():
        with open(f, encoding="utf-8", errors="replace") as fh:
            text = fh.read()
        if BEGIN not in text:
            continue
        _h, ent, _t = split_block(text)
        bad = [e for e in ent if any(re.search(r"\b%s\b" % re.escape(n), e.split("=")[0].split("//")[0]) for n in a.undo)]
        if bad:
            rel = os.path.relpath(f, ROOT).replace(os.sep, "/")
            print(rel, len(bad))
            if a.apply:
                rewrite(R, rel, [e for e in ent if e not in bad])
    return 0


def rewrite(R, rel, keep):
    f = os.path.join(ROOT, rel)
    with open(f, encoding="utf-8", newline="") as fh:
        text = fh.read()
    head, _old, tail = split_block(text.replace("\r\n", "\n"))
    new = head.rstrip("\n") + "\n" + tail
    with open(f, "w", encoding="utf-8", newline="") as fh:
        fh.write(new.replace("\n", "\r\n") if "\r\n" in text else new)
    if keep:
        put_block(R, rel, keep)


if __name__ == "__main__":
    sys.exit(main())

"""64-bit trial of the PC port: makes clang's 4-byte pointers work on any 64-bit CPU, with the game's memory anywhere.

usage: python port/x64/ir32.py IN.ll OUT.ll [BASE]          (port/x64/trial.py imports it)

IN is clang's LLVM IR before any optimisation. A pointer with `__ptr32 __uptr` is `ptr addrspace(271)` there, and the sizes and
offsets are right. Two things are left to the backend, which knows them for x86 only, without a base, and not for all uses:
- following such a pointer. Here each load, store, call and cast gets BASE | address written out. BASE is 4 GB aligned: the 4 GB
  behind it hold all that the game points to. 0 is the low 4 GB, which macOS does not give to a 64-bit program. A null
  pointer stays null. `addrspace(270)` (`__sptr`) is for handles: widened with the sign, no base.
- an address in a variable's initial value: 4 bytes cannot hold a relocated address. The variable starts with 0 there, and a
  constructor that runs before all others stores it.
"""
import re
import sys

AS = r"ptr addrspace\((27[01])\)"
VAL = r"(?:[a-z]\w*(?: [a-z]\w*)* \((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)|[^\s,]+)"     # a value: a name, a number or a constant expression
CAST = re.compile(r"addrspacecast \(ptr (?:addrspace\(27[01]\) )?")
OPS = ("getelementptr", "addrspacecast", "ptrtoint", "ptrtoaddr", "inttoptr", "trunc", "zext", "sext", "bitcast", "add", "sub", "mul", "xor",
       "and", "or", "shl", "icmp", "select")
EXPR = re.compile(r"\b(%s)((?: (?:inbounds|nuw|nsw|nusw|exact|eq|ne|ult|ugt|ule|uge|slt|sgt|sle|sge))*) \(" % "|".join(OPS))


def close(s, i):
    """index of the bracket that closes the one at s[i]; strings in quotes are skipped"""
    depth = 0
    while True:
        c = s[i]
        if c == '"':
            i = s.index('"', i + 1)
        elif c in "([{<":
            depth += 1
        elif c in ")]}>":
            depth -= 1
            if not depth:
                return i
        i += 1


def split(s):
    """top-level parts of a comma-separated list"""
    out, depth, a, i = [], 0, 0, 0
    while i < len(s):
        c = s[i]
        if c == '"':
            i = s.index('"', i + 1)
        elif c in "([{<":
            depth += 1
        elif c in ")]}>":
            depth -= 1
        elif c == "," and not depth:
            out.append(s[a:i].strip())
            a = i + 1
        i += 1
    if s[a:].strip():
        out.append(s[a:].strip())
    return out


def type_end(s):
    """length of the type that `s` starts with"""
    if s[0] in "[{<":
        n = close(s, 0) + 1
    elif s.startswith("%\"") or s.startswith("%'"):
        n = s.index('"', 2) + 1
    else:
        n = re.match(r"ptr(?: addrspace\(\d+\))?|[%\w.$-]+", s).end()
    return n


class Module:
    def __init__(self, base):
        self.base = base
        self.n = 0
        self.counts = {"followed": 0, "widened": 0, "narrowed": 0, "called": 0, "static": 0, "untyped": 0}

    def name(self):
        self.n += 1
        return f"%p32.{self.n}"

    def widen(self, space, val, out, null_check):
        a, b, c = self.name(), self.name(), self.name()
        out.append(f"  {a} = ptrtoint ptr addrspace({space}) {val} to i32")
        if space == "270":
            out.append(f"  {b} = sext i32 {a} to i64")
            out.append(f"  {c} = inttoptr i64 {b} to ptr")
            return c
        out.append(f"  {b} = zext i32 {a} to i64")
        if self.base:
            d = self.name()
            out.append(f"  {d} = or i64 {b}, {self.base}")
            b = d
        out.append(f"  {c} = inttoptr i64 {b} to ptr")
        if null_check and self.base:
            z, r = self.name(), self.name()
            out.append(f"  {z} = icmp eq i32 {a}, 0")
            out.append(f"  {r} = select i1 {z}, ptr null, ptr {c}")
            return r
        return c

    def narrow(self, val, space, out):
        a, b, c = self.name(), self.name(), self.name()
        out.append(f"  {a} = ptrtoint ptr {val} to i64")
        out.append(f"  {b} = trunc i64 {a} to i32")
        out.append(f"  {c} = inttoptr i32 {b} to ptr addrspace({space})")
        return c

    # a constant expression with a cast between the two kinds of pointer -> instructions; returns the value's name
    def lift(self, expr, out):
        m = EXPR.match(expr)
        op, flags = m.group(1), m.group(2)
        args = []
        for part in split(expr[m.end():close(expr, m.end() - 1)]):
            e = EXPR.search(part)
            if e and CAST.search(part):
                j = close(part, e.end() - 1) + 1
                part = part[:e.start()] + self.lift(part[e.start():j], out) + part[j:]
            args.append(part)
        if op == "addrspacecast":
            return self.cast(args[0], out)
        r = self.name()
        out.append(f"  {r} = {op}{flags} {', '.join(args)}")
        return r

    def cast(self, text, out):
        """`ptr X to ptr addrspace(271)` or the other way"""
        m = re.match(rf"{AS} (.+) to ptr$", text)
        if m:
            self.counts["widened"] += 1
            return self.widen(m.group(1), m.group(2), out, True)
        m = re.match(rf"ptr (.+) to {AS}$", text)
        if m:
            self.counts["narrowed"] += 1
            return self.narrow(m.group(1), m.group(2), out)
        m = re.match(rf"{AS} (.+) to {AS}$", text)
        a, r = self.name(), self.name()
        out.append(f"  {a} = ptrtoint ptr addrspace({m.group(1)}) {m.group(2)} to i32")
        out.append(f"  {r} = inttoptr i32 {a} to ptr addrspace({m.group(3)})")
        return r

    def lift_all(self, line, out):
        while True:
            hit = None
            for e in EXPR.finditer(line):
                j = close(line, e.end() - 1) + 1
                if CAST.search(line[e.start():j]):
                    hit = e.start(), j
                    break
            if not hit:
                return line
            line = line[:hit[0]] + self.lift(line[hit[0]:hit[1]], out) + line[hit[1]:]

    def instruction(self, line, out, entry):
        # the game keeps some 16-aligned vectors at places that are not: the 32-bit build's moves do not mind, movaps would fault
        if re.match(r"\s*(?:%\S+ = load|store) ", line):
            line = re.sub(r", align (?:8|16|32|64)\b", ", align 4", line)
        elif "call " in line or "invoke " in line:
            line = re.sub(r"\balign (?:8|16|32|64) (?=dereferenceable|%|@)", "align 4 ", line)
        if CAST.search(line):
            line = self.lift_all(line, entry)       # constants: once, at the start of the function (a phi may use them)
        m = re.match(r"(\s*%\S+) = fpto([us])i (float|double) (\S+) to (i8|i16|i32)(, !.*)?$", line)
        if m and (m.group(2) == "u" or m.group(5) != "i32"):
            # as the 32-bit build converts: unsigned int through 64 bits, narrower types through int, then the low bits
            wide, a = "i64" if m.group(5) == "i32" else "i32", self.name()
            out.append(f"  {a} = fptosi {m.group(3)} {m.group(4)} to {wide}")
            out.append(f"{m.group(1)} = trunc {wide} {a} to {m.group(5)}")
            return
        # the game uses some temporaries after their end (`const CMatrix *m = &CMatrix::Rotation(..);`): with Microsoft's compiler their
        # memory stays theirs to the end of the function, and without these marks here too
        if "@llvm.lifetime." in line:
            return
        m = re.match(rf"\s*(%\S+) = alloca {AS},", line)
        if m:
            self.narrow_slots[m.group(1)] = m.group(2)
        # clang forgets the cast where one goes from a base class to a derived one and from 8 bytes to 4 as well
        m = re.match(r"(\s*store )ptr (\S+), ptr (%[^\s,]+)(,.*)$", line)
        if m and m.group(3) in self.narrow_slots:
            space = self.narrow_slots[m.group(3)]
            out.append(f"{m.group(1)}ptr addrspace({space}) {self.narrow(m.group(2), space, out)}, ptr {m.group(3)}{m.group(4)}")
            return
        if "float " in line:
            line = self.untyped(line)
        if "addrspace(27" not in line:
            out.append(line)
            return
        line = self.outward(self.variadic(line, out), out)
        m = re.match(r"(\s*%\S+) = (?:addrspacecast|bitcast) (.*?)(, !.*)?$", line)     # (clang writes a few as bitcast)
        if m and m.group(2).count("addrspace(27") == 1 or m and "addrspacecast" in line:
            v = self.cast(m.group(2), out)
            ty = m.group(2).rsplit(" to ", 1)[1]
            # the result keeps its number: unnamed values are counted
            out.append(f"{m.group(1)} = select i1 true, {ty} {v}, {ty} {v}")
            return
        m = re.match(rf"(\s*(?:%\S+ = )?(?:load|store|atomicrmw|cmpxchg)\b.*){AS} (\S+?)((?:,| ).*)?$", line)
        if re.match(r"\s*%\S+ = load\b", line):
            m = re.match(rf"(\s*%\S+ = load (?:atomic )?(?:volatile )?.*?, ){AS} ({VAL})(.*)$", line)
        elif re.match(r"\s*store\b", line):
            m = re.match(rf"(\s*store .*, ){AS} ({VAL})(.*)$", line)
        elif re.match(r"\s*%\S+ = (?:atomicrmw|cmpxchg)\b", line):
            m = re.match(rf"(\s*%\S+ = (?:atomicrmw (?:volatile )?\w+|cmpxchg (?:weak )?(?:volatile )?) ?){AS} ({VAL})(.*)$", line)
        else:
            m = None
        if m:
            self.counts["followed"] += 1
            p = self.widen(m.group(2), m.group(3), out, False)
            out.append(f"{m.group(1)}ptr {p}{m.group(4)}")
            return
        m = re.match(r"(.*?\b(?:call|invoke)\b.*?)\baddrspace\((27[01])\) (.*)$", line)
        if m and not m.group(1).endswith("ptr "):
            callee = re.search(r"%[\w.]+(?=\()", m.group(3))
            self.counts["called"] += 1
            p = self.widen(m.group(2), callee.group(0), out, False)
            out.append(m.group(1) + m.group(3)[:callee.start()] + p + m.group(3)[callee.end():])
            return
        m = re.search(r"@llvm\.(?:mem\w+|masked\w*|lifetime\w*)[\w.]*\.p27[01]", line)
        if m:
            i = line.index("(", m.start())
            j = close(line, i)
            args = []
            for a in split(line[i + 1:j]):
                k = re.match(rf"{AS}((?: [a-z]\w*(?:\(\d+\)| \d+)?)*) (\S+)$", a)
                args.append(f"ptr{k.group(2)} {self.widen(k.group(1), k.group(3), out, False)}" if k else a)
            self.counts["followed"] += 1
            head = re.sub(r"\.p27[01]", ".p0", line[:i])
            self.used.add(re.search(r"@[\w.]+", head).group(0))
            out.append(head + "(" + ", ".join(args) + ")" + line[j + 1:])
            return
        out.append(line)                            # moves a 4-byte pointer as a value

    def untyped(self, line):
        """A call through a pointer that passes a float: some of the game's functions declare it as an int (the bits of the time step),
        which was one place on the 32-bit stack and is two registers here. As a call of a `...` function it goes into both."""
        m = re.match(r"(\s*(?:%\S+ = )?(?:tail |notail )?(?:call|invoke) [^@%(]*?)(%[\w.]+)\((?=.*\bfloat )", line)
        if not m:
            return line
        args = split(line[m.end():close(line, m.end() - 1)])
        if not any(a.startswith("float ") for a in args[:4]):
            return line
        self.counts["untyped"] += 1
        return f"{m.group(1)}({', '.join(a[:type_end(a)] for a in args)}, ...) {line[m.start(2):]}"

    def variadic(self, line, out):
        """sprintf("%s", p): the callee takes a full-width pointer from the `...`. One of ours takes 4 bytes of the 8: the same address"""
        m = re.match(r"\s*(?:%\S+ = )?(?:tail |notail |musttail )?(?:call|invoke) [^@%]*?\(((?:[^()@%]|\(\d+\))*)\.\.\.\) ", line)
        if not m:
            return line
        fixed = len(split(m.group(1)))
        i = re.compile(r'(?:@"[^"]*"|[@%][\w.$]+)\(').search(line, m.end() - 1).end() - 1
        j = close(line, i)
        args = split(line[i + 1:j])
        for k in range(fixed, len(args)):
            a = re.match(rf"{AS}((?: noundef| nonnull| signext| zeroext)*) ({VAL})$", args[k])
            if a:
                self.counts["widened"] += 1
                args[k] = "ptr" + a.group(2) + " " + self.widen(a.group(1), a.group(3), out, True)
        return line[:i + 1] + ", ".join(args) + line[j:]

    def outward(self, line, out):
        """The functions of Windows and of the libraries read 8 bytes for a pointer. A 4-byte one leaves the upper half as it was, on the
        stack (from the 5th argument on) for certain: whole ones to every function that isn't in this file. Ours read the lower half."""
        m = re.search(r'\b(?:call|invoke) .*?((?:@"[^"]*"|[@%][\w.$]+)\()', line)
        if not m or m.group(1).startswith("@llvm.") or m.group(1)[:-1] in self.defined:
            return line
        i = m.end() - 1
        j = close(line, i)
        args, changed = split(line[i + 1:j]), []
        for k, text in enumerate(args):
            a = re.match(rf"{AS}((?: \w+(?:\([^)]*\))?)*) ({VAL})$", text)
            if a and (k >= 4 or m.group(1)[0] == "@"):
                args[k] = "ptr" + a.group(2) + " " + self.widen(a.group(1), a.group(3), out, True)
                changed.append(k)
        head = line[:m.start(1)]
        t = re.search(r"\(([^@%]*), \.\.\.\) $", head)
        if t and changed:                           # the written type of a `...` function
            at = head.rindex(" (", 0, len(head) - 1) + 1 if " (" in head else t.start()
            types = split(head[at + 1:close(head, at)])
            for k in changed:
                if k < len(types) - 1:
                    types[k] = "ptr"
            head = head[:at] + "(" + ", ".join(types) + ") "
        return head + line[m.start(1):i + 1] + ", ".join(args) + line[j:]

    # ---- variables ----
    def variable(self, line):
        m = re.match(r"(@(?:\"[^\"]*\"|[\w.$]+) = .*?\b)(global|constant) ", line)
        if not m or not CAST.search(line):
            return line
        sym = re.match(r'@(?:"[^"]*"|[\w.$]+)', line).group(0)
        rest = line[m.end():]
        n = type_end(rest)
        ty, init = rest[:n], rest[n + 1:]
        if init[0] in "[{<":
            k = close(init, 0) + 1
        elif EXPR.match(init):
            k = close(init, init.index("(")) + 1
        else:
            k = len(init)
        if not self.base:               # with the image in the low 4 GB the linker can write 4-byte addresses
            try:
                return f"{m.group(1)}{m.group(2)} {self.flat(ty)} {self.words(ty, init[:k])}{init[k:]}"
            except ValueError:
                pass
        new = self.initial(ty, init[:k], ty, sym, [0])
        return f"{m.group(1)}global {ty} {new}{init[k:]}"

    def flat(self, ty):
        """a type with i32 in the place of the 4-byte pointers: the same layout, and named types written out"""
        if re.fullmatch(AS, ty):
            return "i32"
        if ty[0] == "%":
            if ty not in self.flats:
                body = self.types[ty]
                new = self.flat(body)
                self.flats[ty] = ty if new == body else new
            return self.flats[ty]
        if ty[0] == "[":
            n, elem = ty[1:-1].split(" x ", 1)
            return f"[{n} x {self.flat(elem)}]"
        if ty[0] in "{<" and "{" in ty[:2]:
            a = 2 if ty[0] == "<" else 1
            return ty[:a] + " " + ", ".join(self.flat(p) for p in split(ty[a:len(ty) - a])) + " " + ty[len(ty) - a:]
        return ty

    def words(self, ty, val):
        """the value for flat(ty)"""
        if val in ("zeroinitializer", "undef", "poison"):
            return val
        if re.fullmatch(AS, ty):
            m = re.match(rf"addrspacecast \(ptr (.*) to {AS}\)$", val)
            if val == "null":
                return "0"
            m = m or re.match(r"(inttoptr \(i(?:32|64) -?\d+ to) ", val)
            if not m:
                raise ValueError(val)
            if val.startswith("inttoptr"):
                return re.search(r"-?\d+(?= to)", val).group(0)
            if CAST.search(m.group(1)):
                raise ValueError(val)
            return f"ptrtoint (ptr {m.group(1)} to i32)"
        if val[0] in "[{<":
            a = 2 if val.startswith("<{") else 1
            parts = []
            for p in split(val[a:len(val) - a]):
                n = type_end(p)
                parts.append(self.flat(p[:n]) + " " + self.words(p[:n], p[n + 1:]))
            return val[:a] + " " + ", ".join(parts) + " " + val[len(val) - a:]
        if CAST.search(val):            # an address as an integer
            new = re.sub(rf"ptrtoint \({AS} addrspacecast \(ptr (@(?:\"[^\"]*\"|[\w.$]+)) to {AS}\) to i32\)", r"ptrtoint (ptr \2 to i32)", val)
            if CAST.search(new):
                raise ValueError(val)
            return new
        return val

    def initial(self, ty, val, whole, sym, path):
        if not CAST.search(val):
            return val
        if val[0] in "[{<":
            start = 2 if val.startswith("<{") else 1
            end = len(val) - start
            parts = []
            for i, p in enumerate(split(val[start:end])):
                n = type_end(p)
                parts.append(p[:n] + " " + self.initial(p[:n], p[n + 1:], whole, sym, path + [i]))
            return val[:start] + " " + ", ".join(parts) + " " + val[end:]
        self.counts["static"] += 1
        v = self.lift(val, self.start)
        g = self.name()
        self.start.append(f"  {g} = getelementptr inbounds {whole}, ptr {sym}, " + ", ".join(f"i32 {i}" for i in path))
        self.start.append(f"  store {ty} {v}, ptr {g}, align 1")
        return "null" if ty.startswith("ptr") else "0"

    def run(self, text):
        self.start, self.used = [], set()
        out, body, entry, inside = [], [], [], False
        ctors = None
        self.defined = set(re.findall(r'^define [^\n]*?(@"[^"]*"|@[\w.$]+)\(', text, re.M))
        self.flats = {}
        self.types = dict(re.findall(r'^(%(?:"[^"]*"|[\w.$-]+)) = type (.*)$', text, re.M))
        for line in text.split("\n"):
            if inside:
                if line == "}":
                    out += entry + body + [line]
                    inside = False
                else:
                    self.instruction(line, body, entry)
                continue
            if line.startswith("define "):
                out.append(re.sub(r"\balign (?:8|16|32|64) (?=dereferenceable|%)", "align 4 ", line))
                inside, body, entry, self.narrow_slots = True, [], [], {}
            elif line.startswith("@llvm.global_ctors"):
                ctors = len(out)
                out.append(line)
            elif line.startswith("@"):
                out.append(self.variable(line))
            else:
                out.append(line)
        if self.start:
            one = "{ i32, ptr, ptr } { i32 1, ptr @p32.start, ptr null }"
            if ctors is None:
                out.append("@llvm.global_ctors = appending global [1 x { i32, ptr, ptr }] [" + one + "]")
            else:
                m = re.match(r"(.*?)\[(\d+) x (.*?)\] \[(.*)\]$", out[ctors])
                out[ctors] = f"{m.group(1)}[{int(m.group(2)) + 1} x {m.group(3)}] [{one}, {m.group(4)}]"
            out += ["define internal void @p32.start() {"] + self.start + ["  ret void", "}"]
        text = "\n".join(out) + "\n"
        for f in sorted(self.used):
            if not re.search(r"^declare [^\n]*" + re.escape(f) + r"\(", text, re.M):
                old = re.search(r"^declare ([^\n]*?)" + re.sub(r"\\\.p0", r"\\.p(?:0|27[01])", re.escape(f)) + r"\(([^\n]*)$", text, re.M)
                text += "declare " + old.group(1) + f + "(" + re.sub(r"ptr addrspace\(27[01]\)", "ptr", old.group(2)) + "\n"
        return text


def key(symbol):
    """a variable's qualified name: what comes after it in the decorated name spells pointers differently in 32 and 64 bits"""
    m = re.match(r"\?(.+?@@)[0-3]", symbol)
    return m.group(1) if m else symbol


def place(text, base, addresses):
    """the variables that are only declared here and have an Xbox address ({key(): address}) -> that address behind BASE"""
    at = {}

    def declared(m):
        va = addresses.get(key(m.group(1).strip('"')))
        if va is None:
            return m.group(0)
        at["@" + m.group(1)] = f"inttoptr (i64 {base | va} to ptr)"
        return ""

    text = re.sub(r'^@("[^"]*"|[\w.$]+) = (?:(?:dso_local|dllimport|local_unnamed_addr|unnamed_addr) )*external [^\n]*\n', declared, text, flags=re.M)
    if at:                                          # a text constant is passed over whole: it may hold an @
        text = re.sub(r'\bc"[^"]*"|@"[^"]*"|@[\w.$]+', lambda m: at.get(m.group(0), m.group(0)), text)
    return text, len(at)


def convert(text, base=0, addresses=None):
    m = Module(base)
    if addresses:
        text, m.counts["placed"] = place(text, base, addresses)
    return m.run(text), m.counts


if __name__ == "__main__":
    with open(sys.argv[1], encoding="utf-8", errors="surrogateescape") as f:
        result, counts = convert(f.read(), int(sys.argv[3], 0) if len(sys.argv) > 3 else 0)
    with open(sys.argv[2], "w", encoding="utf-8", errors="surrogateescape", newline="\n") as f:
        f.write(result)
    print(counts)

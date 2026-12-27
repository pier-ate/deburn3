"""RenderWare matching loop: compile a C file of src/renderware/ on its own (no /GL) and hold it against the game's code (rw1).

RenderWare is ordinary object code, so a file compiled alone already has its final bytes: no harness, no stand-ins. For every
`// FUNCTION: 0x<va>` the function's section of the object is compared with the XBE byte for byte. The four bytes of a relocation are
masked, and then the TARGET of every relocation is checked:
  - a function or variable with a known address (annotations of src/renderware and include/renderware, config/renderware_functions.csv,
    config/symbols.csv, build/map/libhits.csv for the CRT / XDK) must be the one the game's instruction names;
  - a variable without a known address gets the address the game's code implies, which must be the same at every use;
  - a constant, string or initialised variable of the object must have the same contents at that address in the XBE.
A function counts as MATCH only when the bytes and all targets agree.

usage: python tools/rwmatch.py [<file substr> ..] [--show] [--va 0x..] [--full] [--flags "/O2 .."] [--sweep] [--find] [--data] [--quiet]
  no file: every file of src/renderware/, one line per file, then the totals (also written to build/reports/rwmatch.json)
  --show   aligned diff of every function that differs (`!` rows; --full: all rows; --va: only that function)
  --sweep  the number of matching functions of each file under each of SWEEP's flag sets (to prove a file's flags)
  --find   where in RenderWare's range functions without annotation occur exactly
  --data   the variables of the object: address, size, contents equal or not

Annotations, on the line(s) in front of the definition or declaration:
  // FUNCTION: 0x001DD160          the function's address (retail XBE)
  // NONMATCHING: <what differs>   directly under it: known not to match yet
  // GLOBAL: 0x007592A0            a variable's address (definition or extern)
  // EXTERN: 0x001E0FD0            a function's address on a prototype (functions not written yet)
A file may name its own flags: `// RWMATCH-FLAGS: /O2 /Ob1 ..` replaces FLAGS.

An `ORDER` line says that two functions or variables of the object stand in another order (or further apart) than in the game. It is no
mismatch of a function, but the object could not take its place in the final link. Variables without an initialiser get the compiler's own
order; with `= 0` / `= {0}` they keep the order of their definitions.

exit code 0: every annotated function matches or is marked NONMATCHING, no NONMATCHING one matches, and there is no ORDER line.
"""
import argparse
import bisect
import copy
import csv
import difflib
import glob
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import xdk  # noqa: E402

ROOT = repo_paths.ROOT
SRC = os.path.join(ROOT, "src", "renderware")
INC = os.path.join(ROOT, "include")
OUT = os.path.join(ROOT, "build", "rwmatch")
FLAGS = "/O2 /G6 /arch:SSE"             # /O2 = /Og /Oi /Ot /Oy /Ob2 /Gs /GF /Gy; proofs: docs/research/renderware-matching.md
AUDIO_FLAGS = "/O2 /Ob1 /G6"            # src/renderware/audio: no SSE in the whole library, small public functions called in their own file
SWEEP = ["/O2 /Ob1 /G6", "/O2 /G6 /arch:SSE", "/O2 /Ob1 /G6 /arch:SSE", "/O2 /Ob0 /G6 /arch:SSE", "/O2 /G5 /arch:SSE", "/O2 /GB /arch:SSE",
         "/O2 /G7 /arch:SSE", "/O2 /G6", "/O2 /G6 /arch:SSE /Op", "/O2 /G6 /arch:SSE /Oa", "/O2 /G6 /arch:SSE /Ow",
         "/O2 /G6 /arch:SSE /Oy-", "/O2 /G6 /arch:SSE /Oi-", "/O2 /G6 /arch:SSE /Os", "/O1 /G6 /arch:SSE", "/Ox /G6 /arch:SSE",
         "/O2 /G6 /arch:SSE /GS"]
GRAPHICS = [(0x1D7040, 0x1F5670), (0x24D5A0, 0x24D5D8)]
RANGES = GRAPHICS + [(0x1F5670, 0x20F9AE), (0x24D5E0, 0x24DAD2)]        # and RenderWare Audio (rwa1)
TABLES = ["renderware_functions.csv", "renderware_audio_functions.csv"]


def table():
    """the rows of the function tables (address, size, file, name, ..) of both halves"""
    for t in TABLES:
        p = os.path.join(ROOT, "config", t)
        if os.path.exists(p):
            with open(p, encoding="utf-8") as f:
                yield from csv.DictReader(f)
ANN = re.compile(r"^\s*(?://|/\*)\s*(FUNCTION|GLOBAL|EXTERN):\s*(0x[0-9A-Fa-f]+)")


# ---- the object file -------------------------------------------------------------------------------------------------
class Obj:
    """The functions and variables of a COFF object with their relocations."""

    def __init__(self, path):
        d = self.d = open(path, "rb").read()
        n = struct.unpack_from("<H", d, 2)[0]
        symptr, nsym = struct.unpack_from("<II", d, 8)
        strt = symptr + nsym * 18
        self.secs = []
        for i in range(n):
            nm, vs, va, size, raw, rel, _l, nrel, _nl, ch = struct.unpack_from("<8sIIIIIIHHI", d, 20 + 40 * i)
            body = d[raw:raw + size] if raw and not ch & 0x80 else bytes(size)
            self.secs.append(dict(name=nm.rstrip(b"\0").decode(), body=body, rel=rel, nrel=nrel, ch=ch))
        self.syms, i = {}, 0
        while i < nsym:
            nm, val, sec, typ, cls, aux = struct.unpack_from("<8sIhHBB", d, symptr + 18 * i)
            name = d[strt + struct.unpack_from("<I", nm, 4)[0]:].split(b"\0")[0] if nm[:4] == b"\0\0\0\0" else nm.rstrip(b"\0")
            self.syms[i] = dict(name=name.decode("latin1"), value=val, sec=sec, func=typ == 0x20, cls=cls)
            i += 1 + aux
        for s in self.secs:
            s["relocs"] = {}
            for r in range(s["nrel"]):
                va, si, ty = struct.unpack_from("<IIH", d, s["rel"] + 10 * r)
                s["relocs"][va] = (self.syms[si], ty)
        self.functions, self.data = {}, {}
        for i, s in enumerate(self.secs, 1):
            here = sorted((y for y in self.syms.values() if y["sec"] == i and y["cls"] in (2, 3) and y["name"] != s["name"]), key=lambda y: y["value"])
            code = bool(s["ch"] & 0x20)
            if s["name"].startswith((".debug", ".drectve")):
                continue
            here = [y for y in here if y["func"]] if code else here
            for k, y in enumerate(here):
                end = here[k + 1]["value"] if k + 1 < len(here) else len(s["body"])
                y["start"], y["end"], y["section"] = y["value"], end, s
                (self.functions if code else self.data)[y["name"]] = y

    def commons(self):
        """uninitialised globals the linker lays out (`int x;` at file scope): name -> size"""
        return {y["name"]: y["value"] for y in self.syms.values() if y["sec"] == 0 and y["cls"] == 2 and y["value"] and not y["func"]}

    def part(self, y):
        """(bytes, {offset: (symbol, type)}) of a function or variable, offsets from its start"""
        s = y["section"]
        return s["body"][y["start"]:y["end"]], {o - y["start"]: r for o, r in s["relocs"].items() if y["start"] <= o < y["end"]}


def plain(name):
    """a C symbol's source name: `_RwFrameCreate` -> `RwFrameCreate`, `_D3DDevice_Swap@4` -> `D3DDevice_Swap`"""
    if name.startswith(("?", "__real@", "$")):
        return name
    name = re.sub(r"@\d+$", "", name)
    return name[1:] if name[:1] in "_@" else name


# ---- the game --------------------------------------------------------------------------------------------------------
_X = None


def game():
    global _X
    if _X is None:
        from xbe import Xbe
        _X = Xbe(repo_paths.orig("default.xbe"))
    return _X


def read(va, n):
    try:
        return game().read_va(va, n)
    except Exception:
        return b""


# ---- names and addresses ---------------------------------------------------------------------------------------------
def declared_name(lines, i):
    """the name declared or defined by the statement that starts at lines[i] (comment lines skipped)"""
    text = ""
    for l in lines[i:i + 24]:
        if l.strip().startswith("//") or not l.strip():
            continue
        text += " " + re.sub(r"/\*.*?\*/|//.*", "", l)
        head = re.split(r"[;={]", text)[0]
        if re.search(r"[;={]", text):
            text = head
            break
    m = re.search(r"\(\s*(?:__\w+\s+)?\*\s*(\w+)", text)                    # a function pointer variable
    if m and not re.match(r"^[^(]*\b\w+\s*\((?!\s*(?:__\w+\s+)?\*)", text):
        return m.group(1)
    m = re.search(r"(\w+)\s*\(", text)
    if m:
        return m.group(1)
    m = re.search(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$", text.strip())
    return m.group(1) if m else None


def annotations(path):
    """[(kind, va, name, line, nonmatching note or None)] of a source file or header"""
    lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    out = []
    for i, l in enumerate(lines):
        m = ANN.match(l)
        if m:
            note = None
            for k in lines[i + 1:i + 12]:
                if not k.strip().startswith("//"):
                    break
                n = re.match(r"\s*//\s*NONMATCHING:?\s*(.*)", k)
                if n:
                    note = n.group(1) or "not matching"
            out.append((m.group(1), int(m.group(2), 16), declared_name(lines, i + 1), i + 1, note))
    return out


def sources(filters=()):
    fs = [f.replace("\\", "/") for f in sorted(glob.glob(os.path.join(SRC, "**", "*.c"), recursive=True))]
    return [f for f in fs if not filters or any(x.replace("\\", "/") in f for x in filters)]


class Names:
    """name -> set of addresses, from our annotations, the tables and the library hits"""

    def __init__(self, extra=()):
        self.ours, self.lib, self.at, self.conflicts = {}, {}, {}, []
        files = sources() + glob.glob(os.path.join(INC, "renderware", "**", "*.h"), recursive=True) + list(extra)
        for f in files:
            text = open(f, encoding="utf-8", errors="replace").read()
            for kind, va, name, line, _n in annotations(f):
                if name and kind == "GLOBAL" and re.search(r"(?m)^static\b[^;={(]*\b" + re.escape(name) + r"\b", text):
                    self.at.setdefault(va, name)              # known in its own file only (File adds it there)
                    continue
                if name is None:
                    self.conflicts.append(f"{f}:{line}: no declaration under the annotation")
                    continue
                old = self.ours.setdefault(name, va)
                if old != va:
                    self.conflicts.append(f"{f}:{line}: {name} at {va:#x}, elsewhere at {old:#x}")
                self.at.setdefault(va, name)
        for r in table():
            self.add(r["name"], int(r["address"], 16))
        for r in csv.reader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8")):
            if r and r[0].startswith("0x"):
                self.add(r[1], int(r[0], 16))
        p = repo_paths.build_map("libhits.csv")
        if os.path.exists(p):
            for r in csv.DictReader(open(p, encoding="utf-8")):
                self.add(plain(r["symbol"]), int(r["address"], 16))

    def add(self, name, va):
        self.lib.setdefault(name, set()).add(va)
        self.at.setdefault(va, name)

    def of(self, name):
        if name in self.ours:
            return {self.ours[name]}
        return self.lib.get(name, set())


# ---- the comparison -------------------------------------------------------------------------------------------------
class File:
    """One compiled source file against the game."""

    def __init__(self, src, names, flags=None, out=None):
        self.src, self.names = src, names
        text = open(src, encoding="utf-8", errors="replace").read()
        m = re.search(r"//\s*RWMATCH-FLAGS:\s*(.*)", text)
        audio = "/renderware/audio/" in os.path.abspath(src).replace("\\", "/")
        self.flags = flags or (m.group(1).strip() if m else AUDIO_FLAGS if audio else FLAGS)
        self.obj, self.log = compile_file(src, self.flags, out)
        self.implied = {}                    # name -> {address: [site]} for symbols without a known address
        self.ann = [a for a in annotations(src) if a[0] == "FUNCTION"]
        self.all_ann = [(k, va, n) for k, va, n, _l, _t in annotations(src)]
        own = {name: va for kind, va, name in self.all_ann if kind in ("GLOBAL", "FUNCTION") and name}
        if any(names.ours.get(n) != va for n, va in own.items()):     # a file's own statics win over another file's of the same name, here only
            self.names = names = copy.copy(names)
            names.ours = {**names.ours, **own}
        self.results = [self.check(va, name, note) for _k, va, name, _l, note in self.ann] if self.obj else []
        if self.obj:
            self.check_data()

    def symbol(self, name):
        for t in ("_" + name, name):
            if t in self.obj.functions:
                return self.obj.functions[t]
        return next((y for t, y in self.obj.functions.items() if plain(t) == name), None)

    def check(self, va, name, note):
        """dict with bytes_ok, targets (list of complaints) .."""
        r = dict(va=va, name=name, note=note, size=0, ok=False, bytes_ok=False, targets=[], score=None)
        y = self.symbol(name)
        if y is None:
            r["targets"].append("not in the object (static and never used, or inlined everywhere)")
            return r
        body, rel = self.obj.part(y)
        body = body.rstrip(b"\xcc") if not rel or max(rel) + 4 < len(body.rstrip(b"\xcc")) + 1 else body
        r["size"], r["body"], r["rel"] = len(body), body, rel
        g = read(va, len(body))
        mask = set(k for o in rel for k in range(o, o + 4))
        tail = read(va + len(body), 1)
        r["bytes_ok"] = len(g) == len(body) and all(k in mask or g[k] == body[k] for k in range(len(body))) and \
            (tail == b"\xcc" or (va + len(body)) % 16 == 0 or not tail or any(va + len(body) == hi for _lo, hi in RANGES))
        if r["bytes_ok"]:
            for o, (sy, ty) in sorted(rel.items()):
                t = self.target(va, y, o, sy, ty, body, g)
                if t:
                    r["targets"].append(t)
        r["ok"] = r["bytes_ok"] and not r["targets"]
        return r

    def target(self, va, y, o, sy, ty, body, g):
        """complaint about one relocation, or None"""
        add, got = struct.unpack_from("<i", body, o)[0], struct.unpack_from("<I", g, o)[0]
        base = (got - add if ty == 6 else va + o + 4 + struct.unpack_from("<i", g, o)[0] - add) & 0xFFFFFFFF
        if sy["sec"] > 0 and self.obj.secs[sy["sec"] - 1] is y["section"]:                 # a jump table or a call to itself
            want = va + sy["value"] - y["start"]
            return None if base == want else f"+{o:#x}: own label {want:#x}, the game's {base:#x}"
        name = plain(sy["name"])
        known = set() if name.startswith("$") else self.names.of(name)
        m = re.match(r"__real@([0-9a-f]+)$", sy["name"])
        if m:
            raw = bytes.fromhex(m.group(1))[::-1]
            return None if read(base, len(raw)) == raw else f"+{o:#x}: constant {m.group(1)}, the game reads {read(base, len(raw))[::-1].hex()} at {base:#x}"
        if known:
            return None if base in known else f"+{o:#x}: {name} is at {'/'.join(hex(k) for k in sorted(known))}, the game uses {base:#x} ({self.names.at.get(base, '?')})"
        self.implied.setdefault(sy["name"], {}).setdefault(base, []).append(va + o)
        if len(self.implied[sy["name"]]) > 1:
            return f"+{o:#x}: {name} would be at {' and '.join(hex(k) for k in self.implied[sy['name']])}"
        return None

    def check_data(self):
        """contents of the object's own constants and variables at their (known or implied) address"""
        self.data = []
        for n, y in self.obj.data.items():
            name = plain(n)
            if n.startswith("__real@"):
                continue
            at = set() if name.startswith("$") else self.names.of(name)
            how = "known" if at else "implied"
            at = at or set(self.implied.get(n, {}))
            body, rel = self.obj.part(y)
            row = dict(name=name, size=len(body), at=sorted(at), how=how, section=y["section"]["name"], ok=None, note="")
            self.data.append(row)
            if len(at) != 1:
                row["note"] = "no address (not used by a matching function)" if not at else "several addresses"
                continue
            va = row["at"][0]
            if y["section"]["ch"] & 0x80:
                row["ok"] = True
                continue
            g = read(va, len(body))
            mask = set(k for o in rel for k in range(o, o + 4))
            body = body if y["section"]["name"] == ".data" or len(y["section"]["relocs"]) else body
            bad = [k for k in range(len(body)) if k not in mask and (k >= len(g) or g[k] != body[k])]
            if bad:
                row["note"] = f"differs at +{bad[0]:#x}"
            for o, (sy, ty) in rel.items():
                base = (struct.unpack_from("<I", g, o)[0] - struct.unpack_from("<i", body, o)[0]) & 0xFFFFFFFF
                known = self.names.of(plain(sy["name"]))
                if known and base not in known:
                    row["note"] += f" +{o:#x}: {plain(sy['name'])}, the game has {base:#x}"
            row["ok"] = not row["note"]
        for n, size in self.obj.commons().items():
            at = self.names.of(plain(n)) or set(self.implied.get(n, {}))
            if n not in self.obj.data and at:
                self.data.append(dict(name=plain(n), size=size, at=sorted(at), how="common", section=".bss", ok=True, note=""))


def compile_file(src, flags, out=None):
    """(Obj or None, compiler output)"""
    rel = os.path.relpath(src, SRC) if src.replace("\\", "/").startswith(SRC.replace("\\", "/")) else os.path.basename(src)
    o = out or os.path.join(OUT, re.sub(r"[\\/]", "__", rel)[:-2] + ".obj")
    os.makedirs(os.path.dirname(o), exist_ok=True)
    if os.path.exists(o):
        os.remove(o)
    r = xdk.run("cl", ["/nologo", "/c", "/TC", "/W3", "/I" + INC, *flags.split(), "/Fo" + o, src], capture_output=True, text=True, timeout=200)
    log = "\n".join(l for l in (r.stdout + r.stderr).splitlines() if l.strip() and l.strip() != os.path.basename(src))
    return (Obj(o) if r.returncode == 0 and os.path.exists(o) else None), log


# ---- the listing ----------------------------------------------------------------------------------------------------
def disasm(b, va):
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    return list(md.disasm(b, va))


_STARTS = None


def game_size(va, guess):
    """the function's bytes in the game: up to the next function of config/renderware_functions.csv, without the int3 padding;
    outside the table up to the padding in front of the next 16-byte boundary where a function starts"""
    global _STARTS
    if _STARTS is None:
        _STARTS = sorted(int(r["address"], 16) for r in table())
    for lo, hi in RANGES:
        if lo <= va < hi and _STARTS:
            k = bisect.bisect_right(_STARTS, va)
            end = min(hi, _STARTS[k] if k < len(_STARTS) else hi)
            return len(read(va, end - va).rstrip(b"\xcc"))
    b = read(va, max(guess * 2, 256) + 64)
    p = next((k for k in range(15 - va % 16, len(b) - 1, 16) if b[k] == 0xCC and (va + k + 1) % 16 == 0 and k >= 1 and
              (b[k + 1] != 0xCC)), None)
    if p is None:
        return min(guess, len(b))
    return len(b[:p + 1].rstrip(b"\xcc"))


def code_end(b, table):
    """length of the code in front of the function's switch tables; table(o) = offset in the function of the address at b[o:o + 4]"""
    end = len(b)
    for m in re.finditer(rb"(?s)\xff\x24[\x85\x8d\x95\x9d\xad\xb5\xbd](?=....)", b):         # jmp dword ptr [reg*4 + table]
        t = table(m.end())
        if t is not None and m.end() < t < end:
            end = t
    return end


def rows_ours(r, f):
    rel, va = r["rel"], r["va"]
    out = []
    y = f.symbol(r["name"])
    end = code_end(r["body"], lambda o: rel[o][0]["value"] + struct.unpack_from("<i", r["body"], o)[0] - y["start"] if o in rel else None)
    for i in disasm(r["body"][:end], va):
        t = f"{i.mnemonic} {i.op_str}"
        k = next((o for o in rel if i.address - va <= o < i.address - va + i.size), None)
        if k is not None:
            add = struct.unpack_from("<i", r["body"], k)[0]
            lab = plain(rel[k][0]["name"]) + (f"+{add:#x}" if add else "")
            known = f.names.of(plain(rel[k][0]["name"]))
            t = reloc_text(i, lab)
            out.append((i, t, ("rel", (min(known) + add) & 0xFFFFFFFF if len(known) == 1 else None)))
        else:
            if i.mnemonic[0] == "j" and i.op_str.startswith("0x"):
                t = f"{i.mnemonic} +{int(i.op_str, 16) - va:#x}"
            out.append((i, t, None))
    return out


def reloc_text(i, lab):
    ops = i.op_str
    if i.mnemonic in ("call", "jmp") and "[" not in ops:
        return f"{i.mnemonic} {lab}"
    return f"{i.mnemonic} " + re.sub(r"(?<![\w])(0x[0-9a-f]+|0)(?=\]|$|,)", lab, ops, count=1)


def rows_game(va, size, f):
    out = []
    rr = _relocs()
    b = read(va, size)
    b = b[:code_end(b, lambda o: struct.unpack_from("<I", b, o)[0] - va)]
    for i in disasm(b, va):
        t = f"{i.mnemonic} {i.op_str}"
        k = next((s for s in range(i.address, i.address + i.size) if s in rr), None)
        if k is not None and i.mnemonic == "push" and rr[k] < 0x1000000 and rr[k] & 0xFFFF < 0x1000 and 0x10000 < rr[k] < 0x60000:
            k = None                    # a memory hint (duration | module id) that looks like an address
        if i.mnemonic == "call" and i.op_str.startswith("0x") and k is None:
            k, tgt = i.address + 1, int(i.op_str, 16)
        elif i.mnemonic == "jmp" and i.op_str.startswith("0x") and not va <= int(i.op_str, 16) < va + size:
            k, tgt = i.address + 1, int(i.op_str, 16)
        elif k is not None:
            tgt = rr[k]
        if k is not None:
            n = f.names.at.get(tgt)
            out.append((i, reloc_text(i, n or f"{tgt:#x}"), ("rel", tgt)))
        else:
            if i.mnemonic[0] == "j" and i.op_str.startswith("0x"):
                t = f"{i.mnemonic} +{int(i.op_str, 16) - va:#x}"
            out.append((i, t, None))
    return out


_R = None


def _relocs():
    global _R
    if _R is None:
        _R = {int(r["site_va"], 16): int(r["target_va"], 16) for r in csv.DictReader(open(repo_paths.build_map("relocs.csv")))}
    return _R


def key(row, jumps=False):
    i, t, rel = row
    if rel:
        return re.sub(r"\S+\s*$", "", t.split(",")[0]) if False else (i.mnemonic, reloc_text(i, "@"))
    if i.mnemonic[0] == "j" and not jumps:
        return (i.mnemonic, "")
    return (i.mnemonic, i.op_str)


def diff(r, f):
    """(rows for printing, number of rows that differ)"""
    a, b = rows_game(r["va"], game_size(r["va"], r["size"] or 64), f), rows_ours(r, f)
    ka, kb = [key(x) for x in a], [key(x) for x in b]
    out, bad = [], 0
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ka, kb, False).get_opcodes():
        for k in range(max(i2 - i1, j2 - j1)):
            x = a[i1 + k] if i1 + k < i2 else None
            y = b[j1 + k] if j1 + k < j2 else None
            same = tag == "equal"
            if same and x[2] and y[2] and y[2][1] is not None and x[2][1] != y[2][1]:
                same = False
            bad += not same
            out.append((" " if same else "!", x, y))
    return out, bad


def show(r, f, full=False, context=2, limit=400):
    rows, bad = diff(r, f)
    keep = set()
    for k, (m, _x, _y) in enumerate(rows):
        if full or m == "!":
            keep.update(range(k - context, k + context + 1))
    last, n = -1, 0
    print(f"    {'game':<62} ours")
    for k, (m, x, y) in enumerate(rows):
        if k not in keep:
            continue
        if last >= 0 and k != last + 1:
            print("    ...")
        last = k
        g = f"{x[0].address:06x} {x[1]}" if x else ""
        o = f"{y[0].address - r['va']:4x} {y[1]}" if y else ""
        print(f"  {m} {g:<62.62} {o}")
        n += 1
        if n >= limit:
            print("    .. cut")
            break


# ---- main -----------------------------------------------------------------------------------------------------------
def order_problems(f):
    """Functions and variables of the object that do not stand in the game's order: the linker keeps the object's, so the file could match
    and still not take its place in the image. Folded functions stand elsewhere (EXTERN on a body, or an address outside RANGES) and are left out."""
    out = []
    pos = {id(s): i for i, s in enumerate(f.obj.secs)}
    ann = {(k, n): va for k, va, n in f.all_ann if n and (k != "FUNCTION" or any(lo <= va < hi for lo, hi in RANGES))}
    for kind, tab in (("FUNCTION", f.obj.functions), ("GLOBAL", f.obj.data)):
        rows = sorted((pos[id(y["section"])], y["start"], plain(n)) for n, y in tab.items())
        rows = [(s, st, n, ann[kind, n]) for s, st, n in rows if (kind, n) in ann]
        for (s, st, n, a), (s2, st2, m, b) in zip(rows, rows[1:]):
            if kind == "FUNCTION":
                if a > b:
                    out.append(f"{n} {a:#x} is written in front of {m} {b:#x}")
            elif s == s2 and b - a != st2 - st:
                out.append(f"{m} stands {st2 - st:#x} behind {n}, in the game {b - a:#x}")
    return out


def find_unannotated(f):
    code = {lo: read(lo, hi - lo) for lo, hi in RANGES}
    have = {n for _k, _v, n, _l, _t in f.ann}
    for n, y in f.obj.functions.items():
        if plain(n) in have:
            continue
        body, rel = f.obj.part(y)
        mask = set(k for o in rel for k in range(o, o + 4))
        pat = b"".join(b"." if i in mask else re.escape(body[i:i + 1]) for i in range(len(body)))
        hits = [lo + m.start() for lo, c in code.items() for m in re.finditer(b"(?s)(?=" + pat + b")", c) if (lo + m.start()) % 16 == 0]
        print(f"  {plain(n):<44} {len(body):5} bytes: " + (", ".join(hex(h) for h in hits[:6]) + (f" .. ({len(hits)})" if len(hits) > 6 else "") if hits else "-"))


def main(argv=None):
    ap = argparse.ArgumentParser(usage=__doc__)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--show", action="store_true")
    ap.add_argument("--full", action="store_true")
    ap.add_argument("--va", action="append", default=[])
    ap.add_argument("--flags")
    ap.add_argument("--sweep", action="store_true")
    ap.add_argument("--find", action="store_true")
    ap.add_argument("--data", action="store_true")
    ap.add_argument("--quiet", action="store_true")
    a = ap.parse_args(argv)
    extra = [f for f in a.files if os.path.isfile(f) and not os.path.abspath(f).replace("\\", "/").startswith(SRC.replace("\\", "/"))]
    srcs = (sources([f for f in a.files if f not in extra]) if len(extra) < len(a.files) or not a.files else []) + extra
    if not srcs:
        sys.exit("no such file under src/renderware/")
    names = Names(extra)
    vas = {int(v, 16) for v in a.va}
    if a.sweep:
        for s in srcs:
            print(os.path.basename(s))
            for fl in SWEEP:
                f = File(s, names, fl, os.path.join(OUT, "sweep.obj"))
                ok = [r for r in f.results if r["ok"]]
                print(f"  {len(ok):3} / {len(f.results)}  {sum(r['size'] for r in ok):6} bytes  {fl}")
        return 0
    bad = 0
    total = dict(files=0, functions=0, match=0, nonmatching=0, bytes=0, match_bytes=0)
    rows = []
    for s in srcs:
        f = File(s, names, a.flags)
        rel = os.path.relpath(s, SRC).replace("\\", "/") if s not in extra else s
        if f.obj is None:
            print(f"{rel}: does not compile\n{f.log}")
            bad += 1
            continue
        if f.log and not a.quiet:
            print("  " + f.log.replace("\n", "\n  "))
        ok = sum(r["ok"] for r in f.results)
        nm = [r for r in f.results if not r["ok"] and r["note"]]
        dbad = [d for d in f.data if d["ok"] is False]
        total["files"] += 1
        total["functions"] += len(f.results)
        total["match"] += ok
        total["nonmatching"] += len(nm)
        total["bytes"] += sum(game_size(r["va"], r["size"] or 64) for r in f.results)
        total["match_bytes"] += sum(r["size"] for r in f.results if r["ok"])
        print(f"{rel:<44} {ok:3} / {len(f.results):3} match" + (f", {len(nm)} marked NONMATCHING" if nm else "") + (f", {len(dbad)} variables differ" if dbad else ""))
        for r in f.results:
            rows.append(dict(file=rel, va=f"0x{r['va']:08X}", name=r["name"], size=r["size"], match=r["ok"], note=r["note"]))
            if vas and r["va"] not in vas:
                continue
            if r["ok"]:
                if r["note"]:
                    print(f"  MATCH but marked NONMATCHING: {r['va']:#x} {r['name']}")
                    bad += 1
                elif len(srcs) == 1 and not a.quiet:
                    print(f"  MATCH  {r['va']:#x} {r['name']} ({r['size']})")
                if a.full and vas:
                    show(r, f, True)
                continue
            n = diff(r, f)[1] if "body" in r else None
            r["score"] = n
            rows[-1]["score"] = n
            bad += not r["note"]
            if len(srcs) == 1 or not r["note"]:
                print(f"  {'near ' if r['note'] else 'DIFF '}  {r['va']:#x} {r['name']} ({r['size']}, the game {game_size(r['va'], r['size'] or 64)}): " +
                      (f"{n} rows" if not r["bytes_ok"] else "bytes equal, targets differ") + (f"  [{r['note']}]" if r["note"] else ""))
                for t in r["targets"]:
                    print("         " + t)
            if a.show and "body" in r:
                show(r, f, a.full)
        if a.data or dbad:
            for d in f.data:
                if a.data or d["ok"] is False:
                    print(f"  {'data ' if d['ok'] else 'DATA?' if d['ok'] is False else '  -  '}  {'/'.join(hex(v) for v in d['at']) or '?':<10} {d['size']:5} {d['section']:<7} {d['name']} ({d['how']}) {d['note']}")
        bad += len(dbad)
        for t in order_problems(f):
            print("  ORDER  " + t)
            bad += 1
        if a.find:
            find_unannotated(f)
    for c in names.conflicts:
        print("  names: " + c)
    print(f"{total['files']} files: {total['match']} of {total['functions']} functions match, {total['match_bytes']} of {total['bytes']} bytes; "
          f"{total['nonmatching']} marked NONMATCHING")
    if not a.files and not a.flags:
        p = os.path.join(ROOT, "build", "reports", "rwmatch.json")
        os.makedirs(os.path.dirname(p), exist_ok=True)
        json.dump(dict(total=total, functions=rows), open(p, "w"), indent=1)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

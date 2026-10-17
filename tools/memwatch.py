"""Watch game memory live while playing in xemu (docs/PLAYING.md "Watching memory while you play").

usage: python tools/play.py --original --watch 0x54FFA0+0x8E4:byte:mapState      # play and watch (the common case)
       python tools/play.py --original --sheet 1                                  # the xemu lines of sheet section 1
       python tools/memwatch.py view [--port 1250]          # the live table (play.py opens it in its own window)
       python tools/memwatch.py sheet 1                     # list the watches --sheet 1 would set, and the actions
       python tools/memwatch.py check SPEC...               # parse specs (and resolve names) without running xemu

The GDB stub takes one client, and xemurun holds it during play, so the sampling lives inside xemurun
(--mem-watch*): every 1/HZ s it interrupts the guest, reads every watch in that one stop, and continues. Each
sample goes to build/memwatch/live_p<port>.json (the viewer reads it) and every change to
build/memwatch/<timestamp>_p<port>.log, one timestamped line per change.

Watch spec: EXPR[:TYPE[:LABEL]]   (or EXPR:LABEL with the default type dword)
  EXPR   0x550884                   an address
         0x54FFA0+0x8E4             object at 0x54FFA0, field +0x8E4 (offsets: + or -, hex or decimal)
         +0x8E4                     relative to --base (e.g. --base 0x54FFA0, a widget instance)
         *0x4D532C+0xC              the dword at 0x4D532C, then +0xC (a pointer field)
         [[0x4D532C]+0x10]+0x4      brackets for longer pointer chains
         g_textBank+0x8, C_vt_003AB4D0+0x8E4
                                    a data name from config/symbols.csv, a widget class named in the question sheet
                                    (its instance address), or a map symbol on an MVP build
  TYPE   byte u8 i8 word u16 short i16 dword u32 int i32 ptr float double qword bool
         str[N] wstr[N] (text, N chars, default 32) hex[N] (N raw bytes, default 16)
  File (--watch-file): one spec per line, '#' comments, and 'base 0x...' lines that set the base for the lines after.

Addresses are guest virtual addresses of the game you run: the question sheet's are the retail game's, so use them
with --original. An MVP build lays its data out differently (map symbols work there).
"""
import argparse
import csv
import json
import os
import re
import struct
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUTDIR = os.path.join(ROOT, "build", "memwatch")
SHEET = os.path.join(ROOT, "docs", "research", "frontend-widgets-questions.md")
SYMBOLS = os.path.join(ROOT, "config", "symbols.csv")
BLOCK = 0x100            # reads are cached in aligned blocks for one stop (a block never crosses a page)
UNREADABLE_S = 0.5       # a watch must stay unreadable this long before '?' is logged as a change

TYPES = {               # name -> (size, struct fmt or kind)
    "byte": (1, "<B"), "u8": (1, "<B"), "i8": (1, "<b"), "sbyte": (1, "<b"), "bool": (1, "<B"),
    "word": (2, "<H"), "u16": (2, "<H"), "short": (2, "<h"), "i16": (2, "<h"),
    "dword": (4, "<I"), "u32": (4, "<I"), "int": (4, "<i"), "i32": (4, "<i"), "ptr": (4, "ptr"),
    "float": (4, "<f"), "f32": (4, "<f"), "double": (8, "<d"), "qword": (8, "<Q"),
}


def live_path(port):
    return os.path.join(OUTDIR, f"live_p{port}.json")


# ---------------------------------------------------------------- names
_names = {}


def _load_names():
    if _names:
        return _names
    try:
        with open(SYMBOLS, newline="", encoding="utf-8") as f:
            for row in csv.DictReader(f):
                if row.get("kind") == "data" and row.get("name"):
                    _names.setdefault(row["name"], int(row["address"], 16))
    except OSError:
        pass
    for sec in sheet_sections():
        if sec["instance"] is not None:
            _names.setdefault(sec["cls"], sec["instance"])
    for n, va in (("g_widgetMgr", 0x54FF30), ("g_textBank", 0x4D532C), ("g_screenMgr", 0x559390),
                  ("g_feCurrentScreen", 0x557A70)):    # retail addresses used across the docs and xemurun
        _names.setdefault(n, va)
    return _names


def resolve_name(name, extra=None):
    """A name -> address: extra (e.g. an MVP map's symbols) first, then symbols.csv data, then sheet classes."""
    if extra:
        va = extra(name)
        if va is not None:
            return va
    va = _load_names().get(name)
    if va is None:
        raise ValueError(f"unknown name {name!r} (not in config/symbols.csv data, the question sheet's classes"
                         f"{' or the map' if extra else ''}); use 0xVA")
    return va


# ---------------------------------------------------------------- expressions
class Expr:
    """An address expression: a list of terms summed, each a number, a name or a nested deref."""
    _tok = re.compile(r"\s*(?:(0x[0-9A-Fa-f]+|\d+)|([A-Za-z_?@$][\w?@$]*)|(\*)|(\[)|(\])|([+-]))")

    def __init__(self, text, base=None):
        self.text = text
        self.pos = 0
        self.base = base
        self.tree = self._sum(top=True)
        if self.pos != len(text):
            raise ValueError(f"bad address {text!r} near {text[self.pos:]!r}")

    def _next(self):
        m = self._tok.match(self.text, self.pos)
        if not m or m.end() == self.pos:
            return None, None
        return m, m.lastindex

    def _sum(self, top=False):
        terms = []
        sign = 1
        m, k = self._next()
        if top and m and k == 6 and m.group(6) == "+":         # '+0x8E4': relative to --base
            if self.base is None:
                raise ValueError(f"{self.text!r} is relative ('+0x..') but no --base is set")
            terms.append(("num", self.base))
        while True:
            m, k = self._next()
            if m is None:
                break
            if k == 6:
                sign = 1 if m.group(6) == "+" else -1
                self.pos = m.end()
                continue
            if k == 5:
                break
            self.pos = m.end()
            if k == 1:
                terms.append(("num", sign * int(m.group(1), 0)))
            elif k == 2:
                if sign < 0:
                    raise ValueError(f"cannot subtract a name in {self.text!r}")
                terms.append(("name", m.group(2)))
            elif k == 3:                  # *TERM: deref the next single term
                m2, k2 = self._next()
                if m2 is None or k2 not in (1, 2, 4):
                    raise ValueError(f"'*' needs an address after it in {self.text!r}")
                self.pos = m2.end()
                if k2 == 4:
                    inner = self._sum()
                    self._close()
                else:
                    inner = [("num", int(m2.group(1), 0))] if k2 == 1 else [("name", m2.group(2))]
                terms.append(("deref", inner))
            elif k == 4:
                inner = self._sum()
                self._close()
                terms.append(("deref", inner))
            sign = 1
        if not terms:
            raise ValueError(f"empty address in {self.text!r}")
        return terms

    def _close(self):
        m, k = self._next()
        if m is None or k != 5:
            raise ValueError(f"missing ']' in {self.text!r}")
        self.pos = m.end()

    def resolve_names(self, extra=None):
        def walk(terms):
            out = []
            for kind, v in terms:
                if kind == "name":
                    out.append(("num", resolve_name(v, extra)))
                elif kind == "deref":
                    out.append(("deref", walk(v)))
                else:
                    out.append((kind, v))
            return out
        self.tree = walk(self.tree)
        return self

    @property
    def static(self):
        return all(k == "num" for k, _ in self.tree)

    def eval(self, read_dword):
        """-> (address, None) or (None, reason) when a pointer on the way is unreadable or null."""
        def walk(terms):
            total = 0
            for kind, v in terms:
                if kind == "num":
                    total += v
                else:
                    p, why = walk(v)
                    if p is None:
                        return None, why
                    d = read_dword(p & 0xFFFFFFFF)
                    if d is None:
                        return None, f"unreadable {p & 0xFFFFFFFF:#x}"
                    if d == 0:
                        return None, f"null at {p & 0xFFFFFFFF:#x}"
                    total += d
            return total & 0xFFFFFFFF, None
        return walk(self.tree)


class Watch:
    def __init__(self, spec, base=None, label=None):
        self.spec = spec
        # EXPR[:TYPE[:LABEL]] or EXPR:LABEL (type dword); the label may itself hold ':'
        expr, typ, lab = spec, "dword", None
        if ":" in spec:
            expr, rest = spec.split(":", 1)
            t, _, l2 = rest.partition(":")
            if self._type_ok(t.strip()):
                typ, lab = t.strip().lower(), (l2 or None)
            elif l2 and re.match(r"^[A-Za-z]+\d*$", t.strip()):   # EXPR:wrd:label - a mistyped type
                raise ValueError(f"unknown type {t.strip()!r}; types: {' '.join(TYPES)} str[N] wstr[N] hex[N]")
            else:
                lab = rest
        self.expr = Expr(expr.strip(), base)
        self.addr_text = expr.strip()
        self.type = typ
        tm = re.match(r"([a-z]+)(\d*)$", typ)
        self.kind, n = tm.group(1), tm.group(2)
        if self.kind in ("str", "wstr"):
            self.count = int(n or 32)
            self.size = self.count * (2 if self.kind == "wstr" else 1)
        elif self.kind == "hex":
            self.count = self.size = int(n or 16)
        else:
            self.size = TYPES[self.kind][0]
        self.label = (label or lab or self.addr_text).strip()

    @staticmethod
    def _type_ok(t):
        tm = re.match(r"([A-Za-z]+)(\d*)$", t)
        k = tm.group(1).lower() if tm else ""
        return k in TYPES and not tm.group(2) or k in ("str", "wstr", "hex")

    def decode(self, b):
        if b is None or len(b) < self.size:
            return None
        if self.kind == "str":
            return b.split(b"\0")[0].decode("latin1")
        if self.kind == "wstr":
            s = b.decode("utf-16-le", "replace")
            return s.split("\0")[0]
        if self.kind == "hex":
            return b.hex(" ")
        fmt = TYPES[self.kind][1]
        if fmt == "ptr":
            return struct.unpack("<I", b[:4])[0]
        return struct.unpack(fmt, b[:self.size])[0]

    def fmt(self, v):
        if v is None:
            return "?"
        if self.kind in ("str", "wstr"):
            return repr(v)
        if self.kind == "hex":
            return v
        if self.kind == "ptr":
            return f"{v:#010x}"
        if self.kind in ("float", "f32", "double"):
            return f"{v:.6g}"
        if self.kind == "bool":
            return f"{v} ({'true' if v == 1 else 'false' if v == 0 else '!'})"
        if self.kind == "qword":
            return f"{v:#018x}"
        if isinstance(v, int) and (v > 9 or v < -9):
            mask = (1 << (8 * self.size)) - 1
            return f"{v} ({v & mask:#x})"
        return str(v)


def load_file(path, base=None):
    """A watch file -> specs as (spec, base) pairs."""
    out = []
    for line in open(path, encoding="utf-8"):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        m = re.match(r"base\s+(\S+)$", line)
        if m:
            base = Expr(m.group(1)).resolve_names().eval(lambda va: None)[0]
            continue
        out.append((line, base))
    return out


# ---------------------------------------------------------------- the question sheet
def sheet_sections(path=SHEET):
    """Sections of docs/research/frontend-widgets-questions.md: [{num, cls, title, instance, size, lines}]."""
    try:
        text = open(path, encoding="utf-8").read().splitlines()
    except OSError:
        return []
    secs, cur = [], None
    for ln in text:
        m = re.match(r"^## (?:(\d+)\.\s+([\w]+):\s*(.*)|(Base classes.*))$", ln)
        if m:
            cur = {"num": m.group(1) or "base", "cls": m.group(2) or "base", "title": m.group(3) or m.group(4),
                   "instance": None, "size": None, "lines": []}
            secs.append(cur)
            continue
        if ln.startswith("## "):
            cur = None
            continue
        if cur is None:
            continue
        cur["lines"].append(ln)
        mi = re.search(r"\*\*instance\*\*[^=]*=\s*(0x[0-9A-Fa-f]+)(?:,\s*size\s*(0x[0-9A-Fa-f]+))?", ln)
        if mi and cur["instance"] is None:
            cur["instance"] = int(mi.group(1), 16)
            cur["size"] = int(mi.group(2), 16) if mi.group(2) else None
    return secs


def find_section(key, path=SHEET):
    k = key.strip().lower()
    for s in sheet_sections(path):
        if k in (s["num"], s["cls"].lower()) or (len(k) >= 5 and s["cls"].lower().endswith(k)):
            return s
    names = ", ".join(f"{s['num']}={s['cls']}" for s in sheet_sections(path))
    raise SystemExit(f"--sheet {key}: no such section; sections: {names}")


TYPE_WORDS = {"byte": "byte", "bytes": "byte", "word": "word", "words": "word", "short": "short", "shorts": "short",
              "dword": "dword", "dwords": "dword", "float": "float", "floats": "float", "qword": "qword",
              "qwords": "qword", "double": "double", "doubles": "double"}
_xtok = re.compile(r"\b(bytes?|words?|shorts?|dwords?|floats?|qwords?|doubles?)\b|"
                   r"(0x[0-9A-Fa-f]+)(?:\s*\.\.\s*(0x[0-9A-Fa-f]+))?(?:\s*\+\s*(0x[0-9A-Fa-f]+))?")


def sheet_watches(key, path=SHEET):
    """-> (section, [(spec, label)], [(question, action text, parsed?)]). Every *xemu* line of the section is read:
    its type words (byte/dword/float/...) apply to the addresses after them; 'A..B' is a range; 'X+0xN' is X+N.
    Addresses below 0x10000 are values, not addresses, and are skipped."""
    sec = find_section(key, path)
    inst, size = sec["instance"], sec["size"]
    watches, notes, seen = [], [], {}
    q = None
    lines = sec["lines"]
    i = 0
    while i < len(lines):
        ln = lines[i]
        mq = re.match(r"^(\d+)\.\s", ln)
        if mq:
            q = int(mq.group(1))
        mx = re.match(r"^\s*\*xemu\*:\s*(.*)$", ln)
        i += 1
        if not mx:
            continue
        text = mx.group(1)
        while i < len(lines) and lines[i].startswith("   ") and lines[i].strip() and \
                not re.match(r"^\s*(\*xemu\*|\d+\.\s)", lines[i]):
            text += " " + lines[i].strip()
            i += 1
        typ, found = "dword", 0
        for m in _xtok.finditer(text):
            if m.group(1):
                typ = TYPE_WORDS[m.group(1).lower()]
                continue
            a = int(m.group(2), 16)
            if m.group(4):
                a += int(m.group(4), 16)
            if a < 0x10000:
                continue
            end = int(m.group(3), 16) if m.group(3) else a
            step = TYPES[typ][0]
            for va in range(a, min(end, a + 32 * step) + 1, step):
                found += 1
                if inst is not None and size and inst <= va < inst + size:
                    where = f"+{va - inst:#x}"
                else:
                    where = f"{va:#x}"
                lab = f"q{q} {where}" if q else where
                if (va, typ) in seen:
                    continue
                seen[(va, typ)] = lab
                watches.append((f"{va:#x}:{typ}", lab))
        notes.append((q, text, found > 0))
    return sec, watches, notes


# ---------------------------------------------------------------- the sampler (runs inside xemurun)
class Sampler:
    """Reads every watch in one guest stop. xemurun calls due()/sample(); sample() takes a function that halts the
    guest and returns a resume function (or None when a real event beat the interrupt)."""

    def __init__(self, watches, hz=4.0, port=1250, notes=None, title=""):
        self.w = watches
        self.period = 1.0 / max(0.1, hz)
        self.hz = hz
        self.port = port
        self.t0 = time.time()
        self.next_t = self.t0
        self.vals = [None] * len(watches)
        self.addr = [None] * len(watches)
        self.nchg = [0] * len(watches)
        self.tchg = [None] * len(watches)
        self.prev = [None] * len(watches)
        self.first = True
        self.halts = []                       # ms per stop (interrupt -> continue sent)
        self.slow = []                        # (t, ms) of stops of 50 ms or more
        self.none_since = [None] * len(watches)
        self.nsamples = 0
        os.makedirs(OUTDIR, exist_ok=True)
        stamp = time.strftime("%Y%m%d_%H%M%S")
        self.log_path = os.path.join(OUTDIR, f"{stamp}_p{port}.log")
        self.live = live_path(port)
        self.log = open(self.log_path, "w", encoding="utf-8")
        self.notes = notes or []
        self.title = title
        self.log.write(f"# memwatch {time.strftime('%Y-%m-%d %H:%M:%S')}  port {port}  {hz:g} Hz  {title}\n")
        for i, w in enumerate(watches):
            self.log.write(f"#  w{i + 1}  {w.label:<24} {w.addr_text:<28} {w.type}\n")
        self.log.write("# t(s)    clock         label = value | label: old -> new\n")
        self.log.flush()

    def due(self, now=None):
        return (now or time.time()) >= self.next_t

    def wait(self, now=None):
        return max(0.0, self.next_t - (now or time.time()))

    def sample(self, read):
        """read(va, n) -> bytes|None, valid while the guest is stopped. Returns the per-watch values."""
        cache = {}

        def block(ba):
            if ba not in cache:
                cache[ba] = read(ba, BLOCK)
            return cache[ba]

        def mem(va, n):
            out = b""
            while n > 0:
                ba = va & ~(BLOCK - 1)
                b = block(ba)
                if b is None or len(b) < BLOCK:
                    # an unreadable block: try just the bytes asked for (e.g. the end of a mapping)
                    b2 = read(va, n)
                    return (out + b2) if b2 else (out or None)
                k = min(n, ba + BLOCK - va)
                out += b[va - ba:va - ba + k]
                va += k
                n -= k
            return out

        def dword(va):
            b = mem(va, 4)
            return struct.unpack("<I", b)[0] if b and len(b) == 4 else None

        out = []
        for w in self.w:
            va, why = w.expr.eval(dword)
            out.append((va, w.decode(mem(va, w.size)) if va is not None else None, why))
        return out

    def record(self, results, halt_ms):
        now = time.time()
        t = now - self.t0
        self.nsamples += 1
        self.halts.append(halt_ms)
        clock = time.strftime("%H:%M:%S", time.localtime(now)) + f".{int(now * 1000) % 1000:03d}"
        if halt_ms >= 50:
            self.slow.append((round(t, 2), round(halt_ms, 1)))
        for i, (va, v, why) in enumerate(results):
            w = self.w[i]
            if v is None and self.vals[i] is not None:
                # unreadable: committed only after UNREADABLE_S, so the boot-time page-table switch (every
                # address reads E14 for a few samples) and one-sample glitches do not log as changes
                self.none_since[i] = self.none_since[i] or t
                if t - self.none_since[i] < UNREADABLE_S:
                    continue
            else:
                self.none_since[i] = None
            shown = w.fmt(v) if v is not None else f"? ({why})" if why else "?"
            if self.first:
                self.log.write(f"{t:8.2f}  {clock}  {w.label} = {shown}" +
                               (f"  @{va:#x}" if va is not None and not w.expr.static else "") + "\n")
            elif v != self.vals[i] or (va != self.addr[i] and v is not None):
                old = w.fmt(self.vals[i]) if self.vals[i] is not None else "?"
                self.log.write(f"{t:8.2f}  {clock}  {w.label}: {old} -> {shown}" +
                               (f"  @{va:#x}" if va != self.addr[i] and va is not None else "") + "\n")
                self.prev[i] = self.vals[i]
                self.nchg[i] += 1
                self.tchg[i] = t
            self.vals[i], self.addr[i] = v, va
        self.first = False
        self.log.flush()
        self.write_live(now, ended=False)

    def stats(self):
        h = sorted(self.halts)
        if not h:
            return {}
        return {"n": len(h), "mean_ms": sum(h) / len(h), "p95_ms": h[min(len(h) - 1, int(len(h) * 0.95))],
                "p99_ms": h[min(len(h) - 1, int(len(h) * 0.99))], "max_ms": h[-1], "slow": self.slow[-20:],
                "n_slow": len(self.slow)}

    def write_live(self, now, ended):
        rows = []
        for i, w in enumerate(self.w):
            rows.append({"label": w.label, "spec": w.addr_text, "type": w.type,
                         "addr": f"{self.addr[i]:#x}" if self.addr[i] is not None else None,
                         "value": w.fmt(self.vals[i]) if self.vals[i] is not None else "?",
                         "prev": w.fmt(self.prev[i]) if self.prev[i] is not None else None,
                         "changes": self.nchg[i], "changed_t": self.tchg[i]})
        d = {"t": now - self.t0, "wall": now, "hz": self.hz, "port": self.port, "title": self.title,
             "samples": self.nsamples, "stall": self.stats(), "log": os.path.relpath(self.log_path, ROOT),
             "ended": ended, "rows": rows, "notes": self.notes}
        tmp = self.live + ".tmp"
        try:
            with open(tmp, "w", encoding="utf-8") as f:
                json.dump(d, f)
            os.replace(tmp, self.live)
        except OSError:                      # the viewer had it open at that instant: the next sample rewrites it
            pass

    def close(self):
        s = self.stats()
        if s:
            line = (f"# end: {s['n']} samples; guest stopped per sample: mean {s['mean_ms']:.1f} ms, "
                    f"p95 {s['p95_ms']:.1f} ms, p99 {s['p99_ms']:.1f} ms, max {s['max_ms']:.1f} ms; "
                    f"{s['n_slow']} stops >= 50 ms" +
                    (" (t s, ms: " + ", ".join(f"{t:g} {ms:g}" for t, ms in self.slow[:10]) + ")"
                     if self.slow else ""))
        else:
            line = "# end: no samples (the game never ran?)"
        self.log.write(line + "\n")
        self.log.close()
        self.write_live(time.time(), ended=True)
        return line[2:] + f"; log {os.path.relpath(self.log_path, ROOT)}"


def build_sampler(specs, files, sheet, base, hz, port, map_lookup=None):
    """Specs/files/sheet (as xemurun's --mem-watch* options) -> Sampler, or None when nothing is watched."""
    ws, notes, title = parse_watches(specs, files, sheet, base, map_lookup)
    return Sampler(ws, hz=hz, port=port, notes=notes, title=title) if ws else None


def parse_watches(specs, files, sheet, base, map_lookup=None):
    """-> ([Watch], sheet notes, title); SystemExit with the reason on a bad spec."""
    b = None
    if base:
        b = Expr(base).resolve_names(map_lookup).eval(lambda va: None)[0]
    pairs, notes, title = [], [], ""
    if sheet:
        sec, ws, nts = sheet_watches(sheet)
        title = f"sheet {sec['num']} {sec['cls']}" + (f" (instance {sec['instance']:#x})" if sec["instance"] else "")
        pairs += [(s, None, lab) for s, lab in ws]
        notes = [f"q{q}: {t}" + ("" if ok else "   [no address parsed: add it by hand]") for q, t, ok in nts]
        if b is None and sec["instance"] is not None:
            b = sec["instance"]
    for f in files:
        pairs += [(s, fb if fb is not None else b, None) for s, fb in load_file(f, b)]
    pairs += [(s, b, None) for s in specs]
    ws = []
    for s, bb, lab in pairs:
        try:
            w = Watch(s, bb, lab)
            w.expr.resolve_names(map_lookup)
        except (ValueError, KeyError) as e:
            raise SystemExit(f"watch {s!r}: {e}")
        ws.append(w)
    return ws, notes, title


# ---------------------------------------------------------------- the viewer
def _enable_vt():
    if os.name == "nt":
        try:
            import ctypes
            k = ctypes.windll.kernel32
            h = k.GetStdHandle(-11)
            mode = ctypes.c_uint32()
            if k.GetConsoleMode(h, ctypes.byref(mode)):
                k.SetConsoleMode(h, mode.value | 0x0004)
        except Exception:  # noqa: BLE001 - plain output still works
            pass


def _key_pressed():
    if os.name == "nt":
        import msvcrt
        if msvcrt.kbhit():
            msvcrt.getwch()
            return True
    return False


def render(d, width, hl_secs):
    now_t = d.get("t", 0.0)
    st = d.get("stall") or {}
    out = []
    head = (f"memwatch  port {d.get('port')}  {d.get('hz', 0):g} Hz  t={now_t:7.1f}s  samples {d.get('samples', 0)}"
            + (f"  game paused per sample: {st['mean_ms']:.1f} ms avg, {st['max_ms']:.0f} max"
               + (f", {st['n_slow']} over 50 ms" if st.get("n_slow") else "") if st else ""))
    out.append("\x1b[1m" + head[:width] + "\x1b[0m")
    if d.get("title"):
        out.append(d["title"][:width])
    out.append(f"log: {d.get('log', '')}"[:width])
    out.append("")
    rows = d.get("rows", [])
    lw = max([5] + [len(r["label"]) for r in rows])
    lw = min(lw, 28)
    aw = max([7] + [len(r["addr"] or "?") for r in rows])
    out.append(f"{'label':<{lw}}  {'address':<{aw}}  {'type':<6} {'value':<22} {'was':<14} {'chg':>4} {'last':>7}")
    for r in rows:
        ago = now_t - r["changed_t"] if r["changed_t"] is not None else None
        line = (f"{r['label'][:lw]:<{lw}}  {(r['addr'] or '?'):<{aw}}  {r['type']:<6} {r['value']:<22} "
                f"{(r['prev'] or ''):<14} {r['changes']:>4} "
                f"{(f'{ago:6.1f}s' if ago is not None else '      -'):>7}")[:width]
        if ago is not None and ago < hl_secs:
            line = "\x1b[30;43m" + line + "\x1b[0m"          # changed in the last few seconds
        elif r["changes"]:
            line = "\x1b[33m" + line + "\x1b[0m"
        out.append(line)
    if d.get("notes"):
        out.append("")
        out.append("what to do (from the question sheet):")
        for n in d["notes"]:
            while n:
                out.append("  " + n[:width - 2])
                n = n[width - 2:]
    if d.get("ended"):
        out.append("")
        out.append("\x1b[1msession ended.\x1b[0m Press any key to close this window (closes by itself in 10 min).")
    else:
        out.append("")
        out.append("yellow bar = changed in the last %gs, yellow = changed before. Ctrl-C closes the viewer only." %
                   hl_secs)
    return out


def view(a):
    _enable_vt()
    path = a.file or live_path(a.port)
    deadline_wait = time.time() + a.wait
    shown_wait = False
    while not os.path.exists(path):
        if time.time() > deadline_wait:
            print(f"no {os.path.relpath(path, ROOT)} after {a.wait:g} s: start play.py with --watch first")
            return 1
        if not shown_wait:
            print(f"waiting for {os.path.relpath(path, ROOT)} (play.py --watch / xemurun --mem-watch) ...")
            shown_wait = True
        time.sleep(0.5)
    start = time.time()
    ended_at = None
    sys.stdout.write("\x1b[2J")
    while True:
        try:
            d = json.load(open(path, encoding="utf-8"))
        except (OSError, ValueError):
            time.sleep(0.05)
            continue
        try:
            width = max(60, os.get_terminal_size().columns - 1)
        except OSError:
            width = 120
        lines = render(d, width, a.highlight)
        sys.stdout.write("\x1b[H" + "\n".join(l + "\x1b[K" for l in lines) + "\x1b[J")
        sys.stdout.flush()
        if d.get("ended"):
            ended_at = ended_at or time.time()
            if _key_pressed() or time.time() - ended_at > 600 or a.once:
                return 0
        elif a.once:
            return 0
        elif time.time() - d.get("wall", time.time()) > 30:
            sys.stdout.write("\n(no update for 30 s: the game is stopped at a breakpoint or xemu is gone)\x1b[K")
            if time.time() - d.get("wall") > 600 and time.time() - start > 600:
                return 0
        time.sleep(1.0 / a.rate)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    v = sub.add_parser("view", help="the live table of a running session")
    v.add_argument("--port", type=int, default=1250, help="the session's GDB port (play.py: 1250)")
    v.add_argument("--file", help="a live_p<port>.json file instead")
    v.add_argument("--rate", type=float, default=8, help="redraws per second")
    v.add_argument("--highlight", type=float, default=3, help="seconds a changed row stays highlighted")
    v.add_argument("--wait", type=float, default=300, help="seconds to wait for the session to start")
    v.add_argument("--once", action="store_true", help="print the table once and exit")
    s = sub.add_parser("sheet", help="the watches --sheet SECTION sets, and the sheet's actions")
    s.add_argument("section", nargs="?", help="number, class (C_vt_003AB4D0 or AB4D0) or 'base'; none = list")
    c = sub.add_parser("check", help="parse watch specs without running anything")
    c.add_argument("spec", nargs="+")
    c.add_argument("--base")
    a = ap.parse_args()
    if a.cmd == "view":
        try:
            return view(a)
        except KeyboardInterrupt:
            return 0
    if a.cmd == "sheet":
        if not a.section:
            for sec in sheet_sections():
                _, ws, nts = sheet_watches(sec["num"])
                inst = f"{sec['instance']:#x}" if sec["instance"] is not None else "-"
                print(f"{sec['num']:>4}  {sec['cls']:<16} instance {inst:<9} {len(ws):>3} watches  "
                      f"{sum(1 for n in nts if not n[2])} actions without an address")
            return 0
        sec, ws, nts = sheet_watches(a.section)
        print(f"section {sec['num']} {sec['cls']}: {sec['title']}")
        if sec["instance"] is not None:
            print(f"instance {sec['instance']:#x}" + (f", size {sec['size']:#x}" if sec["size"] else "") +
                  f"  (so +0xNN specs are relative to it with --sheet; e.g. --watch +0x10:dword)")
        for spec, lab in ws:
            print(f"  {spec:<18} {lab}")
        print("actions:")
        for q, t, ok in nts:
            print(f"  q{q}: {t}" + ("" if ok else "   [no address parsed]"))
        return 0
    b = Expr(a.base).resolve_names().eval(lambda va: None)[0] if a.base else None
    for sp in a.spec:
        try:
            w = Watch(sp, b)
            w.expr.resolve_names()
        except (ValueError, KeyError) as e:
            print(f"{sp}: ERROR {e}")
            continue
        addr = f"{w.expr.eval(lambda va: None)[0]:#x}" if w.expr.static else "(pointer chain)"
        print(f"{sp}: label {w.label!r}, type {w.type} ({w.size} bytes), address {addr}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

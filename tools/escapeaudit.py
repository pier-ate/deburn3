"""Audit the harness drivers' escape arrays against how the game really references each global.

Drivers keep globals "possibly written elsewhere" for LTCG with arrays like
    void *volatile harness_escape_x[] = { &g_a, &g_b };      (also g_drvEscape*, g_escape*, g_pins, ...)
Every `void *[const] volatile NAME[] = { ... }` in harness/ (.cpp and .h) is parsed and each `&g_x`
(or `&g_obj.member`, `&g_arr[i]`) entry is resolved to a game address from config/symbols.csv, a
`// 0x...` comment on its declaration in src/, include/ or harness/, or a hex suffix in its name
(g_fe_571474). The XBE is then scanned for every reference to the object's range:

  ADDR-TAKEN   some code takes its address (push imm / mov reg,imm / cmp imm / lea [abs]) or a data word
               points into it: the game lets the address escape, keep the escape.
  DIRECT-RW    every reference is a direct load/store ([abs] or [reg+abs] array indexing) and at least one
               is a store: the game never takes its address and writes it itself, so LTCG sees a plain
               global. Candidate to remove from the escape array (esc303: 0x1A8C90, 0xD5F30 matched by
               un-escaping).
  DIRECT-RO    direct loads only, no store and no address taken. Keep the escape: esc284 removed exactly
               these (0xFB810, 0x16D00, 0xC3370, 0x137F50) and lost 4 MATCHes; the game's LTCG still treated
               them as possibly written (initialised data / written outside the /GL view).
  FIELD-OF-ADDR-TAKEN  (esc312) would be DIRECT-RW/DIRECT-RO, but the global lies inside a larger object whose
               extent is known from evidence and some address inside that object (outside the global's own range)
               is taken: the game lets the whole object escape, so keep the escape. Column `enclosing` names it:
               `name@0xBASE+0xOFF(how) taken 0xT`. Extents (enclosing_objects()), no proximity guesses:
                 decl  `extern T g_x; // 0xADDR` / `T g_x[N]` in src/ or include/ with T's size from a
                       `CheckSize_T[sizeof(T) == 0x..]` / static_assert, a `size 0x..` comment, else the last
                       `// +0x..` member offset + its size (struct_sizes());
                 note  any comment or symbols.csv note `0xBASE+0xOFF` / `0xBASE, +0xOFF`;
                 sym   symbols.csv notes `inside / field of / member of / byte after g_X`;
                 flow  the game's own `mov reg, T` / `lea reg, [T]` then `[reg+d]` in the same function.
                 this:0xF  (esc329) `mov reg, T` (or lea) live at `call F` / `jmp F`, and F reads that register's
                       entry value as a base: T's object covers T + F's largest [reg+d] + size (entry_reg_extents():
                       linear scan of F from its entry, following reg copies, recursing 3 levels into calls that pass
                       the value on). A register read before it is written is a parameter, whatever F's convention
                       (`this` in ecx, eax/esi/edi/ebx under LTCG), so no convention table is needed. E.g.
                       `mov eax, 0x60EA00; call CB3World::Release 0x1AA990` writes [edi+0x144384]: g_world covers
                       0x752D81; `mov esi, 0x4115E8` -> 0x155330 covers g_fe_411BE4 (esc326's case).
               Evidence: 0x60EA28 g_entityClockFlag = g_raceClock.m_running (CRaceClock +0x28, `mov ecx,0x60EA00;
               call Update`): un-escaped by esc305, it gave 0x16EF0 a false 8 (esc310: 28 re-escaped).
               (esc329) Entries an earlier --unescape removed are audited too: every `// escNNN: not escaped (...): a, b`
               note in harness/ gives a row with column `escaped`=0 (array `(escNNN: not escaped)`). esc312 audited only
               array entries, so a removed global no other array still listed was never re-checked: that is how
               0x60EA24 (g_raceClock.m_newRate, esc316) and 0x411BE4 (g_soundMgr+0x68D4, esc326) were missed, though
               the decl evidence already covered 0x60EA24. Re-escape rows with escaped=0 and a FIELD/ADDR class.
               Not covered: objects with no size evidence (e.g. whether 0x44D158 g_numGoalsDone belongs to the block
               at 0x44CFC8), pointers stored in memory (`mov [0x44CFBC], 0x44CB20` counts as taking 0x44CB20, but
               fields reached only through the loaded pointer give no extent), stack-passed object addresses
               (`push T; call F`: F's [esp+k] parameter is not followed), and code after F's first ret / unconditional
               jmp (entry_reg_extents stops there, so fields F touches only past an early return give no extent).
  NO-REFS      the address is known but nothing in the XBE references it.
  UNKNOWN-ADDR no game address found for the name.

Members (`&g_obj.m_x`) are classified on the whole object's range (column `member`=1): the field offset
is not resolved, so treat those rows as hints only.

Object size: the declared scalar type's size if the extern declaration is a plain scalar, else the
distance to the next known data address (symbols.csv + all comment addresses), capped at 0x2000.

Output build/reports/escapeaudit.tsv: driver, tu, array, entry, global, addr, size, member, class,
n_direct, n_store, n_addr, n_data, addr_sites, nonmatching (the TU's NONMATCHING functions, from
build/progress.json, whose game body references the object), near_taken (nearest address the game takes at or
below the global, within 0x1000: information only; esc305 measured it does NOT predict which removals cost a
MATCH, taken addresses are too dense), enclosing (FIELD evidence), escaped (1 = in an array, 0 = an esc305-style
`not escaped` note: --unescape ignores those rows, --reescape uses the TU's own rows).

esc305 outcome (117 TUs, DIRECT-RW entries used by NONMATCHING functions removed per TU): 107 TUs no MATCH change,
2 gained (0xE0CA0, 0xBA100), 10 lost at least one MATCH when everything was removed (single-global culprits:
g_numGoalsDone, g_44D14C, g_profile, g_fe_4D4248, g_fe_570414). So DIRECT-RW is a candidate list, not a verdict:
always re-run progress.py on the TU after --unescape and --restore on any loss.

Usage:
    python tools/escapeaudit.py                 # whole tree
    python tools/escapeaudit.py --tu frontend   # only drivers whose path contains the substring
    python tools/escapeaudit.py --class DIRECT-ONLY --nm   # print only that class, only rows with NONMATCHING users
    python tools/escapeaudit.py --addr 0x571474 # just the reference list of one address
    python tools/escapeaudit.py --unescape frontend/flow/flow_003.cpp --tag esc305   # drop that TU's DIRECT-RW
        # entries used by NONMATCHING functions (reads the last .tsv; backs files up in build/escapeaudit_bak/)
    python tools/escapeaudit.py --restore frontend/flow/flow_003.cpp                 # undo it
        # (only right after --unescape: it copies the whole pre-unescape file back, later edits are lost)
    python tools/escapeaudit.py --reescape frontend/flow/flow_003.cpp [--only g_a,g_b] --tag esc312
        # put back entries an `escNNN: not escaped` comment lists (default: those the last .tsv classes
        # FIELD-OF-ADDR-TAKEN / ADDR-TAKEN); --undo-reescape <tu> undoes it from build/escapeaudit_bak_reescape/
        # (esc360) names no code mentions any more (retired: g_entityClockFlag) are reported and left in the note;
        # entries go after the array's last CODE token, so a trailing comma or comment is safe (tools/test_escapeaudit.py)
Then run `python tools/progress.py --no-map <tu>` and compare the TU's MATCH set (esc305 kept removals that
lost nothing).
"""
import argparse
import bisect
import csv
import glob
import json
import os
import re
import struct
import sys

from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_AC_WRITE
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
try:
    import repo_paths
    XBE = os.path.join(repo_paths.input_root(), "orig", "default.xbe") if hasattr(repo_paths, "input_root") else None
except Exception:
    XBE = None
if not XBE or not os.path.exists(XBE):
    XBE = os.path.join(ROOT, "orig", "default.xbe")

CODE_SECTIONS = {".text", "XMV", "DSOUND", "WMADEC", "XONLINE", "XNET", "D3D", "XGRPH", "XPP"}
ARRAY_RE = re.compile(r"void\s*\*\s*(?:const\s+)?volatile\s+(\w+)\s*\[[^\]]*\]\s*=\s*\{(.*?)\}\s*;", re.S)
SCALARS = {"float": 4, "int": 4, "unsigned": 4, "unsigned int": 4, "long": 4, "unsigned long": 4, "DWORD": 4,
           "bool": 1, "char": 1, "unsigned char": 1, "signed char": 1, "BYTE": 1, "short": 2,
           "unsigned short": 2, "WORD": 2, "UINT": 4, "BOOL": 4, "uint32_t": 4, "int32_t": 4,
           "uint8_t": 1, "int8_t": 1, "uint16_t": 2, "int16_t": 2, "U32": 4, "S32": 4, "U8": 1, "U16": 2}


def load_xbe():
    data = open(XBE, "rb").read()
    base = struct.unpack_from("<I", data, 0x104)[0]
    nsec = struct.unpack_from("<I", data, 0x11C)[0]
    hdr = struct.unpack_from("<I", data, 0x120)[0] - base
    secs = []
    for i in range(nsec):
        flags, va, vsize, raw, rsize, name_addr = struct.unpack_from("<IIIIII", data, hdr + i * 0x38)
        nm = data[name_addr - base:name_addr - base + 16].split(b"\0")[0].decode()
        secs.append((nm, va, raw, rsize))
    return data, secs


def strip_comments(t):
    t = re.sub(r"/\*.*?\*/", " ", t, flags=re.S)
    return re.sub(r"//[^\n]*", "", t)


def parse_arrays():
    """[(driver relpath, array name, entry text, base identifier, member?)]"""
    out = []
    files = glob.glob(os.path.join(ROOT, "harness", "**", "*.cpp"), recursive=True) + \
        glob.glob(os.path.join(ROOT, "harness", "**", "*.h"), recursive=True)
    for f in sorted(files):
        t = open(f, encoding="utf-8", errors="replace").read()
        if "volatile" not in t:
            continue
        for m in ARRAY_RE.finditer(strip_comments(t)):
            for ent in m.group(2).split(","):
                e = ent.strip()
                e = re.sub(r"^\(\s*void\s*\*\s*\)\s*", "", e)
                mm = re.match(r"&\s*\(?\s*((?:\w+::)*\w+)(.*)$", e)
                if not mm:
                    continue
                rest = mm.group(2).strip().rstrip(")")
                out.append((os.path.relpath(f, ROOT).replace("\\", "/"), m.group(1), re.sub(r"\s+", "", e),
                            mm.group(1), bool(rest), 1))
        # (esc329) entries an earlier --unescape removed: `// escNNN: not escaped (...): g_a, g_b`. esc312 saw only
        # array entries, so a removed global no array still listed (0x60EA24, 0x411BE4) was never re-checked.
        for m in NOTE_RE.finditer(t):
            for n in m.group(3).split(","):
                n = n.strip()
                if re.fullmatch(r"\w+", n):
                    out.append((os.path.relpath(f, ROOT).replace("\\", "/"), "(%s: not escaped)" % m.group(2),
                                "&" + n, n, False, 0))
    return out


def tu_of(drv):
    """harness/a/b/x.drv.cpp | x.extra.cpp -> a\\b\\x.cpp (progress.json key); headers -> None"""
    if not drv.endswith(".cpp"):
        return None
    rel = drv[len("harness/"):]
    d, b = os.path.split(rel)
    return os.path.join(d, b.split(".")[0] + ".cpp").replace("/", "\\")


def address_book(names):
    """name -> (addr, scalar size or None); plus sorted list of every known data address."""
    addrs = {}
    known = set()
    with open(os.path.join(ROOT, "config", "symbols.csv"), newline="", encoding="utf-8") as fh:
        for r in csv.DictReader(fh):
            try:
                a = int(r["address"], 16)
            except (ValueError, TypeError):
                continue
            if r["kind"] == "data":
                known.add(a)
                n = r["name"].split("::")[-1] if r["name"].startswith("g_") is False and "::" in r["name"] else r["name"]
                addrs.setdefault(r["name"], (a, None))
                addrs.setdefault(n, (a, None))
    decl = re.compile(r"^[^\n;]*?\b(?:extern\s+)?((?:(?:const|volatile|static|unsigned|signed|struct|class)\s+)*[\w:<>]+(?:\s+(?:int|long|char|short))?)\s*\*?\s*\b(\w+)\s*(\[[^\]]*\])?\s*;\s*//[^\n]*?\b0x([0-9A-Fa-f]{5,8})\b", re.M)
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.*"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "harness", "**", "*.*"), recursive=True):
        if not f.endswith((".cpp", ".h", ".c", ".hpp")):
            continue
        t = open(f, encoding="utf-8", errors="replace").read()
        for m in decl.finditer(t):
            a = int(m.group(4), 16)
            if not (0x36B7C0 <= a < 0x780000):
                continue
            known.add(a)
            typ = re.sub(r"\b(const|volatile|static|extern)\b", "", m.group(1)).strip()
            typ = re.sub(r"\s+", " ", typ)
            line = m.group(0)
            ptr = "*" in line.split(m.group(2))[0]
            size = 4 if ptr else SCALARS.get(typ)
            if m.group(3):
                size = None
            old = addrs.get(m.group(2))
            if old is None or (old[1] is None and size is not None and old[0] == a):
                addrs[m.group(2)] = (a, size)
    for n in names:
        if n not in addrs:
            mm = re.search(r"_([0-9A-Fa-f]{6,8})$", n)
            if mm:
                a = int(mm.group(1), 16)
                if 0x36B7C0 <= a < 0x780000:
                    addrs[n] = (a, None)
    return addrs, sorted(known)


class Refs:
    def __init__(self):
        self.data, self.secs = load_xbe()
        self.cs = Cs(CS_ARCH_X86, CS_MODE_32)
        self.cs.detail = True
        self.funcs = []
        with open(os.path.join(ROOT, "build", "map", "functions.csv"), newline="") as fh:
            for r in csv.DictReader(fh):
                self.funcs.append((int(r["va"], 16), int(r["size"])))
        self.funcs.sort()
        self.fstarts = [f[0] for f in self.funcs]
        self.cache = {}

    def func_at(self, va):
        i = bisect.bisect_right(self.fstarts, va) - 1
        if i >= 0 and va < self.funcs[i][0] + max(self.funcs[i][1], 1):
            return self.funcs[i]
        return None

    def insns(self, f):
        if f not in self.cache:
            va, size = f
            for nm, sva, raw, rsize in self.secs:
                if sva <= va < sva + rsize:
                    code = self.data[raw + va - sva: raw + va - sva + size]
                    break
            else:
                code = b""
            self.cache[f] = list(self.cs.disasm(code, va))
        return self.cache[f]

    def scan(self, ranges):
        """ranges: sorted [(lo, hi, key)]; -> key -> list of (kind, site va, text)"""
        los = [r[0] for r in ranges]
        res = {r[2]: [] for r in ranges}
        seen = set()

        def hit_key(v):
            i = bisect.bisect_right(los, v) - 1
            if i >= 0 and v < ranges[i][1]:
                return ranges[i][2]
            return None

        for nm, sva, raw, rsize in self.secs:
            buf = self.data[raw:raw + rsize]
            code = nm in CODE_SECTIONS
            for align in (range(4) if code else (0,)):
                n = (len(buf) - align) // 4
                for j, (v,) in enumerate(struct.iter_unpack("<I", buf[align:align + n * 4])):
                    if v < 0x36B7C0 or v >= 0x780000:
                        continue
                    key = hit_key(v)
                    if key is None:
                        continue
                    site = sva + align + j * 4
                    if not code:
                        res[key].append(("data", site, "dd 0x%X" % v))
                        continue
                    f = self.func_at(site)
                    if f is None:
                        res[key].append(("code?", site, "dd 0x%X (outside known functions)" % v))
                        continue
                    for ins in self.insns(f):
                        if ins.address <= site < ins.address + ins.size:
                            if (ins.address, key) in seen:
                                break
                            seen.add((ins.address, key))
                            kind = None
                            for op in ins.operands:
                                if op.type == X86_OP_IMM and (op.imm & 0xFFFFFFFF) == v:
                                    kind = "imm"
                                elif op.type == X86_OP_MEM and (op.mem.disp & 0xFFFFFFFF) == v:
                                    if ins.mnemonic == "lea":
                                        kind = "lea"
                                    else:
                                        kind = "direct" if op.mem.base == 0 and op.mem.index == 0 else "indexed"
                                        if op.access & CS_AC_WRITE:
                                            kind += "-st"
                            if kind:
                                res[key].append((kind, ins.address, "%s %s" % (ins.mnemonic, ins.op_str)))
                            break
        return res


BAK = os.path.join(ROOT, "build", "escapeaudit_bak")
NEAR = 0x1000
DATA_LO, DATA_HI = 0x36B7C0, 0x780000
MAX_OBJ = 0x200000      # largest believable object extent (the entity manager 0x60EA00 spans ~0x12B800)
CALLER_SAVED = {"eax", "ecx", "edx"}


def struct_sizes():
    """struct/class name -> size lower bound from include/ and src/ definitions: an explicit `size 0x..` /
    `sizeof 0x..` / `0x.. bytes` comment on or just above the header line, else the largest `// +0x..` member
    offset comment in the body + 4 (+ N*elem for a scalar `m_x[N]` member at that offset)."""
    sizes = {}
    exact = {}
    hdr = re.compile(r"^[ \t]*(?:struct|class)\s+(\w+)\b[^;{\n]*\n?\s*\{", re.M)
    files = glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + \
        glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True) + \
        glob.glob(os.path.join(ROOT, "src", "**", "*.h"), recursive=True)
    for f in files:
        t = open(f, encoding="utf-8", errors="replace").read()
        if "+0x" not in t and "size" not in t:
            continue
        for m in hdr.finditer(t):
            name = m.group(1)
            i, depth = m.end(), 1
            while i < len(t) and depth:
                c = t[i]
                if c == "{":
                    depth += 1
                elif c == "}":
                    depth -= 1
                i += 1
            body = t[m.end():i]
            pre = t[max(0, t.rfind("\n", 0, max(0, m.start() - 1)) - 300):m.end()]
            pre = "\n".join(pre.splitlines()[-4:])
            mm = re.search(r"\bsize(?:of)?\s*[=:]?\s*0x([0-9A-Fa-f]+)\b", pre) or \
                re.search(r"\b0x([0-9A-Fa-f]+)\s*bytes", pre)
            size = int(mm.group(1), 16) if mm else 0
            best = -1
            for line in body.splitlines():
                om = re.search(r"//\s*\+\s*0x([0-9A-Fa-f]+)", line)
                if not om:
                    continue
                off = int(om.group(1), 16)
                code = line[:om.start()]
                end = off + 4
                sm = re.match(r"\s*((?:unsigned |signed )?\w+)\s+(\*?)\s*\w+\s*;", code)
                if sm and not sm.group(2) and sm.group(1) in SCALARS:
                    end = off + SCALARS[sm.group(1)]
                am = re.search(r"\b(\w[\w ]*?)\s+\**\w+\s*\[\s*(0x[0-9A-Fa-f]+|\d+)\s*\]", code)
                if am:
                    end = off + SCALARS.get(am.group(1).strip(), 4) * int(am.group(2), 0)
                best = max(best, end)
            if 0 < size < MAX_OBJ:
                sizes[name] = max(sizes.get(name, 0), size)
            elif 0 < best < MAX_OBJ:
                sizes[name] = max(sizes.get(name, 0), best)
        # exact sizes: `typedef char CheckSize_X[sizeof(X) == 0x.. ? 1 : -1];` (and static_assert) win
        for m in re.finditer(r"sizeof\s*\(\s*(\w+)\s*\)\s*==\s*(0x[0-9A-Fa-f]+|\d+)", t):
            exact[m.group(1)] = int(m.group(2), 0)
    sizes.update(exact)
    return sizes


ENTRY_REGS = ("eax", "ecx", "edx", "ebx", "esi", "edi")
_ENTRY_EXT = {}
FULL_REG = {"al": "eax", "ah": "eax", "ax": "eax", "cl": "ecx", "ch": "ecx", "cx": "ecx", "dl": "edx", "dh": "edx",
            "dx": "edx", "bl": "ebx", "bh": "ebx", "bx": "ebx", "si": "esi", "di": "edi"}


def entry_reg_extents(refs, f, depth=0):
    """(esc329) register -> max (disp + access size) the function f reaches through the value that register holds at
    entry: a linear scan from the entry, following reg-to-reg copies (`mov esi, ecx`), until the value is overwritten,
    a call clobbers eax/ecx/edx, or the first ret/jmp ends the straight path. Only a register read before it is written
    counts, so it is one of f's parameters (`this` in ecx for thiscall, eax/esi/edi/ebx for the LTCG conventions):
    no convention table is needed. Calls inside f that pass the value on (`mov ecx, esi; call g`) add g's extent for
    that register (3 levels deep). Indexed accesses ([reg+idx*s+d]) give no extent."""
    key = f[0]
    if key in _ENTRY_EXT:
        return _ENTRY_EXT[key]
    _ENTRY_EXT[key] = {}            # cycle guard
    alias = {r: r for r in ENTRY_REGS}
    ext = {}
    for ins in refs.insns(f):
        ops = ins.operands
        m = ins.mnemonic
        for op in ops:
            if op.type == X86_OP_MEM and op.mem.base and op.mem.index == 0 and m != "lea":
                rn = ins.reg_name(op.mem.base)
                if rn in alias and 0 <= op.mem.disp < MAX_OBJ:
                    src = alias[rn]
                    ext[src] = max(ext.get(src, 0), op.mem.disp + max(op.size, 1))
        if m in ("call", "jmp") and ops and ops[0].type == X86_OP_IMM and depth < 3:
            g = refs.func_at(ops[0].imm & 0xFFFFFFFF)
            if g and g[0] == (ops[0].imm & 0xFFFFFFFF):
                ge = entry_reg_extents(refs, g, depth + 1)
                for q, src in alias.items():
                    if q in ge:
                        ext[src] = max(ext.get(src, 0), ge[q])
        if m == "call":
            for r in CALLER_SAVED:
                alias.pop(r, None)
            continue
        if m in ("ret", "jmp"):
            break
        if m == "mov" and len(ops) == 2 and ops[0].type == 1 and ops[1].type == 1:
            s = ins.reg_name(ops[1].reg)
            d = ins.reg_name(ops[0].reg)
            if s in alias:
                alias[d] = alias[s]
            else:
                alias.pop(d, None)
            continue
        try:
            written = ins.regs_access()[1]
        except Exception:
            written = [op.reg for op in ops[:1] if op.type == 1]
        for w in written:
            alias.pop(FULL_REG.get(ins.reg_name(w), ins.reg_name(w)), None)
        if not alias:
            break
    ext = {r: v for r, v in ext.items() if 0 < v < MAX_OBJ}
    _ENTRY_EXT[key] = ext
    return ext


def enclosing_objects(refs, taken_sites):
    """Objects whose extent is known from evidence, as [(lo, hi, name, how)]:
      decl   `extern T g_x; // 0xADDR` (src/ and include/ only: harness definitions are stand-in storage) with
             T a struct of known size (struct_sizes()), or `T g_x[N]` with a scalar/struct T
      note   any comment or symbols.csv note writing `0xBASE+0xOFF` / `0xBASE, +0xOFF` (base in the data
             area): the object at BASE covers BASE+OFF (e.g. `0x60EA00+0x12B784`, `profile block at 0x44CB20,
             +0x548`)
      flow   the game itself: `mov reg, T` / `lea reg, [T]` followed (same function, linear scan, until reg is
             rewritten or a call clobbers eax/ecx/edx) by `[reg+d]` accesses: T's object covers T+d+size
      sym    symbols.csv notes `inside g_X` / `field of g_X` / `byte after g_X`: g_X's object covers the row
    No extent comes from 'the next symbol's start' alone: taken addresses are too dense for proximity to mean
    containment (esc305's near_taken column)."""
    ssz = struct_sizes()
    names = {}
    objs = []
    symrows = []
    with open(os.path.join(ROOT, "config", "symbols.csv"), newline="", encoding="utf-8") as fh:
        for r in csv.DictReader(fh):
            try:
                a = int(r["address"], 16)
            except (ValueError, TypeError):
                continue
            if r["kind"] == "data" and DATA_LO <= a < DATA_HI:
                names.setdefault(a, r["name"])
                symrows.append((a, r["name"], r.get("notes") or ""))
    rel = re.compile(r"\b0x([0-9A-Fa-f]{5,8})\s*,?\s*\+\s*0x([0-9A-Fa-f]+)\b")

    def add_rel(text, how):
        for m in rel.finditer(text):
            b, off = int(m.group(1), 16), int(m.group(2), 16)
            if DATA_LO <= b < DATA_HI and 0 < off < MAX_OBJ:
                objs.append((b, b + off + 4, None, how))
    for a, n, notes in symrows:
        add_rel(notes, "note")
    decl = re.compile(r"^[^\n;(]*?\b(?:extern\s+)?(?:(?:const|volatile|static|struct|class)\s+)*(\w+)\s+(\w+)\s*"
                      r"(?:\[\s*(0x[0-9A-Fa-f]+|\d+)\s*\])?\s*;\s*//[^\n]*?\b0x([0-9A-Fa-f]{5,8})\b", re.M)
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.*"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "harness", "**", "*.*"), recursive=True):
        if not f.endswith((".cpp", ".h", ".c", ".hpp")):
            continue
        t = open(f, encoding="utf-8", errors="replace").read()
        for line in re.findall(r"//[^\n]*\+\s*0x[^\n]*", t):
            add_rel(line, "note")
        for m in decl.finditer(t):
            a = int(m.group(4), 16)
            if not (DATA_LO <= a < DATA_HI):
                continue
            names.setdefault(a, m.group(2))
            el = ssz.get(m.group(1)) or SCALARS.get(m.group(1))
            if not el or os.sep + "harness" + os.sep in f or "/harness/" in f:
                # harness definitions are stand-in storage (g_flowRecords[3] overlaps g_raceState): names only
                continue
            n = int(m.group(3), 0) if m.group(3) else 1
            if el * n > 4 and el * n < MAX_OBJ:
                objs.append((a, a + el * n, m.group(2), "decl"))
    sym_by_name = {n: a for a, n, _ in symrows}
    for a, n, notes in symrows:
        for m in re.finditer(r"\b(?:inside|field of|member of|byte after)\s+(g_\w+)", notes):
            b = sym_by_name.get(m.group(1))
            if b is not None and b < a < b + MAX_OBJ:
                objs.append((b, a + 4, m.group(1), "sym"))
    # flow: base registers loaded with a data address
    funcs = sorted({refs.func_at(s) for s in taken_sites if refs.func_at(s)})
    ext = {}
    cext = {}           # (call evidence) T -> (hi, callee va)
    for f in funcs:
        regs = {}
        for ins in refs.insns(f):
            ops = ins.operands
            if ins.mnemonic in ("call", "jmp") and ops and ops[0].type == X86_OP_IMM and regs:
                g = refs.func_at(ops[0].imm & 0xFFFFFFFF)
                if g and g[0] == (ops[0].imm & 0xFFFFFFFF):
                    ge = entry_reg_extents(refs, g)
                    for r, t0 in regs.items():
                        if r in ge and t0 + ge[r] > cext.get(t0, (t0, 0))[0]:
                            cext[t0] = (t0 + ge[r], g[0])
            if ins.mnemonic == "call":
                for r in CALLER_SAVED:
                    regs.pop(r, None)
                continue
            for op in ops:
                if op.type == X86_OP_MEM and op.mem.base and op.mem.index == 0:
                    rn = ins.reg_name(op.mem.base)
                    if rn in regs:
                        t0 = regs[rn]
                        d = op.mem.disp
                        if 0 <= d < MAX_OBJ:
                            ext[t0] = max(ext.get(t0, t0), t0 + d + max(op.size, 1))
            if ins.mnemonic in ("mov", "lea") and len(ops) == 2 and ops[0].type == 1:
                dst = ins.reg_name(ops[0].reg)
                v = None
                if ins.mnemonic == "mov" and ops[1].type == X86_OP_IMM:
                    v = ops[1].imm & 0xFFFFFFFF
                elif ins.mnemonic == "lea" and ops[1].mem.base == 0 and ops[1].mem.index == 0:
                    v = ops[1].mem.disp & 0xFFFFFFFF
                if v is not None and DATA_LO <= v < DATA_HI:
                    regs[dst] = v
                    continue
            if ops and ops[0].type == 1 and ins.mnemonic not in ("cmp", "test", "push"):
                regs.pop(ins.reg_name(ops[0].reg), None)
            if ins.mnemonic in ("ret", "jmp"):
                regs = {}
    for t0, hi in ext.items():
        if hi > t0:
            objs.append((t0, hi, None, "flow"))
    for t0, (hi, g) in cext.items():
        if hi > t0:
            objs.append((t0, hi, None, "this:0x%X" % g))
    out = []
    for lo, hi, n, how in objs:
        out.append((lo, hi, n or names.get(lo) or "obj_0x%06X" % lo, how))
    out.sort()
    return out


def unescape(tu, only, tag):
    """Drop the TU's DIRECT-RW plain entries that NONMATCHING functions use (or just `only`) from its escape
    arrays, after backing every touched file up under build/escapeaudit_bak/ (--restore puts them back)."""
    rows = list(csv.DictReader(open(os.path.join(ROOT, "build", "reports", "escapeaudit.tsv"), encoding="utf-8"),
                               delimiter="\t"))
    tu = tu.replace("/", "\\")
    want = {}
    for r in rows:
        if r["tu"] != tu or r["class"] != "DIRECT-RW" or r["member"] != "0" or r.get("escaped", "1") != "1":
            continue
        if (only and r["global"] in only) or (not only and r["nonmatching"]):
            want.setdefault(r["driver"], set()).add(r["global"])
    for drv, names in sorted(want.items()):
        path = os.path.join(ROOT, drv)
        t = open(path, encoding="utf-8", newline="").read()
        bak = os.path.join(BAK, drv)
        if not os.path.exists(bak):
            os.makedirs(os.path.dirname(bak), exist_ok=True)
            open(bak, "w", encoding="utf-8", newline="").write(t)
        done = []

        def fix(m):
            body = m.group(0)
            mine = []
            for n in names:
                cast = r"(?:\(\s*void\s*\*\s*\)\s*)?"
                ent = cast + r"&\s*%s" % re.escape(n)
                for p in (ent + r"\s*,\s*", r"\s*,\s*" + ent + r"(?=\s*[}/])", ent + r"(?=\s*[}/])"):
                    body, k = re.subn(p, "", body, count=1)
                    if k:
                        mine.append(n)
                        break
            if not mine:
                return body
            done.extend(mine)
            if re.fullmatch(r"[^{]*\{\s*(//[^\n]*\n\s*)*\}\s*;.*", body, re.S):
                body = body.replace("{", "{ 0", 1)
            ind = re.match(r"[ \t]*", body).group(0)
            return "%s// %s: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py " \
                   "DIRECT-RW): %s\n%s" % (ind, tag, ", ".join(mine), body)

        t2 = re.sub(r"^[ \t]*(?:static\s+)?void\s*\*\s*(?:const\s+)?volatile\s+\w+\s*\[[^\]]*\]\s*=\s*\{.*?\}\s*;",
                    fix, t, flags=re.S | re.M)
        if done:
            open(path, "w", encoding="utf-8", newline="").write(t2)
        print("%s: removed %s" % (drv, ",".join(sorted(set(done))) or "-"))


BAK_RE = os.path.join(ROOT, "build", "escapeaudit_bak_reescape")
NOTE_RE = re.compile(r"^([ \t]*)// (esc\d+): not escaped \(game never takes the address[^\n]*?\): ([^\n]*)\n", re.M)


def _last_code_index(s):
    """Index of the last character of s outside // and /* */ comments that is not whitespace (-1 if none)."""
    last, i, n = -1, 0, len(s)
    while i < n:
        if s.startswith("//", i):
            j = s.find("\n", i)
            i = n if j < 0 else j
        elif s.startswith("/*", i):
            j = s.find("*/", i + 2)
            i = n if j < 0 else j + 2
        else:
            if not s[i].isspace():
                last = i
            i += 1
    return last


def append_entries(arr, names):
    """`arr` (a whole `void *volatile X[] = { ... };` declaration) with `&name` entries appended to its initialiser.
    A `{ 0 }` placeholder is replaced. Otherwise the separator is decided by the last CODE character before the
    closing brace, so a trailing comma or comment after the last entry is handled (esc339/esc360: `&g_a, /* note */
    };` used to become `&g_a, /* note */, &g_b }`, C2143, and a trailing `// note` swallowed the new entries)."""
    ents = ", ".join("&" + n for n in names)
    z = re.search(r"\{\s*0\s*\}", arr)
    if z:
        return arr[:z.start()] + "{ " + ents + " }" + arr[z.end():]
    k = arr.rindex("}")
    i = _last_code_index(arr[:k])
    sep = "" if i < 0 or arr[i] in "{," else ","
    tail = arr[i + 1:k].rstrip()           # comments between the last entry and the brace stay where they are
    if re.search(r"//[^\n]*$", tail):      # a trailing line comment: the new entries go on their own line
        ind = re.match(r"[ \t]*", arr).group(0)
        return arr[:i + 1] + sep + tail + "\n" + ind + "    " + ents + "\n" + ind + arr[k:]
    return arr[:i + 1] + sep + tail + " " + ents + " " + arr[k:]


def reescape(tu, only, tag):
    """Put back entries an earlier --unescape removed: for each `// escNNN: not escaped (...): a, b` comment in
    the TU's harness files, the names in `only` (default: every listed name the last .tsv now classes
    FIELD-OF-ADDR-TAKEN or ADDR-TAKEN) go back into the array right below the comment, and the comment keeps the
    rest (a `// <tag>: re-escaped ...` line records it). Backups in build/escapeaudit_bak_reescape/
    (--undo-reescape)."""
    if only is None:
        rows = csv.DictReader(open(os.path.join(ROOT, "build", "reports", "escapeaudit.tsv"), encoding="utf-8"),
                              delimiter="\t")
        key = os.path.normpath(tu).replace("/", "\\")
        only = {r["global"] for r in rows if r["class"] in ("FIELD-OF-ADDR-TAKEN", "ADDR-TAKEN") and
                r["tu"] == key}
    tu = tu.replace("\\", "/")
    base = os.path.join(ROOT, "harness", os.path.splitext(tu)[0])
    # (esc360) a name an old note lists may since have been retired (esc315: g_entityClockFlag became
    # g_raceClock.m_running; re-escaping it gave C2065): keep only names some code (not a comment) still mentions
    code = []
    for p in ([os.path.join(ROOT, "src", tu)] + glob.glob(base + ".*") +
              glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) +
              glob.glob(os.path.join(ROOT, "harness", "**", "*.h"), recursive=True)):
        if os.path.isfile(p):
            with open(p, encoding="utf-8", errors="replace") as f:
                code.append(strip_comments(f.read()))
    code = "\n".join(code)
    gone = {n for n in only if not re.search(r"\b%s\b" % re.escape(n), code)}
    if gone:
        print("not re-escaped (no declaration left; retired name?): %s" % ", ".join(sorted(gone)))
        only = set(only) - gone
    # (esc329) drop older backups of this TU so --undo-reescape restores only what this run changed
    for old in glob.glob(os.path.join(BAK_RE, "harness", os.path.splitext(tu)[0]) + ".*"):
        os.remove(old)
    for path in sorted(glob.glob(base + ".*")):
        t = open(path, encoding="utf-8", newline="").read()
        done = []

        def fix(m):
            ind, old_tag, names = m.group(1), m.group(2), [n.strip() for n in m.group(3).split(",") if n.strip()]
            back = [n for n in names if n in only]
            if not back:
                return m.group(0)
            keep = [n for n in names if n not in only]
            done.extend(back)
            out = ""
            if keep:
                out += m.group(0).replace(m.group(3), ", ".join(keep))
            out += "%s// %s: re-escaped %s (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose " \
                   "address the game takes; %s had un-escaped it)\n" % (ind, tag, ", ".join(back), old_tag)
            return out + "\x00" + "\x01".join(back) + "\x00"

        t2 = NOTE_RE.sub(fix, t)
        if not done:
            continue

        def put(m):
            return append_entries(m.group(2), m.group(1).split("\x01"))

        t3 = re.sub(r"\x00([^\x00]*)\x00((?:[ \t]*//[^\n]*\n)*[^\n]*?void\s*\*\s*(?:const\s+)?volatile\s+\w+\s*"
                    r"\[[^\]]*\]\s*=\s*\{.*?\}\s*;)", put, t2, flags=re.S)
        if "\x00" in t3:
            print("%s: could not find the array below the note, unchanged" % os.path.relpath(path, ROOT))
            continue
        bak = os.path.join(BAK_RE, os.path.relpath(path, ROOT))
        # (esc329) always the state right before THIS re-escape: keeping the first backup ever made (esc312's) meant
        # --undo-reescape would have copied a weeks-old file back over every later edit
        os.makedirs(os.path.dirname(bak), exist_ok=True)
        open(bak, "w", encoding="utf-8", newline="").write(t)
        open(path, "w", encoding="utf-8", newline="").write(t3)
        print("%s: re-escaped %s" % (os.path.relpath(path, ROOT).replace("\\", "/"), ",".join(done)))


def undo_reescape(tu):
    tu = tu.replace("\\", "/")
    base = os.path.join(BAK_RE, "harness", os.path.splitext(tu)[0])
    for f in glob.glob(base + ".*"):
        dst = os.path.join(ROOT, os.path.relpath(f, BAK_RE))
        open(dst, "w", encoding="utf-8", newline="").write(open(f, encoding="utf-8", newline="").read())
        os.remove(f)
        print("undone", os.path.relpath(dst, ROOT))


def restore(tu):
    tu = tu.replace("\\", "/")
    base = os.path.join(BAK, "harness", os.path.splitext(tu)[0])
    for f in glob.glob(base + ".*"):
        dst = os.path.join(ROOT, os.path.relpath(f, BAK))
        open(dst, "w", encoding="utf-8", newline="").write(open(f, encoding="utf-8", newline="").read())
        os.remove(f)
        print("restored", os.path.relpath(dst, ROOT))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--unescape", metavar="TU", help="rewrite the TU's arrays (e.g. frontend/flow/flow_003.cpp): drop its "
                    "DIRECT-RW plain entries used by NONMATCHING functions; backups in build/escapeaudit_bak/")
    ap.add_argument("--only", help="with --unescape: comma list of globals to drop instead")
    ap.add_argument("--tag", default="escapeaudit", help="with --unescape: comment tag (e.g. the task name)")
    ap.add_argument("--restore", metavar="TU", help="put back the files --unescape backed up for this TU")
    ap.add_argument("--tu", help="only drivers whose path contains this substring")
    ap.add_argument("--class", dest="cls", help="print only rows of this class")
    ap.add_argument("--nm", action="store_true", help="print only rows with NONMATCHING users")
    ap.add_argument("--addr", help="list every reference to one address (hex) and exit")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "escapeaudit.tsv"))
    ap.add_argument("--reescape", metavar="TU", help="put back entries an earlier --unescape removed that are now "
                    "FIELD-OF-ADDR-TAKEN/ADDR-TAKEN (or --only names); backups in build/escapeaudit_bak_reescape/")
    ap.add_argument("--undo-reescape", metavar="TU", help="undo --reescape for this TU")
    a = ap.parse_args()
    if a.reescape:
        return reescape(a.reescape, set(a.only.split(",")) if a.only else None, a.tag)
    if a.undo_reescape:
        return undo_reescape(a.undo_reescape)
    if a.unescape:
        return unescape(a.unescape, set(a.only.split(",")) if a.only else None, a.tag)
    if a.restore:
        return restore(a.restore)
    refs = Refs()
    if a.addr:
        v = int(a.addr, 16)
        for kind, site, txt in refs.scan([(v, v + 1, v)])[v]:
            f = refs.func_at(site)
            print("%-8s 0x%06X %-40s fn=%s" % (kind, site, txt, "0x%X" % f[0] if f else "-"))
        return
    ents = parse_arrays()
    if a.tu:
        ents = [e for e in ents if a.tu.replace("\\", "/") in e[0]]
    addrs, known = address_book({e[3] for e in ents})
    ranges = {}
    for e in ents:
        if e[3] in addrs:
            ad, size = addrs[e[3]]
            if size is None or e[4]:
                i = bisect.bisect_right(known, ad)
                size = min((known[i] - ad) if i < len(known) else 0x2000, 0x2000)
                size = max(size, 1)
            ranges[ad] = max(ranges.get(ad, 0), size)
    # non-overlapping ranges
    rl = []
    for ad in sorted(ranges):
        hi = ad + ranges[ad]
        if rl and rl[-1][1] > ad:
            rl[-1] = (rl[-1][0], ad, rl[-1][2])
        rl.append((ad, hi, ad))
    hits = refs.scan(rl)
    # every address-taking reference into the data area, to find the nearest one below each global: a global
    # whose plain direct accesses sit a little above an address the game does take is usually a field of an
    # escaping object (0x44D158 g_numGoalsDone is profile 0x44CB20 + 0x638; esc305: unescaping it lost 2 MATCHes)
    allh = refs.scan([(0x36B7C0, 0x780000, 0)])[0]
    taken = []
    for kind, site, txt in allh:
        if kind in ("imm", "lea", "data", "code?"):
            for tok in re.findall(r"0x[0-9a-f]+", txt):
                v = int(tok, 16)
                if 0x36B7C0 <= v < 0x780000:
                    taken.append(v)
    taken = sorted(set(taken))
    taken_sites = [site for kind, site, txt in allh if kind in ("imm", "lea")]
    encl = enclosing_objects(refs, taken_sites)

    def enclosing(ad, size):
        """'name@0xBASE(how) taken 0xT' for the first evidence-sized object strictly enclosing [ad, ad+size)
        that has an address inside it taken (outside the global's own range), else ''"""
        best = None
        for lo, hi, n, how in encl:
            if lo > ad:
                break
            if not (lo <= ad < hi) or (lo == ad and hi <= ad + size):
                continue
            i = bisect.bisect_left(taken, lo)
            tk = None
            while i < len(taken) and taken[i] < hi:
                if not (ad <= taken[i] < ad + size):
                    tk = taken[i]
                    break
                i += 1
            if tk is None:
                continue
            cand = (hi - lo, n, lo, how, tk)
            if best is None or cand[0] < best[0]:
                best = cand
        if not best:
            return ""
        return "%s@0x%06X+0x%X(%s) taken 0x%06X" % (best[1], best[2], ad - best[2], best[3], best[4])

    def near(ad):
        """'0xBASE+0xD' for the nearest address the game takes at or below ad (within NEAR), else ''"""
        i = bisect.bisect_right(taken, ad) - 1
        if i >= 0 and ad - taken[i] <= NEAR:
            return "0x%06X+0x%X" % (taken[i], ad - taken[i])
        return ""
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    rows = []
    for drv, arr, ent, name, member, escd in ents:
        tu = tu_of(drv)
        if name not in addrs:
            rows.append([drv, tu or "(header)", arr, ent, name, "", "", int(member), "UNKNOWN-ADDR", 0, 0, 0, 0, "", "",
                         "", "", escd])
            continue
        ad = addrs[name][0]
        size = dict((r[0], r[1] - r[0]) for r in rl)[ad]
        h = hits.get(ad, [])
        nd = sum(1 for k in h if k[0].startswith(("direct", "indexed")))
        nst = sum(1 for k in h if k[0].endswith("-st"))
        na = [k for k in h if k[0] in ("imm", "lea", "code?")]
        ndata = sum(1 for k in h if k[0] == "data")
        cls = "ADDR-TAKEN" if (na or ndata) else (("DIRECT-RW" if nst else "DIRECT-RO") if nd else "NO-REFS")
        enc = enclosing(ad, size)
        if enc and cls in ("DIRECT-RW", "DIRECT-RO"):
            cls = "FIELD-OF-ADDR-TAKEN"
        nm = []
        if tu and tu in prog:
            for vs, st in (prog[tu].get("results") or {}).items():
                if st == "MATCH":
                    continue
                f = refs.func_at(int(vs, 16))
                if f and any(f[0] <= k[1] < f[0] + f[1] for k in h):
                    nm.append(vs)
        sites = ";".join("%s@0x%X" % (k[0], k[1]) for k in (na + [k for k in h if k[0] == "data"])[:6])
        rows.append([drv, tu or "(header)", arr, ent, name, "0x%06X" % ad, "0x%X" % size, int(member), cls, nd,
                     nst, len(na), ndata, sites, ",".join(sorted(nm)), near(ad), enc, escd])
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    hdr = ["driver", "tu", "array", "entry", "global", "addr", "size", "member", "class", "n_direct", "n_store",
           "n_addr", "n_data", "addr_sites", "nonmatching", "near_taken", "enclosing", "escaped"]
    with open(a.out, "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(hdr)
        w.writerows(rows)
    counts = {}
    for r in rows:
        counts[r[8]] = counts.get(r[8], 0) + 1
    for r in rows:
        if (a.cls and r[8] != a.cls) or (a.nm and not r[14]):
            continue
        if a.cls or a.nm:
            print("\t".join(str(x) for x in r))
    print("entries %d  %s  -> %s" % (len(rows), "  ".join("%s %d" % kv for kv in sorted(counts.items())), a.out))
    dn = [r for r in rows if r[8] == "DIRECT-RW" and not r[7] and r[17]]
    ne = [r for r in rows if not r[17]]
    print("not-escaped notes %d: %s" % (len(ne), "  ".join("%s %d" % (c, sum(1 for r in ne if r[8] == c))
                                                           for c in sorted({r[8] for r in ne}))))
    print("DIRECT-RW plain globals %d, of them with NONMATCHING users %d (in %d TUs)" % (
        len(dn), sum(1 for r in dn if r[14]), len({r[1] for r in dn if r[14]})))


if __name__ == "__main__":
    main()

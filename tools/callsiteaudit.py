"""Find NONMATCHING functions at risk of single-call-site specialisation (docs/research/ltcg-matching.md,
"callsiteaudit.py (single-call-site specialisation)").

Under /GL + /LTCG a function with exactly one call site in the whole program is specialised to that site (esc156: the
arguments do not matter, the number of call instructions does; with one site c2 shrink-wraps the callee-saved
ESI/EDI/EBX/EBP pushes to after the first conditional branch, while the game pushes them at entry). If the game calls a
function from several sites but our harness build (the TU's src file + its harness/<tu>.drv.cpp and
harness/<tu>.*.cpp) calls it from only one, the callee can never match until the driver calls it from two or more
noinline helpers with different bodies (esc154: 0xCB470 Setup, the game has 3-4 sites, the driver had 1; score 28 ->
MATCH).

For every `// FUNCTION: 0x<va>` in src/ that is not a MATCH in build/progress.json (annotated NONMATCHING, or
'differs'):
  game sites   direct calls to the VA in the original (build/map/calls.csv, same set as xbedis.py --callers),
               plus whether the sites pass different constants (`game_args`): the callee's stack-argument byte count N
               (its `ret N`, else the `add esp, N` after a call) gives the number of pushes counted back from each
               call (push-immediates, None for non-immediates), plus the `mov reg, imm` / `xor reg, reg` that set up
               registers in that window (closest write wins). 'diff' = some argument differs between two sites,
               'same' = identical setup, 'none' = no immediates seen.
  our sites    E8/E9 targets to the function in the last built harness DLL (build/harness/src__<tu>/case.dll,
               symbol from case.map: the post-inlining truth, which is what LTCG's single-site test sees). If
               the DLL or the symbol is missing/ambiguous, a text count of call expressions in the TU's files is
               used instead (column `via` = txt; over-counts same-named methods of other classes).
  pushlate     YES when the game's function pushes every callee-saved register it uses (the ones it pops) before its
               first conditional jump, and ours (function in the same DLL) pushes at least one such register after
               the first conditional jump (a push of a register that was not written since entry; argument pushes of
               a live ESI are skipped), i.e. it saves fewer registers before it than it restores. A plain difference
               in register count with nothing late does not count. `pushinfo` shows
               game / ours as `before[+late]`. '-' when our function cannot be located in the DLL.
  alignfix     esc160's alignment rule (ltcg-matching.md "esc160", "callsiteaudit.py"): for a pushlate=YES function
               whose own entry pushes are fewer than the game's, alignscan(va).mode is ALIGNED (not realign16/MIS/-)
               and some game caller aligns for it (an `alignscan --callers` row: A at the call and a realign8 /
               realign16 / ebp8 frame, a push-ecx pad, or itself mode ALIGNED; or a code function that takes its
               address and is aligned), name the missing half in OUR harness DLL (alignscan's esp simulation run over
               the DLL's code): `caller` = no direct caller of the target (or taker of its address) in the DLL has an
               aligned frame/pad/provider (ALIGN_PROVIDER, ALIGN_TAKE) with an A call to it; `callee` = none of the
               target's callees in the DLL is W (an aligned frame, or ALIGN_NEED / CONV_ALIGN_NEED / double / CVec2 in
               its definition) and the target has no own *_NEED marker; `alignnote` names the game callees to mark
               (those with padding callers) or says CONV_ALIGN_NEED in the body; `both` when both are missing.
               alignscan is imported, not run per function (~10 s tree-wide).
  alignpad     esc187's alignment-pad shape (`--padshape`, build/reports/callsiteaudit_padshape.tsv): for every
               NONMATCHING function with a built DLL, the game's frame (`sub esp,N` before the first call/jump,
               plus a leading `push ecx` pad; after the `and` in realigned frames) is exactly 4 bigger than ours,
               >= 75% of the `[esp+k]` displacements (of the longer list) are ours + 4 and more than match
               unshifted, and
               alignscan(va).mode is ALIGNED: the extra slot is the alignment pad, not a missing local. Value =
               the missing half named as --alignfix does (caller / callee / both; `present` = both halves exist
               yet the pad differs); `padnote` names the callee stand-in to give ALIGN_NEED() (game callees
               with padding callers) and says to call the target from an ALIGN_PROVIDER() helper.
Rows are reported where game sites >= 2 and our sites <= 1 (0 = inlined into its caller, or only the
HarnessEntry call). Output: build/reports/callsiteaudit.tsv, sorted by NONMATCHING score (build/reports/
scores.tsv, lowest = nearest miss first; unscored last). The pushlate-any list (every NONMATCHING function with
pushlate=YES whatever the site counts: the same shape can have other causes) goes to
build/reports/callsiteaudit_pushlate_any.tsv.

usage:
  python tools/callsiteaudit.py                    # tree-wide
  python tools/callsiteaudit.py --pushlate         # only at-risk rows that are also pushlate (the lever's signature)
  python tools/callsiteaudit.py --pushlate-any     # every NONMATCHING function that pushes late (any site counts)
  python tools/callsiteaudit.py --alignfix         # esc160 alignment fix candidates: column alignfix + alignnote
                                                   # (build/reports/callsiteaudit_alignfix.tsv); with --va also shows
                                                   # the game/ours analysis for a function that already MATCHes
  python tools/callsiteaudit.py --padshape         # esc187 alignment-pad candidates: column alignpad + padnote
                                                   # (build/reports/callsiteaudit_padshape.tsv); --va shows a MATCH too
  python tools/callsiteaudit.py --tu frontend/widgets/C_vt_003AB5B0   # one TU (substring of the src path)
  python tools/callsiteaudit.py --text             # force text counting (no DLLs; no pushlate)
  python tools/callsiteaudit.py --override harness/x/y.drv.cpp=C:/path/old.cpp   # count against other file contents
  python tools/callsiteaudit.py --dll-dir build/agent_x/out   # take case.dll/case.map from this dir (one --tu only)
  python tools/callsiteaudit.py --va 0xcb470 --tu widgets/C_vt_003AB5B0 --all   # force-check a MATCHing function
  python tools/callsiteaudit.py --all              # also list functions that are not at risk
"""
import argparse, collections, csv, glob, json, os, re, struct, sys
from bisect import bisect_right

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import standinaudit as sa   # strip_comments, DEF_RE, load_xbe/read (no side effects on import)

ROOT = sa.ROOT
OUT = os.path.join(ROOT, 'build', 'reports', 'callsiteaudit.tsv')
OUT_ANY = os.path.join(ROOT, 'build', 'reports', 'callsiteaudit_pushlate_any.tsv')
OUT_ALIGN = os.path.join(ROOT, 'build', 'reports', 'callsiteaudit_alignfix.tsv')
OUT_PAD = os.path.join(ROOT, 'build', 'reports', 'callsiteaudit_padshape.tsv')
ANN = re.compile(r'// FUNCTION: 0x([0-9A-Fa-f]+)[ \t]*([^\n]*)')
CALLEE_SAVED = ('esi', 'edi', 'ebx', 'ebp')
SUBREG = {'si': 'esi', 'di': 'edi', 'bx': 'ebx', 'bp': 'ebp', 'bl': 'ebx', 'bh': 'ebx'}
FUNC_MAX = 0x1000


def new_cs():
    import capstone
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    return cs


def disasm_func(cs, code, addr):
    """Instructions of the function starting at `addr`: linear, stops at the first int3 (MSVC pads functions
    with it) or at undecodable bytes; follows nothing."""
    out = []
    for i in cs.disasm(code[:FUNC_MAX], addr):
        if i.mnemonic == 'int3':
            break
        out.append(i)
    return out


def push_profile(cs, ins):
    """(before, late, regs): callee-saved register pushes before the first conditional jump, pushes of a
    callee-saved register after it that are prologue saves (register popped later, not written since entry),
    and the set of callee-saved registers popped by the function. None when there is no conditional jump."""
    popped = {i.op_str for i in ins if i.mnemonic == 'pop' and i.op_str in CALLEE_SAVED}
    written = set()
    before, late, seen_jcc = 0, 0, False
    for i in ins:
        if not seen_jcc and i.mnemonic.startswith('j') and i.mnemonic != 'jmp':
            seen_jcc = True
        if i.mnemonic == 'push' and i.op_str in popped and i.op_str not in written:
            if seen_jcc:
                late += 1
            else:
                before += 1
        try:
            _, wr = i.regs_access()
        except Exception:
            wr = []
        for r in wr:
            n = i.reg_name(r)
            n = SUBREG.get(n, n)
            if n in CALLEE_SAVED and i.mnemonic != 'push':
                written.add(n)
    return (before, late, popped) if seen_jcc else None


def pushlate(game_prof, our_prof):
    """'YES' / '' / '-' (ours unavailable)."""
    if our_prof is None:
        return '-'
    gb, gl, gp = game_prof
    ob, ol, op = our_prof
    if not gp or gl != 0 or gb != len(gp):
        return ''
    # ours does not save every register it restores before the first conditional jump (a plain difference in
    # register count, e.g. 4 / 3 with nothing late, is not the shrink-wrap signature)
    return 'YES' if (ol > 0 or ob < len(op)) else ''


def info(prof):
    return '-' if prof is None else '%d%s' % (prof[0], '+%dlate' % prof[1] if prof[1] else '')


# ------------------------------------------------------------------------------------------ source side
def tu_files(tu):
    """src file + driver + other stand-ins, as progress.py / scoreall.py build them."""
    base = os.path.join(ROOT, 'harness', os.path.splitext(tu)[0])
    fs = [os.path.join(ROOT, 'src', tu)] + sorted(glob.glob(base + '.*.cpp'))
    return [f for f in fs if os.path.exists(f)]


def annotated(tu):
    """[(va, decorated_or_'', name, nonmatching)] for the FUNCTION annotations of src/<tu>."""
    p = os.path.join(ROOT, 'src', tu)
    raw = open(p, encoding='utf-8', errors='replace').read()
    s = sa.strip_comments(raw)
    out = []
    for m in ANN.finditer(raw):
        d = re.match(r'\?\S+', m.group(2).strip())
        dm = d.group(0) if d else ''
        # A HEADER_INLINE(decl) marker right after the annotation names a header body: bind to the name in its
        # declaration, not to the next definition in the file (w51k/w52e: 0x1595A0, 0x31330, 0x104840 misbound).
        hi = re.match(r'(?:\s*//[^\n]*\n)*\s*HEADER_INLINE\(([^\n]*)\)\s*\n', raw[m.end():])
        if hi:
            nm = re.search(r'([\w:~]+)\s*\([^()]*(?:\([^()]*\)[^()]*)*\)\s*(?:const\s*)?$', hi.group(1).strip())
            name = nm.group(1) if nm else ''
        else:
            dm_ = sa.DEF_RE.search(s, m.end())
            name = dm_.group(1) if dm_ else ''
        out.append((int(m.group(1), 16), dm, name, 'NONMATCHING' in m.group(2)))
    return out


def text_count(files_text, name):
    """Call expressions `last(` in the TU's files, minus the definitions of `name`."""
    last = name.split('::')[-1]
    n = 0
    pat = re.compile(r'(?<![\w~])' + re.escape(last) + r'\s*\(')
    for raw in files_text:
        s = sa.strip_comments(raw)
        calls = len(pat.findall(s))
        defs = 0
        for m in sa.DEF_RE.finditer(s):
            if m.group(1) == name or m.group(1).split('::')[-1] == last:
                defs += 1
        # declarations `ret Name(args);` at statement start with a type before the name
        decls = len(re.findall(r'(?m)^[ \t]*(?:static\s+|extern\s+|inline\s+|virtual\s+)*[\w:<>*&]+[ \t*&]+(?:\w+::)*'
                               + re.escape(last) + r'\s*\([^;{}()]*\)\s*(?:const)?\s*;', s))
        n += max(0, calls - defs - decls)
    return n


# ------------------------------------------------------------------------------------------ DLL side
def pe_text(dll):
    d = open(dll, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    sh = pe + 24 + opt
    for i in range(nsec):
        name = d[sh + i * 40:sh + i * 40 + 8].rstrip(b'\0')
        vsz, va, rsz, raw = struct.unpack_from('<4I', d, sh + i * 40 + 8)
        if name == b'.text':
            return base + va, d[raw:raw + rsz]
    return 0, b''


def map_symbols(mapf):
    syms = {}
    for line in open(mapf, errors='replace'):
        m = re.match(r'\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s', line)
        if m:
            syms[m.group(1)] = int(m.group(2), 16)
    return syms


class Dll:
    def __init__(self, tu, dll_dir=None):
        d = dll_dir or os.path.join(ROOT, 'build', 'harness', 'src__' + os.path.splitext(tu)[0].replace('/', '__'))
        self.ok = False
        self.stale = False
        dll, mapf = os.path.join(d, 'case.dll'), os.path.join(d, 'case.map')
        if not (os.path.exists(dll) and os.path.exists(mapf)):
            return
        self.tva, self.text = pe_text(dll)
        text = self.text
        self.syms = map_symbols(mapf)
        self.targets = collections.Counter()
        self.sites = []                  # (site address, target) of every E8/E9 (alignfix: who calls a function)
        for m in re.finditer(rb'[\xe8\xe9]', text):
            i = m.start()
            if i + 5 > len(text):
                continue
            tgt = self.tva + i + 5 + struct.unpack_from('<i', text, i + 1)[0]
            self.targets[tgt] += 1
            self.sites.append((self.tva + i, tgt))
        self.starts = sorted({v for v in self.syms.values() if self.tva <= v < self.tva + len(text)})
        self.rev = {}
        for k, v in self.syms.items():
            self.rev.setdefault(v, k)
        t = os.path.getmtime(dll)
        self.stale = any(os.path.getmtime(f) > t for f in tu_files(tu))
        self.ok = True

    def count(self, deco, name):
        """(sites, symbol) or (None, reason)."""
        if deco and deco in self.syms:
            return self.targets[self.syms[deco]], deco
        parts = name.split('::')
        if len(parts) == 1:
            pfx = ['?%s@@' % name, '_%s' % name, name]
        else:
            last, owner = parts[-1], parts[:-1]
            if last == owner[-1]:
                last = '?0'
            elif last == '~' + owner[-1]:
                last = '?1'
            pfx = ['?%s@%s@@' % (last, '@'.join(reversed(owner))), '??%s@%s@@' % (last[2:], '@'.join(reversed(owner)))
                   if last.startswith('?') else '?%s@%s@@' % (last, '@'.join(reversed(owner)))]
        cand = {k for k in self.syms if any(k == p or k.startswith(p) for p in pfx[:2])}
        if len(cand) == 1:
            return self.targets[self.syms[next(iter(cand))]], next(iter(cand))
        return None, 'ambiguous' if cand else 'nosym'

    def func_ins(self, cs, sym):
        """Instructions of symbol `sym` (a jmp thunk at its start is followed once)."""
        va = self.syms[sym]
        for _ in range(2):
            o = va - self.tva
            if not 0 <= o < len(self.text):
                return []
            ins = disasm_func(cs, self.text[o:o + FUNC_MAX], va)
            if len(ins) == 1 and ins[0].mnemonic == 'jmp' and ins[0].op_str.startswith('0x'):
                va = int(ins[0].op_str, 16)
                continue
            return ins
        return []


# ------------------------------------------------------------------------------------------ game side
class Game:
    def __init__(self, cs):
        self.cs = cs
        self.d, self.secs = sa.load_xbe()
        self.sites = collections.defaultdict(list)
        self._ins = {}
        self._ab = {}
        with open(repo_paths.build_map('calls.csv'), newline='') as f:
            for r in csv.DictReader(f):
                self.sites[int(r['callee_va'], 16)].append((int(r['site_va'], 16), int(r['caller_va'], 16)))

    def func_ins(self, va):
        if va not in self._ins:
            self._ins[va] = disasm_func(self.cs, sa.read(self.d, self.secs, va, FUNC_MAX), va)
        return self._ins[va]

    def argbytes(self, va):
        """Stack-argument bytes of the callee: its `ret N`, else the `add esp, N` after a call site."""
        if va in self._ab:
            return self._ab[va]
        n = 0
        for i in self.func_ins(va):
            if i.mnemonic == 'ret' and i.op_str:
                n = max(n, int(i.op_str, 0))
        if not n:
            for s, c in self.sites.get(va, ())[:8]:
                nxt = list(self.cs.disasm(sa.read(self.d, self.secs, s + 5, 12), s + 5))[:1]
                if nxt and nxt[0].mnemonic == 'add' and nxt[0].op_str.startswith('esp, '):
                    n = max(n, int(nxt[0].op_str[5:], 0))
        self._ab[va] = n
        return n

    def args(self, site, npush):
        """Argument setup immediately before the call at `site`: ('push', imm|None) for the last `npush` pushes
        and ('reg', r, imm) for `mov reg, imm` / `xor r, r` in that window (closest write wins)."""
        code = sa.read(self.d, self.secs, site - 96, 96)
        if len(code) < 96:
            return []
        best = None
        for start in range(0, 40):
            ins = list(self.cs.disasm(code[start:], site - 96 + start))
            if ins and ins[-1].address + ins[-1].size == site:
                # the window may start in the previous function's padding: keep what follows the last int3
                bad = [n for n, i in enumerate(ins) if i.mnemonic == 'int3' or i.id == 0]
                best = ins[bad[-1] + 1:] if bad else ins
                break
        if not best:
            return []
        toks, pushes, extra = [], 0, 0
        seen = set()
        for i in reversed(best):
            if i.mnemonic in ('call', 'ret', 'jmp', 'retn') or i.mnemonic.startswith('j'):
                break
            if pushes >= npush:
                # window closed for pushes; a few more instructions for register set-up hoisted above them
                if extra >= (4 if npush else 6):
                    break
                extra += 1
            ops = i.op_str
            if i.mnemonic == 'push' and pushes < npush:
                m = re.fullmatch(r'(0x[0-9a-f]+|\d+)', ops)
                toks.append(('push', int(m.group(1), 0) if m else None))
                pushes += 1
                continue
            try:
                _, wr = i.regs_access()
            except Exception:
                wr = []
            wnames = {i.reg_name(r) for r in wr} - {'esp', 'eflags'}
            imm = None
            if i.mnemonic == 'mov':
                m = re.fullmatch(r'(e[a-d]x|e[sd]i|ebp), (0x[0-9a-f]+|\d+)', ops)
                if m:
                    imm = (m.group(1), int(m.group(2), 0))
            elif i.mnemonic == 'xor':
                m = re.fullmatch(r'(e\w\w), (e\w\w)', ops)
                if m and m.group(1) == m.group(2):
                    imm = (m.group(1), 0)
            if imm and imm[0] not in seen:
                toks.append(('reg', imm[0], imm[1]))
            seen |= wnames
        toks.reverse()
        return toks

    def verdict(self, va):
        npush = self.argbytes(va) // 4
        sigs = [self.args(s, npush) for s, c in self.sites[va]]
        pushes = [tuple(t[1] for t in s if t[0] == 'push') for s in sigs]
        regs = [tuple(sorted((t[1], t[2]) for t in s if t[0] == 'reg')) for s in sigs]
        if not any(any(v is not None for v in p) for p in pushes) and not any(regs):
            return 'none'
        return 'same' if len(set(pushes)) == 1 and len(set(regs)) == 1 else 'diff'


# ------------------------------------------------------------------------------------------ padshape
def frame_info(ins):
    """(local bytes, realigned): `sub esp, N` and a leading dead-looking `push ecx` before the first call / jump /
    ret (the prologue's frame; callee-saved pushes and argument pushes are not counted)."""
    size, realign = 0, False
    for n, i in enumerate(ins):
        m = i.mnemonic
        if m in ('call', 'ret', 'retn') or (m.startswith('j')):
            break
        if m == 'and' and i.op_str.startswith('esp, '):
            realign = True
        elif m == 'sub' and i.op_str.startswith('esp, '):
            try:
                size += int(i.op_str[5:], 0)
            except ValueError:
                pass
        elif m == 'push' and i.op_str == 'ecx' and n < 4 and n + 1 < len(ins) and ins[n + 1].mnemonic != 'call':
            size += 4
    return size, realign


def esp_disps(ins):
    """Sorted displacements of every `[esp + k]` operand (no index register) in the function."""
    import capstone
    out = []
    for i in ins:
        for o in i.operands:
            if o.type == capstone.x86.X86_OP_MEM and o.mem.base == capstone.x86.X86_REG_ESP and o.mem.index == 0:
                out.append(o.mem.disp)
    return sorted(out)


def shifted_hits(game, ours, k):
    """How many of the game's displacements d have d - k in ours (multiset matching)."""
    c = collections.Counter(ours)
    n = 0
    for d in game:
        if c[d - k] > 0:
            c[d - k] -= 1
            n += 1
    return n


def padshape(gins, oins):
    """(flag, text). The game's frame is ours + 4 (mod 16 when `and esp` realigns) and its [esp+k] displacements are
    consistently 4 higher than ours: the alignment pad, not a missing local (esc187, 0x86D90)."""
    if not gins or not oins:
        return False, ''
    gf, gr = frame_info(gins)
    of, orr = frame_info(oins)
    delta = gf - of
    # (a realigned `and esp,-16` frame is measured the same way: its `sub esp, N` after the `and`; delta 4 mod 16
    # was tried and only matched unrelated big frames such as 168/20)
    if delta != 4:
        return False, '%d/%d' % (gf, of)
    gd, od = esp_disps(gins), esp_disps(oins)
    if len(gd) < 2 or len(od) < 2:       # 0x86D90 has only two [esp+k] operands (+0x17/+0x18 vs +0x13/+0x14)
        return False, '%d/%d (few [esp+k])' % (gf, of)
    sh, un = shifted_hits(gd, od, 4), shifted_hits(gd, od, 0)
    ok = sh >= 0.75 * max(len(gd), len(od)) and sh > un
    return ok, '%d/%d disp+4 %d of %d/%d unshifted %d' % (gf, of, sh, len(gd), len(od), un)


# ------------------------------------------------------------------------------------------ alignfix
DLL_MIN = 0x10000000                       # MSVC DLL preferred base; XBE addresses are < 0x400000
W_KINDS = ('ebp8', 'realign8', 'realign16')
W_TEXT = re.compile(r'ALIGN_NEED|_NEED\b|W4A_NEEDS_ALIGNED|ALIGN_PROVIDER|ALIGN_TAKE|\bdouble\b|\bCVec2\b')
OWN_NEED = re.compile(r'ALIGN_NEED|_NEED\b|W4A_NEEDS_ALIGNED')


def sym_names(sym):
    """Candidate source names (`Owner::f`, `f`) for an MSVC-decorated or C symbol."""
    s = sym.replace('??', '?', 1) if sym.startswith('??') else sym
    m = re.match(r'\?([\w$]+)@((?:[\w$]+@)*)@', s)
    if not m:
        n = sym.lstrip('_@').split('@')[0]
        return [n]
    f, owners = m.group(1), [o for o in m.group(2).split('@') if o]
    if sym.startswith('??') and owners:
        f = owners[0] if f == '0' else '~' + owners[0] if f == '1' else f
    out = ['::'.join(list(reversed(owners)) + [f])] if owners else []
    return out + [f]


class AlignFix:
    """esc160's alignment rule (docs/research/ltcg-matching.md "esc160"): a late callee-saved push where the game's
    function is stack-aligned needs two halves in the harness, a NEED callee and an aligned caller. The game side
    comes from alignscan (callers' frames), ours from alignscan's simulation run over the harness DLL's code."""

    def __init__(self, cs):
        import alignscan
        self.al = alignscan
        self.cs = cs
        self.cidx = alignscan.callers_index_cached()
        self._orig = alignscan.insns
        self.dll = None
        self._dins = {}
        self._an = {}
        self._defs = {}
        self.over = {}                   # rel path -> replacement file (--override), used for the source-side checks
        alignscan.insns = self._insns
        self.names = {}
        p = os.path.join(ROOT, 'config', 'symbols.csv')
        if os.path.exists(p):
            for r in csv.DictReader(open(p, newline='', encoding='utf-8', errors='replace')):
                try:
                    self.names[int(r['address'], 16)] = r['name']
                except (ValueError, KeyError):
                    pass

    # alignscan reads instructions through insns(va); DLL addresses are served from the built DLL
    def _insns(self, va):
        if va < DLL_MIN:
            return self._orig(va)
        d = self.dll
        if d is None:
            return []
        if va not in self._dins:
            o = va - d.tva
            ins = []
            if 0 <= o < len(d.text):
                for i in self.cs.disasm(d.text[o:o + 0x2000], va):
                    if i.mnemonic == 'int3':
                        break
                    ins.append(i)
            if len(ins) == 1 and ins[0].mnemonic == 'jmp' and ins[0].op_str.startswith('0x'):
                ins = self._insns(int(ins[0].op_str, 16))
            self._dins[va] = ins
        return self._dins[va]

    def activate(self, dll):
        if self.dll is not dll:
            self.dll = dll
            self._dins = {}
            for k in [k for k in self.al._ret_cache if k >= DLL_MIN]:
                del self.al._ret_cache[k]

    def an(self, f):
        """alignscan.analyse of a game function (cached)."""
        if f not in self._an:
            self._an[f] = self.al.analyse(f, self.cidx)
        return self._an[f]

    def addr_taken(self):
        """function va -> {code functions that take its address} (build/map/datarefs.csv, DATA refs into .text)."""
        if not hasattr(self, '_taken'):
            self._taken = collections.defaultdict(set)
            with open(repo_paths.build_map('datarefs.csv'), newline='') as f:
                for r in csv.DictReader(f):
                    if r['target_section'] == '.text' and r['ref_type'] == 'DATA' and r['func_va'] != r['target_va']:
                        self._taken[int(r['target_va'], 16)].add(int(r['func_va'], 16))
        return self._taken

    def game_side(self, va):
        """(info, reason): info = {'aligners': [...], 'cands': [callee va, ...]}, or (None, why not applicable)."""
        r = self.an(va)
        if r is None:
            return None, 'no code'
        if r['mode'] != 'ALIGNED':
            return None, 'game mode=%s' % r['mode']
        if r['kind'] == 'realign16':
            return None, 'game realign16'
        aligners = []
        for c in sorted({c for c, _ in self.cidx.get(va, [])}):
            rc = self.an(c)
            if not rc:
                continue
            here = [x[2] for x in rc['calls'] if x[1] == va]
            # esc160 0x188CF0: the aligning caller 0x14D80 is a plain frame (mode ALIGNED, every call A), so a
            # caller counts when its call is A and it has an aligned frame, a pad, or is itself in ALIGNED mode
            if 'A' in here and (rc['kind'] in W_KINDS or rc['pad'] or rc['mode'] == 'ALIGNED'):
                aligners.append('%#x(%s%s)' % (c, rc['kind'], '+pad' if rc['pad'] else ''))
        # address taken in code (ALIGN_TAKE, R7c): 0xFAC70 has no direct callers; C_vt_003AB4D0 takes it in aligned code
        for f in sorted(self.addr_taken().get(va, ())):
            rc = self.an(f)
            if rc and (rc['kind'] in W_KINDS or rc['pad'] or rc['mode'] == 'ALIGNED'):
                aligners.append('%#x(%s%s, takes address)' % (f, rc['kind'], '+pad' if rc['pad'] else ''))
        if not aligners:
            return None, 'no game caller aligns for it'
        cands = []
        for t in sorted({t for _, t, c in r['calls'] if t and c == 'A'}):
            for c in sorted({c for c, _ in self.cidx.get(t, [])})[:40]:
                rc = self.an(c)
                if rc and rc['pad'] and 'A' in [x[2] for x in rc['calls'] if x[1] == t]:
                    cands.append(t)
                    break
        strong = any('+pad' in x or 'realign' in x or 'ebp8' in x for x in aligners)
        return {'aligners': aligners, 'cands': cands, 'strong': strong}, ''

    def defs(self, tu):
        """name -> concatenated body text over the TU's src file, drivers and the harness files they include."""
        if tu not in self._defs:
            import standinaudit
            src = os.path.join(ROOT, 'src', tu)
            cases = standinaudit.tu_case_files(src)
            d = collections.defaultdict(str)
            for p in [src] + standinaudit.harness_closure(cases):
                rel = os.path.relpath(p, ROOT).replace('\\', '/')
                try:
                    for e in sa.iter_defs(self.over.get(rel, p)):     # --override: validate an old driver
                        d[e['name']] += e['body']
                        d[e['name'].split('::')[-1]] += e['body']
                except OSError:
                    pass
            self._defs[tu] = d
        return self._defs[tu]

    def dll_args(self, dll, f):
        """alignscan's `callers_index` entry for DLL function f: its stack-argument bytes (`ret N`, else the
        `add esp, N` after a direct call to it), so the frame base is right for cdecl helpers that take arguments."""
        if self.al.ret_pop(f):
            return {}
        for s, t in dll.sites:
            if t == f:
                o = s + 5 - dll.tva
                nxt = list(self.cs.disasm(dll.text[o:o + 8], s + 5))[:1]
                if nxt and nxt[0].mnemonic == 'add' and nxt[0].op_str.startswith('esp, '):
                    return {f: [(0, int(nxt[0].op_str[5:], 0))]}
                break
        return {}

    def ours_side(self, dll, sym, name, tu):
        """(caller_ok, callee_ok, detail) for the function `sym` of the built harness DLL."""
        self.activate(dll)
        addr = dll.syms[sym]
        real = addr
        ins = self._insns(addr)
        if ins:
            real = ins[0].address
        targets = {addr, real}
        sites = [s for s, t in dll.sites if t in targets]
        callers, caller_ok = [], False
        for s in sites:
            i = bisect_right(dll.starts, s) - 1
            f = dll.starts[i] if i >= 0 else None
            if f is None:
                continue
            rc = self.al.analyse(f, self.dll_args(dll, f))
            if not rc:
                continue
            here = [x[2] for x in rc['calls'] if x[1] in targets]
            leaf = any('AlignNeedLeaf' in dll.rev.get(x[1], '') for x in rc['calls'])
            ok = 'A' in here and (rc['kind'] in W_KINDS or rc['pad'] or leaf)
            caller_ok |= ok
            callers.append('%s(%s%s%s)%s' % (dll.rev.get(f, '%#x' % f)[:40], rc['kind'], '+pad' if rc['pad'] else '',
                                             '+prov' if leaf else '', ':' + ','.join(here) if here else ''))
        # address taken in our code (ALIGN_TAKE): an absolute-address immediate; the taker must be an aligned frame
        pat = struct.pack('<I', addr)
        taken = []
        for m in re.finditer(re.escape(pat), dll.text):
            i = bisect_right(dll.starts, dll.tva + m.start()) - 1
            f = dll.starts[i] if i >= 0 else None
            if f is None or f in taken:
                continue
            rc = self.al.analyse(f, self.dll_args(dll, f))
            if not rc:
                continue
            leaf = any('AlignNeedLeaf' in dll.rev.get(x[1], '') for x in rc['calls'])
            ok = rc['kind'] in W_KINDS or rc['pad'] or leaf
            caller_ok |= ok
            taken.append(f)
            callers.append('%s(%s%s%s, takes address)' % (dll.rev.get(f, '%#x' % f)[:40], rc['kind'],
                                                          '+pad' if rc['pad'] else '', '+prov' if leaf else ''))
        # callee half: a callee of the target that is W (an aligned frame in the DLL, or an ALIGN_NEED-style
        # marker / double / CVec2 in its definition), or the target's own body marks itself (CONV_ALIGN_NEED)
        defs = self.defs(tu)
        own = any(OWN_NEED.search(defs.get(n, '')) for n in [name] + sym_names(sym))
        wcallees = []
        rt = self.al.analyse(real, {})
        for t in sorted({t for _, t, c in (rt['calls'] if rt else []) if t and t >= DLL_MIN}):
            cs_ = dll.rev.get(t, '')
            st = self.al.simulate(t)
            # a realign16 callee realigns itself and does not make its caller NEED (esc163: 0x1AA100's
            # EntityMgr_ComputeBounds); realign16 still counts on the caller side
            w = bool(st and st['kind'] in W_KINDS and st['kind'] != 'realign16')
            if not w and cs_:
                # the qualified name first: the bare-name key merges every same-named method of the TU (0x86D90's
                # `Setup` callee 0xF0EA0 was read as W through C_vt_003AB580::Setup's CVec2)
                body = next((defs[n] for n in sym_names(cs_) if n in defs), '')
                w = bool(W_TEXT.search(body))
            if w:
                wcallees.append(cs_[:40] or '%#x' % t)
        callee_ok = own or bool(wcallees)
        detail = 'ours callers: %s; W callees: %s%s' % (', '.join(callers) or 'none (inlined/vtable/address-taken)',
                                                        ', '.join(wcallees) or 'none', '; own *_NEED marker' if own else '')
        return caller_ok, callee_ok, detail


# ------------------------------------------------------------------------------------------ main
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tu', help='only src TUs whose path contains this')
    ap.add_argument('--text', action='store_true', help='force text counting')
    ap.add_argument('--all', action='store_true', help='list every NONMATCHING function, not only the at-risk ones')
    ap.add_argument('--pushlate', action='store_true', help='report only at-risk rows that are also pushlate=YES')
    ap.add_argument('--pushlate-any', action='store_true', dest='pushlate_any',
                    help='report every NONMATCHING function with pushlate=YES, whatever the site counts')
    ap.add_argument('--alignfix', action='store_true',
                    help='list the NONMATCHING functions whose late push needs the esc160 alignment fix '
                         '(column alignfix = caller / callee / both: the missing half in our harness build)')
    ap.add_argument('--padshape', action='store_true',
                    help='list NONMATCHING functions whose frame is exactly 4 bytes bigger in the game with every '
                         '[esp+k] 4 higher and alignscan mode ALIGNED: the esc187 alignment pad (column alignpad)')
    ap.add_argument('--dll-dir', help='directory holding case.dll/case.map to use instead of the built one')
    ap.add_argument('--override', action='append', default=[], metavar='REL=FILE',
                    help='count against FILE instead of REL (implies --text), e.g. an old driver from git show')
    ap.add_argument('--va', action='append', default=[], type=lambda s: int(s, 16),
                    help='also check this function even if it MATCHes (validation)')
    ap.add_argument('--top', type=int, default=15, help='rows printed on stdout (default 15)')
    a = ap.parse_args()
    over = {k.replace('\\', '/'): v for k, v in (o.split('=', 1) for o in a.override)}
    force_text = a.text or (bool(over) and not a.dll_dir)

    prog = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    score = {}
    sp = os.path.join(ROOT, 'build', 'reports', 'scores.tsv')
    if os.path.exists(sp):
        for r in csv.DictReader(open(sp), delimiter='\t'):
            score[int(r['va'], 16)] = int(r['score'])
    cs = new_cs()
    game = Game(cs)
    rows, nfn, nchecked = [], 0, 0
    afx = None
    for k, ent in sorted(prog.items()):
        tu = k.replace('\\', '/')
        if a.tu and a.tu not in tu:
            continue
        res = {int(v, 16): st for v, st in ent.get('results', {}).items()}
        if not os.path.exists(os.path.join(ROOT, 'src', tu)):
            continue
        ann = [x for x in annotated(tu) if x[0] in a.va or
               (res.get(x[0]) != 'MATCH' and (x[3] or res.get(x[0]) is not None))]
        if not ann:
            continue
        dll = None if force_text else Dll(tu, a.dll_dir)
        ftext = None
        for va, deco, name, nm in ann:
            nchecked += 1
            gs = len(game.sites.get(va, ()))
            ours, via, sym = None, 'dll', None
            if dll and dll.ok:
                ours, sym = dll.count(deco, name)
                if ours is None:
                    via = 'txt(%s)' % sym
                    sym = None
                elif dll.stale:
                    via = 'dll-stale'
            else:
                via = 'txt'
            pl, pinfo = '-', '-'
            gprof = None
            if sym is not None:
                gprof = push_profile(cs, game.func_ins(va))
                oprof = push_profile(cs, dll.func_ins(cs, sym))
                if gprof is not None:
                    pl = pushlate(gprof, oprof)
                    pinfo = '%s / %s' % (info(gprof), info(oprof))
            if ours is None:
                if ftext is None:
                    ftext = []
                    listed = set()
                    for f in tu_files(tu):
                        r_ = os.path.relpath(f, ROOT).replace('\\', '/')
                        listed.add(r_)
                        ftext.append(open(over.get(r_, f), encoding='utf-8', errors='replace').read())
                    for r_, f in over.items():       # an override for a file the TU does not list yet
                        if r_ not in listed and r_.startswith('harness/' + os.path.splitext(tu)[0] + '.'):
                            ftext.append(open(f, encoding='utf-8', errors='replace').read())
                ours = text_count(ftext, name)
            risk = gs >= 2 and ours <= 1
            af, afnote = '', ''
            forced = va in a.va
            if sym is not None and gprof is not None and (pl == 'YES' or forced):
                if pl == 'YES' and oprof is not None and oprof[0] >= gprof[0]:
                    afnote = 'skip: our entry pushes (%d) already equal the game\'s (%d)' % (oprof[0], gprof[0])
                else:
                    if afx is None:
                        afx = AlignFix(cs)
                        afx.over = over
                    ginfo, why = afx.game_side(va)
                    if ginfo is None:
                        afnote = 'skip: ' + why
                    else:
                        cok, kok, det = afx.ours_side(dll, sym, name, tu)
                        miss = 'both' if not cok and not kok else 'caller' if not cok else 'callee' if not kok else ''
                        if pl == 'YES':
                            af = miss
                        mark = ''
                        if not kok:
                            mark = ('; mark callee stand-in: ' + ', '.join('%#x %s' % (c, afx.names.get(c, '?'))
                                    for c in ginfo['cands'])) if ginfo['cands'] else \
                                '; no game callee has padding callers: CONV_ALIGN_NEED() in the body'
                        afnote = '%s; game aligners: %s%s; %s%s' % (
                            miss or 'both halves present', ' '.join(ginfo['aligners'][:4]),
                            '' if ginfo['strong'] else ' [weak: plain ALIGNED callers only]', det, mark)
            ap_, apnote, pframe = '', '', ''
            if a.padshape and sym is not None:
                gi, oi = game.func_ins(va), dll.func_ins(cs, sym)
                hit, pframe = padshape(gi, oi)
                if hit:
                    if afx is None:
                        afx = AlignFix(cs)
                        afx.over = over
                    r_ = afx.an(va)
                    if r_ is None or r_['mode'] != 'ALIGNED':
                        hit, pframe = False, pframe + ' game mode=%s' % (r_['mode'] if r_ else 'none')
                    else:
                        ginfo, why = afx.game_side(va)
                        cok, kok, det = afx.ours_side(dll, sym, name, tu)
                        miss = 'both' if not cok and not kok else 'caller' if not cok else 'callee' if not kok else ''
                        ap_ = miss or 'present'
                        mark = ''
                        if ginfo is None:
                            mark = '; game side: ' + why
                        elif not kok:
                            mark = ('; mark callee stand-in ALIGN_NEED: ' + ', '.join(
                                '%#x %s' % (c, afx.names.get(c, '?')) for c in ginfo['cands'])) if ginfo['cands'] else \
                                '; no game callee has padding callers: CONV_ALIGN_NEED() in the body'
                        apnote = 'frame game/ours %s; %s%s%s' % (
                            pframe, ('game aligners: ' + ' '.join(ginfo['aligners'][:4])) if ginfo else 'no aligners',
                            ('; ' + det), mark)
                        if not cok:
                            apnote += '; call the target from an ALIGN_PROVIDER() helper'
            if risk or a.all or pl == 'YES' or af or ap_ or (forced and afnote):
                nfn += 1
                rows.append({'alignpad': ap_, 'padnote': apnote, 'padframe': pframe,
                             'alignfix': af, 'alignnote': afnote,'va': '%#x' % va, 'name': name, 'tu': tu, 'score': score.get(va, ''), 'game_sites': gs,
                             'our_sites': ours, 'via': via, 'game_args': game.verdict(va) if gs >= 2 else '-',
                             'at_risk': 'YES' if risk else '', 'pushlate': pl, 'pushinfo': pinfo,
                             'game_callers': ' '.join('%#x' % s for s, c in sorted(game.sites.get(va, ()))[:6])})
    rows.sort(key=lambda r: (r['score'] == '', r['score'] if r['score'] != '' else 0, int(r['va'], 16)))
    cols = ['va', 'name', 'tu', 'score', 'game_sites', 'our_sites', 'via', 'game_args', 'at_risk', 'pushlate',
            'pushinfo', 'alignfix', 'alignpad', 'game_callers', 'alignnote', 'padnote']
    os.makedirs(os.path.dirname(OUT), exist_ok=True)

    def dump(path, rs):
        with open(path, 'w', newline='') as f:
            w = csv.writer(f, delimiter='\t')
            w.writerow(cols)
            for r in rs:
                w.writerow([r[c] for c in cols])

    risk = [r for r in rows if r['at_risk']]
    plate = [r for r in risk if r['pushlate'] == 'YES']
    anyl = [r for r in rows if r['pushlate'] == 'YES']
    afl = [r for r in rows if r['alignfix']]
    dump(OUT, [r for r in rows if r['at_risk'] or a.all])
    dump(OUT_ANY, anyl)
    dump(OUT_ALIGN, [r for r in rows if r['alignfix'] or (r['alignnote'] and int(r['va'], 16) in a.va)])
    padl = [r for r in rows if r['alignpad']]
    if a.padshape:
        dump(OUT_PAD, padl)
    print('%d NONMATCHING functions checked; %d at risk (game >= 2 sites, ours <= 1); %d of those with differing '
          'constant args; %d at risk AND pushlate; %d pushlate-any (NONMATCHING, ours pushes late, any site counts); '
          '%d alignfix (caller %d, callee %d, both %d)'
          % (nchecked, len(risk), sum(1 for r in risk if r['game_args'] == 'diff'), len(plate), len(anyl), len(afl),
             sum(r['alignfix'] == 'caller' for r in afl), sum(r['alignfix'] == 'callee' for r in afl),
             sum(r['alignfix'] == 'both' for r in afl)))
    if a.padshape:
        print('%d padshape (game frame = ours + 4, [esp+k] shifted by 4, game alignscan mode ALIGNED): caller %d, '
              'callee %d, both %d, halves present %d' % (len(padl), sum(r['alignpad'] == 'caller' for r in padl),
                                                         sum(r['alignpad'] == 'callee' for r in padl),
                                                         sum(r['alignpad'] == 'both' for r in padl),
                                                         sum(r['alignpad'] == 'present' for r in padl)))
        shown = padl
        pcols = ['va', 'name', 'tu', 'score', 'padframe', 'alignpad', 'padnote']
    elif a.alignfix:
        shown = afl + [r for r in rows if not r['alignfix'] and r['alignnote'] and int(r['va'], 16) in a.va]
        pcols = cols[:11] + ['alignfix', 'alignnote']
    else:
        shown = anyl if a.pushlate_any else plate if a.pushlate else (rows if a.all else risk)
        pcols = cols[:11]
    print('\t'.join(pcols))
    for r in shown[:a.top]:
        print('\t'.join(str(r[c]) for c in pcols))
    print('full tables: %s, %s, %s' % (os.path.relpath(OUT, ROOT).replace('\\', '/'),
                                       os.path.relpath(OUT_ANY, ROOT).replace('\\', '/'),
                                       os.path.relpath(OUT_ALIGN, ROOT).replace('\\', '/')))


if __name__ == '__main__':
    main()

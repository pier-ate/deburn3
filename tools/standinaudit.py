"""Audit harness stand-ins and escape arrays for the two esc32 error classes (docs/research/ltcg-matching.md, esc32/esc35).

Both classes silently change register allocation in the function under test, because LTCG's mod/ref
analysis decides which globals stay in registers across a call:

  (1) ASM   a harness stand-in written in plain C for a game function that contains hand asm. Asm makes
            the real callee opaque (callers reload globals after the call); a transparent C stand-in lets
            LTCG cache them. Fix: expand the same asm helper in the stand-in (e.g. ClampF in ClampedDot
            0xFF0E0), or call into an opaque (.nogl / asm) helper.
  (2) ESC   a global listed in a driver's escape array (`void *volatile x[] = {&g, ...}`) that the original
            XBE never writes. Escaping makes every opaque call a possible writer, so ours reloads where the
            game keeps it in a register. Fix: drop it from the array (give it its initial value).

usage:
  python tools/standinaudit.py                    # both reports, flagged items only
  python tools/standinaudit.py --asm | --esc      # one report
  python tools/standinaudit.py --tu src/audio/trackaudio.cpp   # only harness files of that TU (harness/audio/trackaudio.*)
  python tools/standinaudit.py --all              # also list OK rows (written globals, asm-expanding stand-ins)
  python tools/standinaudit.py --global 0x3EC414  # access summary for one data VA (reads/writes/address-taken sites)
  python tools/standinaudit.py --rebuild          # recompute the XBE cache (build/standinaudit_cache.json)
  python tools/standinaudit.py --leaf [--tu S] [--top N] [--out F]   # (4) leaf/calls shape vs the game (esc184/esc172)

--leaf (esc184: a leaf game callee whose stand-in calls g_fp() makes LTCG assume any global may change, so the
caller parks a global in a stack slot instead of re-reading it; esc172/esc174: the reverse). Static, ~10 s, no
builds. For every stand-in with a known game VA (comment / decl / name, as --conv):
  game     leaf = no call and no tail jmp out of the function in the original bytes; calls = otherwise. Also
           game_writes: gwrite (store to an absolute address), ptrwrite (store through a register or rep
           stos/movs), nowrite (stack-only). Info only: a leaf that gwrites is still a leaf (MeasurePromptText
           0x5DFD0 gwrites and its asm-clobber stand-in matches better than any memory effect).
  stand-in opaque-call = a call through ANY function-pointer variable (`(*x)(..)`, g_fp/g_*Clob naming, or a name
           declared as a fn pointer / typedef'd fn-pointer variable in the harness closure: g_mpFp, g_rwHook ...)
           or a call into a *.nogl.cpp function; asm-clobber = `__asm` body, a `LEAF_CLOBBER()` (harness/common/
           leafclob.h) or a call of an asm helper, without a call; real-body = va has a src/ FUNCTION and the
           body is >= 8 statements; plain-calls = C body that calls other harness functions; plain = C, no call.
  status   LEAF-OPAQUE (game leaf with game_writes nowrite + opaque-call: the esc184 kind; fix = LEAF_CLOBBER()),
           LEAF-OPAQUE-WRITES (same, but the game leaf gwrites/ptrwrites: the stand-in must reproduce those stores or
           keep the opaque call; LEAF_CLOBBER() alone cost callers in esc186), CALLS-PLAIN (game calls + plain with no call at
           all: the esc172 kind), LIB (VA outside the LTCG regions: non-LTCG stubs follow RULES 8, never flagged),
           OK. A game function with calls and an asm-clobber / plain-calls stand-in is OK (not judged).
  callers  NONMATCHING targets of the harness's TU that call the stand-in's VA in the original (calls.csv, direct
           calls only), best_score = lowest blockscan.tsv score among them. Output
           build/reports/standinaudit_leaf.tsv; stdout sorted by callers, then best score. Heuristics: the
           flag says "check", not "wrong" (a shared stand-in header is listed once per defining file).

How it decides:
  * "contains asm" = a src/ FUNCTION body with `__asm` or a call to an asm helper (inline functions/macros in
    include/, src/, harness/ whose body has `__asm`, closed over inline/header callers), OR the original bytes
    show an asm signature: x87 transcendental ops (fsin/fcos/fpatan/...), MMX registers, `fld m; fabs; fstp m`
    on one slot, or `movss xmm0,[stack]; maxss/minss xmm0,[m]` (the ClampF shape - VC7.1 never emits
    maxss/minss from C). Byte signatures are heuristics: check the disassembly before acting.
  * A stand-in is a function definition in harness/ tied to a VA by a `0x...` comment on/above its line, or
    by a unique name match (src FUNCTION annotations, config/symbols.csv). esc352 (standin_va): the line above
    plus higher `// 0x...` lines of its comment block; `0x<va> Name` naming another function defined in the
    same file goes to that function; header comment blocks above (multi-line, member) declarations count. It is "plain" when its body has no
    `__asm` (incl. CONV_STACK_THIS/ASM), no asm-helper call, no call to a function defined in a *.nogl.cpp
    file and no call through a function pointer (g_fp()). ASM = such a plain body that also calls nothing
    (a transparent leaf: strong); ASM? = plain but calls other harness functions (opaque only if they are).
    CALLS-ASM rows: the original calls an asm function directly (calls.csv) - LTCG propagates the opacity,
    so a plain stand-in that does not call the asm callee is equally too transparent (lower confidence).
  * Escaped names resolve to VAs via `extern ... name; // 0x...` declaration comments, config/symbols.csv data
    rows, or a 6-hex-digit suffix in the name (g_audio3EC410). Scalars cover their own bytes; structs cover up
    to the next known global (cap 0x4000). Every code reloc into that range is decoded with capstone:
      W = direct store, R = read only, A = address taken (imm / lea / data pointer) -> may be written via pointer.
    NEVER-WRITTEN = R only, in initialised data, nothing address-taken within 0x40 below (strong; the esc32
    0x3EC414 case). NEVER-WRITTEN? = same but an address is taken just below (a table/struct base: check).
    With --all also: ADDR-ONLY (no direct store, address taken: may be written via pointer) and BSS-NO-STORE
    (.bss, no direct store: it must be written through an enclosing object pointer, e.g. g_worldTime and
    g_numLocalRacers inside g_entityMgr 0x60EA00 - keep escaped).
    A pointer element without `&` (escaping the pointee) is reported as POINTEE and not checked.
"""
import argparse, bisect, csv, glob, json, os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
XBE = repo_paths.orig('default.xbe')
CACHE = os.path.join(ROOT, 'build', 'standinaudit_cache.json')
DATA_LO, DATA_HI = 0x36B7C0, 0x76B940
INIT_HI = 0x3B2360 + 0x6844C        # end of the initialised part of .data; above it is .bss
LTCG_REGIONS = [(0x11000, 0x1CF05E), (0x1D7030, 0x20F9AE), (0x257580, 0x2CC200)]   # tools/harness.py
X87_TRANS = {'fsin', 'fcos', 'fsincos', 'fpatan', 'fptan', 'f2xm1', 'fyl2x', 'fyl2xp1', 'fscale', 'frndint',
             'fxtract', 'fprem', 'fprem1'}
X87_STORE = {'fst', 'fstp', 'fist', 'fistp', 'fisttp', 'fbstp', 'fnstcw', 'fstcw', 'fnstsw', 'fstsw', 'fnstenv',
             'fstenv', 'fnsave', 'fsave'}
READ_DEST = {'cmp', 'test', 'push', 'bt', 'comiss', 'ucomiss', 'comisd', 'ucomisd', 'call', 'jmp', 'prefetchnta',
             'prefetcht0', 'prefetcht1', 'prefetcht2'}
SCALAR = re.compile(r'\b(float|double|int|unsigned|signed|char|short|long|bool|BOOL|DWORD|WORD|BYTE|u8|u16|u32|s8|s16|'
                    r's32|int8_t|int16_t|int32_t|uint8_t|uint16_t|uint32_t|size_t)\b')
KEYWORDS = {'if', 'for', 'while', 'switch', 'catch', 'return', 'sizeof', 'do', 'else', '__asm', 'defined'}
NONCALL = {'CONV_STACK', 'ALIGN_NEED', 'static_cast', 'reinterpret_cast', 'const_cast', 'int', 'float', 'unsigned',
           'char', 'short', 'bool', 'void', 'PIN', 'HARNESS_PIN'}


# ----------------------------------------------------------------------------------------------- XBE side
def load_xbe():
    d = open(XBE, 'rb').read()
    base = struct.unpack_from('<I', d, 0x104)[0]
    nsec, secha = struct.unpack_from('<II', d, 0x11C)
    secs = []
    for i in range(nsec):
        fl, va, vsz, raw, rsz = struct.unpack_from('<IIIII', d, secha - base + i * 56)
        secs.append((va, vsz, raw, rsz))
    return d, secs


def read(d, secs, va, n):
    for sva, vsz, raw, rsz in secs:
        if sva <= va < sva + rsz:
            o = raw + va - sva
            return d[o:o + min(n, sva + rsz - va)]
    return b''


def rcsv(name):
    with open(repo_paths.build_map(name), newline='') as f:
        return list(csv.DictReader(f))


def classify(ins, target):
    """W/R/A for the operand of `ins` that holds the relocated address."""
    import capstone.x86 as X
    if ins.id == 0:     # SKIPDATA pseudo-instruction
        return '?'
    m = ins.mnemonic
    if m == 'lea':
        return 'A'
    for idx, op in enumerate(ins.operands):
        if op.type == X.X86_OP_IMM and (op.imm & 0xFFFFFFFF) == target:
            return 'A'
        if op.type == X.X86_OP_MEM and (op.mem.disp & 0xFFFFFFFF) == target:
            if m.startswith('f'):
                return 'W' if m in X87_STORE else 'R'
            if (op.access & 2) or (idx == 0 and len(ins.operands) >= 1 and m not in READ_DEST
                                   and not m.startswith('j')):
                if idx == 0 and m in READ_DEST:
                    return 'R'
                return 'W'
            return 'R'
    return '?'


def build_cache():
    import capstone
    d, secs = load_xbe()
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    md.skipdata = True
    funcs = [(int(r['va'], 16), int(r['size'])) for r in rcsv('functions.csv') if r['section'] == '.text']
    funcs.sort()
    sites = {}
    for r in rcsv('relocs.csv'):
        if r['type'] == 'DIR32':
            t = int(r['target_va'], 16)
            if DATA_LO <= t < DATA_HI:
                sites[int(r['site_va'], 16)] = (t, r['kind'])
    code_sites = sorted(s for s, (t, k) in sites.items() if k == 'code')
    site_class, asm_sig = {}, {}
    for fva, fsz in funcs:
        code = read(d, secs, fva, fsz)
        lo = bisect.bisect_left(code_sites, fva)
        prev = []
        for ins in md.disasm(code, fva):
            mn, ops = ins.mnemonic, ins.op_str
            reason = None
            if ins.id == 0:
                pass
            elif mn in X87_TRANS:
                reason = mn
            elif 'mm' in ops and re.search(r'\bmm[0-7]\b', ops):
                reason = 'mmx'
            elif mn == 'fstp' and len(prev) >= 2 and prev[-1].mnemonic == 'fabs' and prev[-2].mnemonic == 'fld' \
                    and prev[-2].op_str == ops:
                reason = 'fld/fabs/fstp slot'
            elif mn in ('maxss', 'minss') and ops.startswith('xmm0, dword ptr') and prev and \
                    prev[-1].mnemonic == 'movss' and prev[-1].op_str.startswith('xmm0, dword ptr [e'):
                reason = 'movss/%s through stack (ClampF shape)' % mn
            if reason and fva not in asm_sig:
                asm_sig[fva] = '%s @%#x' % (reason, ins.address)
            prev = (prev + [ins])[-2:]
            # reloc sites inside this instruction
            while lo < len(code_sites) and code_sites[lo] < ins.address:
                lo += 1
            j = lo
            while j < len(code_sites) and code_sites[j] < ins.address + ins.size:
                s = code_sites[j]
                site_class[s] = classify(ins, sites[s][0])
                j += 1
    data_sites = {s: t for s, (t, k) in sites.items() if k != 'code'}
    acc = {}
    for s, (t, k) in sites.items():
        c = site_class.get(s, '?') if k == 'code' else 'A'
        acc.setdefault(t, []).append([s, c])
    calls = {}
    for r in rcsv('calls.csv'):
        calls.setdefault(r['caller_va'], set()).add(int(r['callee_va'], 16))
    out = {'xbe_mtime': os.path.getmtime(XBE), 'asm_sig': {('%#x' % k): v for k, v in asm_sig.items()},
           'acc': {('%#x' % k): v for k, v in acc.items()},
           'calls': {('%#x' % int(k, 16)): sorted(v) for k, v in calls.items()}}
    os.makedirs(os.path.dirname(CACHE), exist_ok=True)
    json.dump(out, open(CACHE, 'w'))
    return out


def get_cache(rebuild=False):
    if not rebuild and os.path.exists(CACHE):
        c = json.load(open(CACHE))
        if c.get('xbe_mtime') == os.path.getmtime(XBE):
            return c
    print('[standinaudit] building XBE cache (one-off, ~1 min)...', file=sys.stderr)
    return build_cache()


# ----------------------------------------------------------------------------------------------- source side
def strip_comments(s):
    """Blank out comments and string literals, keeping offsets."""
    out = list(s)
    i, n = 0, len(s)
    while i < n:
        c = s[i]
        if s.startswith('//', i):
            j = s.find('\n', i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = ' '
            i = j
        elif s.startswith('/*', i):
            j = s.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and s[j] != c and s[j] != '\n':
                j += 2 if s[j] == '\\' else 1
            for k in range(i + 1, min(j, n)):
                out[k] = ' '
            i = j + 1
        else:
            i += 1
    return ''.join(out)


def match_brace(s, i):
    depth = 0
    for j in range(i, len(s)):
        if s[j] == '{':
            depth += 1
        elif s[j] == '}':
            depth -= 1
            if depth == 0:
                return j
    return len(s) - 1


DEF_RE = re.compile(r'((?:\w+::)*~?\w+)\s*\(([^;{}()]|\([^()]*\))*\)\s*(?:const\s*)?(?:__\w+\s*)*\{')


def iter_defs(path):
    raw = open(path, encoding='utf-8', errors='replace').read()
    s = strip_comments(raw)
    for m in DEF_RE.finditer(s):
        name = m.group(1)
        if name.split('::')[-1] in KEYWORDS:
            continue
        b = m.end() - 1
        e = match_brace(s, b)
        line_start = s.rfind('\n', 0, m.start()) + 1
        head = s[line_start:m.start()]
        yield {'name': name, 'body': s[b:e + 1], 'line': raw.count('\n', 0, m.start()) + 1, 'raw': raw,
               'pos': m.start(), 'head': head, 'path': path}


def files(pattern):
    return sorted(glob.glob(os.path.join(ROOT, pattern), recursive=True))


def rel(p):
    return os.path.relpath(p, ROOT).replace('\\', '/')


def asm_helpers():
    """Names of functions/macros whose body expands __asm (closed over inline/header callers)."""
    defs = []
    for p in files('include/**/*.h') + files('src/**/*.cpp') + files('src/**/*.h') + files('harness/**/*.h') + \
            files('harness/**/*.cpp'):
        raw = open(p, encoding='utf-8', errors='replace').read()
        for m in re.finditer(r'#define\s+(\w+)[^\n]*(?:\\\n[^\n]*)*', raw):
            if '__asm' in m.group(0):
                defs.append((m.group(1), '__asm', True, True))
        if '__asm' not in raw and not p.endswith('.h'):
            # still need inline wrappers in .cpp that call header asm helpers
            pass
        for dd in iter_defs(p):
            inl = p.endswith('.h') or re.search(r'\b(inline|__forceinline)\b', dd['head'] + dd['raw'][
                max(0, dd['pos'] - 200):dd['pos']].split('\n')[-1]) is not None
            free = '::' not in dd['name'] and not dd['head'][:1].isspace()
            defs.append((dd['name'].split('::')[-1], dd['body'], inl, free))
    # CONV_STACK_THIS/CONV_STACK_ASM (include/core/conv.h) are dead `if (0) { __asm }` convention pins, not
    # evidence that the original has asm: they are not treated as asm helpers.
    H = {n for n, b, inl, free in defs if '__asm' in b and inl and not n.startswith('CONV_')}
    for _ in range(3):
        pat = re.compile(r'\b(' + '|'.join(sorted(H)) + r')\s*\(') if H else None
        new = {n for n, b, inl, free in defs if inl and free and pat and pat.search(b)} - H
        if not new:
            break
        H |= new
    return H


def src_functions(H):
    """{va: (name, tu, has_asm)} from // FUNCTION: annotations."""
    pat = re.compile(r'\b(' + '|'.join(sorted(H)) + r')\s*\(') if H else None
    out = {}
    for p in files('src/**/*.cpp'):
        raw = open(p, encoding='utf-8', errors='replace').read()
        s = strip_comments(raw)
        for m in re.finditer(r'// FUNCTION: 0x([0-9A-Fa-f]+)[ \t]*([^\s(]*)', raw):
            va = int(m.group(1), 16)
            b = s.find('{', m.end())
            if b < 0:
                continue
            e = match_brace(s, b)
            body = s[b:e + 1]
            # the definition name: last identifier before '(' preceding the brace
            hdr = s[m.end():b]
            nm = re.findall(r'((?:\w+::)*~?\w+)\s*\(', hdr)
            name = m.group(2) or (nm[0] if nm else '')
            body = re.sub(r'if \(0\) \{ __asm[^}]*\}', '', body)
            out[va] = (name, rel(p), ('__asm' in body) or bool(pat and pat.search(body)))
    return out


def symbols():
    funcs, data = {}, {}
    with open(os.path.join(ROOT, 'config', 'symbols.csv'), newline='') as f:
        for r in csv.DictReader(f):
            try:
                va = int(r['address'], 16)
            except ValueError:
                continue
            (funcs if r['kind'] == 'func' else data if r['kind'] == 'data' else {})[va] = r['name']
    return funcs, data


# ----------------------------------------------------------------------------------------------- reports
def harness_files(tu):
    fs = files('harness/**/*.cpp') + files('harness/**/*.h')
    if tu:
        stem = os.path.splitext(tu.replace('\\', '/'))[0].replace('src/', 'harness/', 1)
        fs = [p for p in fs if rel(p).startswith(stem + '.') or rel(p).startswith(stem + '_')]
        # esc38: also the harness headers those files #include (shared stand-in headers such as
        # harness/audio/soundcore.standins.h carry escape arrays too), transitively.
        todo, seen = list(fs), set(os.path.normcase(os.path.abspath(p)) for p in fs)
        while todo:
            p = todo.pop()
            for inc in re.findall(r'#\s*include\s+"([^"]+)"', open(p, encoding='utf-8', errors='replace').read()):
                for base in (os.path.dirname(p), os.path.join(ROOT, 'harness')):
                    q = os.path.normcase(os.path.abspath(os.path.join(base, inc)))
                    if os.path.isfile(q) and q.startswith(os.path.normcase(os.path.join(ROOT, 'harness'))):
                        if q not in seen:
                            seen.add(q); fs.append(q); todo.append(q)
                        break
    return fs


def report_asm(args, cache, H):
    sf = src_functions(H)
    sfuncs, _ = symbols()
    asm = {va: 'src %s (%s)' % (tu, n) for va, (n, tu, a) in sf.items() if a}
    for k, v in cache['asm_sig'].items():
        va = int(k, 16)
        if va not in asm and (va not in sf):   # a decompiled body without asm wins over the byte heuristic
            asm[va] = 'bytes: ' + v
    names = {}
    for va, n in list(sfuncs.items()) + [(va, n) for va, (n, tu, a) in sf.items()]:
        if n:
            names.setdefault(n, set()).add(va)
            names.setdefault(n.split('::')[-1], set()).add(va)
    calls = {int(k, 16): v for k, v in cache['calls'].items()}
    nogl = set()
    for p in files('harness/**/*.nogl.cpp'):
        nogl |= {d['name'].split('::')[-1] for d in iter_defs(p)}
    opaque = H | nogl
    opat = re.compile(r'\b(' + '|'.join(sorted(opaque)) + r')\s*\(') if opaque else None
    rows = []
    for p in harness_files(args.tu):
        if p.endswith('.nogl.cpp'):
            continue
        for dd in iter_defs(p):
            raw = dd['raw']
            ls = raw.rfind('\n', 0, dd['pos'])
            pl = raw.rfind('\n', 0, max(ls, 0))
            ctx = raw[pl + 1:raw.find('\n', dd['pos'])]     # the line above the definition + the definition line
            vas = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{5,8})\b', ctx)]
            vas = [v for v in vas if v in asm or v in sf or v in sfuncs or ('%#x' % v) in cache['calls']] or vas
            va = None
            for v in vas:
                if 0x11000 <= v < 0x2CC200:
                    va = v
                    break
            how = 'comment'
            if va is None:
                cand = names.get(dd['name']) or names.get(dd['name'].split('::')[-1])
                if cand and len(cand) == 1:
                    va, how = next(iter(cand)), 'name'
            if va is None or re.match(r'(HarnessEntry|Harness_|Call[A-Z_]|Drive)', dd['name']):
                continue     # harness entry points and caller shims are not stand-ins
            body = dd['body']
            plain = '__asm' not in body and 'CONV_STACK_THIS' not in body and 'CONV_STACK_ASM' not in body \
                and not (opat and opat.search(body)) and not re.search(r'\b(g_fp\w*|\w*[Ff]n[Pp]tr\w*)\s*\(|\(\s*\*', body)
            ncalls = len([c for c in re.findall(r'\b(\w+)\s*\(', body) if c not in KEYWORDS and c not in NONCALL])
            if plain and ncalls:
                plain = 'maybe'
            loc = '%s:%d' % (rel(p), dd['line'])
            if va in asm:
                rows.append(('ASM' if plain is True else 'ASM?' if plain else 'ok', va, dd['name'], loc, how, asm[va]))
            else:
                hits = [c for c in calls.get(va, []) if c in asm]
                if hits:
                    callees_named = [c for c in hits if re.search(r'\b%s\s*\(' % re.escape(
                        (sf.get(c, ('',))[0] or sfuncs.get(c, '?')).split('::')[-1] or '?'), dd['body'])]
                    rows.append(('CALLS-ASM' if plain is True and not callees_named else 'ok', va, dd['name'], loc, how,
                                 'calls ' + ', '.join('%#x' % c for c in hits)))
    print('== (1) stand-ins vs asm originals: %d asm functions known (%d from src, %d byte-signature); helpers: %s'
          % (len(asm), sum(1 for v in asm.values() if v.startswith('src')),
             sum(1 for v in asm.values() if v.startswith('bytes')), ', '.join(sorted(H))))
    for r in sorted(rows, key=lambda r: (r[0] == 'ok', r[0], r[3])):
        if r[0] == 'ok' and not args.all:
            continue
        print('%-9s %#08x %-34s %-52s [%s] %s' % (r[0], r[1], r[2][:34], r[3], r[4], r[5]))
    return rows


def resolve_globals():
    """name -> (va, scalar, is_ptr, is_array) from declaration comments, symbols.csv, hex suffix."""
    out = {}
    decl = re.compile(r'^\s*(?:extern\s+|static\s+)?(?:const\s+|volatile\s+)*([\w:<>]+(?:\s*\*)*)\s*(\**)\s*(\w+)\s*'
                      r'(\[[^\]]*\])?\s*(?:=[^;]*)?;[^\n]*?//[^\n]*?\b0x([0-9A-Fa-f]{5,8})\b', re.M)
    for p in files('include/**/*.h') + files('src/**/*.cpp') + files('harness/**/*.cpp') + files('harness/**/*.h'):
        raw = open(p, encoding='utf-8', errors='replace').read()
        for m in decl.finditer(raw):
            va = int(m.group(5), 16)
            if not (DATA_LO <= va < DATA_HI):
                continue
            typ, stars, name, arr = m.group(1), m.group(2), m.group(3), m.group(4)
            isptr = '*' in typ or bool(stars)
            out.setdefault(name, (va, bool(SCALAR.search(typ)) or isptr, isptr, bool(arr)))
    _, data = symbols()
    for va, n in data.items():
        out.setdefault(n, (va, False, False, False))
    return out, data


def report_esc(args, cache):
    G, data = resolve_globals()
    known = sorted(set(v[0] for v in G.values()) | set(data))
    acc = {int(k, 16): v for k, v in cache['acc'].items()}
    acc_keys = sorted(acc)
    arr_re = re.compile(r'void\s*\*\s*(?:const\s+)?volatile\s+(\w+)\s*\[\s*\w*\s*\]\s*=\s*\{(.*?)\}\s*;', re.S)
    rows, seen = [], set()
    for p in harness_files(args.tu):
        raw = open(p, encoding='utf-8', errors='replace').read()
        s = strip_comments(raw)
        for m in arr_re.finditer(s):
            for el in m.group(2).split(','):
                el = el.strip()
                if not el:
                    continue
                addr = '&' in el
                idm = re.search(r'&?\s*(?:\([^)]*\)\s*)?&?\s*(\w+)', el)
                if not idm:
                    continue
                name = idm.group(1)
                loc = '%s:%d' % (rel(p), raw.count('\n', 0, m.start()) + 1)
                key = (name, loc)
                if key in seen:
                    continue
                seen.add(key)
                va = scalar = isptr = isarr = None
                if name in G:
                    va, scalar, isptr, isarr = G[name]
                else:
                    sm = re.search(r'([0-9A-Fa-f]{6})$', name)
                    if sm and DATA_LO <= int(sm.group(1), 16) < DATA_HI:
                        va, scalar, isptr, isarr = int(sm.group(1), 16), True, False, False
                if va is None:
                    rows.append(('UNKNOWN', name, loc, None, 'no VA known'))
                    continue
                if not addr and isptr and not isarr:
                    rows.append(('POINTEE', name, loc, va, 'pointer value escaped (pointee not checked)'))
                    continue
                if scalar and not isarr:
                    hi = va + 4
                else:
                    i = bisect.bisect_right(known, va)
                    hi = min(known[i] if i < len(known) else va + 0x4000, va + 0x4000)
                cls = {'R': 0, 'W': 0, 'A': 0, '?': 0}
                wsite = None
                for t in acc_keys[bisect.bisect_left(acc_keys, va):bisect.bisect_left(acc_keys, hi)]:
                    for site, c in acc[t]:
                        cls[c] += 1
                        if c == 'W' and wsite is None:
                            wsite = site
                desc = 'range %#x-%#x R%d W%d A%d' % (va, hi, cls['R'], cls['W'], cls['A'])
                if cls['W']:
                    rows.append(('ok', name, loc, va, desc + ' (first store %#x)' % wsite))
                elif cls['A']:
                    rows.append(('ADDR-ONLY', name, loc, va, desc))
                elif cls['R'] and va >= INIT_HI:
                    # zero-initialised and never stored directly: it must be written through a pointer to an
                    # enclosing object (e.g. g_worldTime/g_numLocalRacers live inside g_entityMgr 0x60EA00)
                    rows.append(('BSS-NO-STORE', name, loc, va, desc + ' (.bss: written via an object pointer?)'))
                elif cls['R']:
                    near = [t for t in acc_keys[bisect.bisect_left(acc_keys, va - 0x40):bisect.bisect_left(acc_keys, va)]
                            if any(c == 'A' for _, c in acc[t])]
                    if near:
                        rows.append(('NEVER-WRITTEN?', name, loc, va, desc + ' (address taken just below: %s)'
                                     % ', '.join('%#x' % t for t in near[-3:])))
                    else:
                        rows.append(('NEVER-WRITTEN', name, loc, va, desc))
                else:
                    rows.append(('NO-REFS', name, loc, va, desc))
    order = ['NEVER-WRITTEN', 'NEVER-WRITTEN?', 'ADDR-ONLY', 'BSS-NO-STORE', 'NO-REFS', 'UNKNOWN', 'POINTEE', 'ok']
    print('== (2) escaped globals vs original stores')
    for r in sorted(rows, key=lambda r: (order.index(r[0]), r[2])):
        if r[0] in ('ok', 'POINTEE', 'UNKNOWN', 'BSS-NO-STORE', 'ADDR-ONLY') and not args.all:
            continue
        print('%-13s %-28s %-48s %s %s' % (r[0], r[1][:28], r[2], ('%#08x' % r[3]) if r[3] else '-', r[4]))
    return rows


# ----------------------------------------------------------------------------------------------- (3) conventions
# esc77: every stand-in with a known original VA, its calling convention in OUR latest harness build of the TU
# (build/harness/src__<tu>/case.dll + case.map, as progress.py left it) against the original's, with
# convprobe's analyse()/same_conv(). No build: run progress.py on the TU first (STALE rows = DLL older than a
# source file of the TU). Which NONMATCHING targets call the stand-in is read from the same DLL (direct calls).
# esc365 statuses: SAME; DIFF:<parts> (regs/xmm/ret/stack: check it); DIFF?:<parts> (only stack? = caller-pop slot
# subset or same highest slot, stack64 = the other half of a 64-bit by-value param such as CgsID); LIB:<parts> (VA
# outside the LTCG regions, standard convention on both sides: DirtySock, CRT sprintf/_snprintf). A virtual or
# PIN_METHOD-pinned thiscall stand-in's ECX is not compared (fixed_thiscall). Earlier false positives fixed in
# convprobe.analyse(): `push ecx` reserves after `and esp`/`mov ebp,esp` and before a store to [esp], callee-saved
# pushes counted as callee-popped args, a deferred `add esp` after an indirect call, `lea esp,[esp]` padding, and
# GPR params read after a direct call that leaves them alone (exact clobbers, RULES R6).

FN_DECL_RE = re.compile(r'((?:\w+::)*~?\w+)\s*\([^;{}()]*(?:\([^()]*\)[^;{}()]*)*\)\s*(?:const\s*)?;\s*$')


def decl_vas():
    """name -> {va}: one-line function declarations in include/ (and harness headers) whose trailing `//`
    comment starts with an address (`void F(int a);  // 0x1234 ...`)."""
    out = {}

    def add(name, cls, va):
        if 0x11000 <= va < 0x2CC200:
            out.setdefault(name, set()).add(va)
            out.setdefault(name.split('::')[-1], set()).add(va)
            if cls and '::' not in name:
                out.setdefault(cls + '::' + name, set()).add(va)

    lead = re.compile(r'\s*0x0*([0-9A-Fa-f]{5,6})\b((?:\s*/\s*0x0*[0-9A-Fa-f]{5,6}\b)*)')
    for p in files('include/**/*.h') + files('harness/**/*.h'):
        lines = open(p, encoding='utf-8', errors='replace').read().split('\n')
        # esc352: also `// 0x<va> ...` comment blocks directly above a (possibly multi-line) declaration, the
        # class member form (`// 0x1C1B20 ...` then `void SetupFontText(CFont *font, ...` over two lines, in
        # struct CFeSpriteDef): keyed as Class::name too. `// 0xA / 0xB` above two adjacent declarations gives
        # one address each, in order.
        depth, classes, pending = 0, [], None
        block_vas, i, in_block = None, 0, False
        while i < len(lines):
            line = lines[i]
            code, sep, com = line.partition('//')
            st = line.strip()
            if st.startswith('//'):
                if not in_block:
                    m = lead.match(com)
                    block_vas = [int(x, 16) for x in re.findall(r'0x0*([0-9A-Fa-f]{5,6})', m.group(0))] if m else []
                in_block = True
                i += 1
                continue
            in_block = False
            cm = re.match(r'\s*(?:template\s*<[^>]*>\s*)?(?:struct|class)\s+(?:__declspec\([^)]*\)\s*)?(\w+)[^;]*$', code)
            if cm:
                pending = cm.group(1)
            j, decl = i, code
            if re.search(r'\w\s*\(', code) and ';' not in code and '{' not in code:
                while j + 1 < len(lines) and j - i < 5 and ';' not in decl and '{' not in decl:
                    j += 1
                    decl += ' ' + lines[j].partition('//')[0]
                com = lines[j].partition('//')[2] if ';' in lines[j] else com
            cls = classes[-1][0] if classes else None
            m = FN_DECL_RE.search(decl.strip())
            if m:
                v = re.match(r'\s*(?:0x)?0*([0-9A-Fa-f]{5,6})\b', com)
                if v and com.lstrip().startswith('0x'):
                    add(m.group(1), cls, int(v.group(1), 16))
                elif block_vas:
                    add(m.group(1), cls, block_vas.pop(0))
                    if not block_vas:
                        block_vas = []
            if not st:
                block_vas = None
            elif not m and not st.startswith('#'):
                block_vas = None
            for k in range(i, j + 1):
                c = lines[k].partition('//')[0]
                for ch in c:
                    if ch == '{':
                        depth += 1
                        if pending:
                            classes.append((pending, depth))
                            pending = None
                    elif ch == '}':
                        if classes and classes[-1][1] == depth:
                            classes.pop()
                        depth -= 1
                if ';' in c and pending and '{' not in c:
                    pending = None
            i = j + 1
    return out


def tu_case_files(src):
    """progress.py's file list for a TU: src, driver, other harness/<tu>.*.cpp."""
    r = os.path.relpath(src, os.path.join(ROOT, 'src'))
    base = os.path.join(ROOT, 'harness', os.path.splitext(r)[0])
    drv = base + '.drv.cpp'
    extras = sorted(glob.glob(base + '.*.cpp'))
    return [src] + ([drv] if os.path.exists(drv) else []) + [e for e in extras if e != drv]


def harness_closure(cases):
    """Harness files of the TU plus the harness/ headers and .cpp files they include (transitively)."""
    hroot = os.path.normcase(os.path.join(ROOT, 'harness'))
    fs = [os.path.abspath(p) for p in cases[1:]]
    seen = {os.path.normcase(p) for p in fs}
    todo = list(fs)
    while todo:
        p = todo.pop()
        for inc in re.findall(r'#\s*include\s+"([^"]+)"', open(p, encoding='utf-8', errors='replace').read()):
            for base in (os.path.dirname(p), os.path.join(ROOT, 'harness')):
                q = os.path.abspath(os.path.join(base, inc))
                if os.path.isfile(q):
                    if os.path.normcase(q).startswith(hroot) and os.path.normcase(q) not in seen:
                        seen.add(os.path.normcase(q)); fs.append(q); todo.append(q)
                    break
    return fs


def map_candidates(name, syms):
    """Map symbols that are an out-of-line copy of the C++ function `name` (A::B::f or f)."""
    parts = name.split('::')
    last = parts[-1]
    if last.startswith('~'):
        pre = ['??1' + '@'.join(parts[-2::-1]) + '@@'] if len(parts) > 1 else []
    elif len(parts) > 1 and last == parts[-2]:
        pre = ['??0' + '@'.join(parts[-2::-1]) + '@@']
    else:
        pre = ['?' + '@'.join([last] + parts[-2::-1]) + '@@']
    c = [s for s in syms if any(s.startswith(p) for p in pre)]
    if len(parts) == 1 and not c:
        c = [s for s in syms if s == '_' + last or s.startswith('_' + last + '@') or s.startswith('@' + last + '@')]
        if not c:   # defined inside a class body: ?f@CClass@@
            c = [s for s in syms if s.startswith('?' + last + '@') and not s.startswith('?' + last + '@@')]
    return c


_OIMG = None

# esc352: `0x<va>` in a comment, optionally followed by a parenthesised note and the function it describes
# (`// 0x1C1B20 CFeSpriteDef::SetupFontText: ...`).
VA_NAME_RE = re.compile(r'0x0*([0-9A-Fa-f]{5,6})\b[ \t]*(?:\([^)\n]*\)[ \t]*)?((?:\w+::)*~?\w+)?')
# esc433: a slash list of addresses followed by a slash list of names (`// 0xB9C30 / 0xBA100
# CB3BackgroundComponent::Start / Update`) pairs them by position; VA_NAME_RE alone gave Start 0xBA100.
_NM = r'(?!0x)(?:\w+::)*~?\w+'
VA_LIST_RE = re.compile(r'(0x0*[0-9A-Fa-f]{5,6}\b(?:[ \t]*/[ \t]*0x0*[0-9A-Fa-f]{5,6}\b)*)[ \t]*(?:\([^)\n]*\)[ \t]*)?'
                        r'(' + _NM + r'(?:[ \t]*/[ \t]*' + _NM + r')*)?')
_FSTARTS = None


def func_starts():
    """Game function start VAs (build/map/functions.csv .text), or None when the map is missing."""
    global _FSTARTS
    if _FSTARTS is None:
        try:
            _FSTARTS = {int(r['va'], 16) for r in rcsv('functions.csv') if r['section'] == '.text'}
        except OSError:
            _FSTARTS = set()
    return _FSTARTS or None


def comment_pairs(txt):
    """[(va, name or None, leading)] for every address in one comment line: slash lists of addresses and names pair
    by position (esc433); one name after several addresses keeps the old pairing (the last address gets it).
    leading = the address starts the comment (`// 0x...`), else it sits in prose."""
    out = []
    com = txt.partition('//')[2] if '//' in txt else txt
    lead = re.match(r'\s*(?:-+\s*)?0x', com)
    for m in VA_LIST_RE.finditer(txt):
        vas = [int(v, 16) for v in re.findall(r'0x0*([0-9A-Fa-f]{5,6})', m.group(1))]
        nms = [n.strip() for n in m.group(2).split('/')] if m.group(2) else []
        if len(nms) == len(vas):
            pairs = list(zip(vas, nms))
        elif len(nms) == 1:
            pairs = [(v, None) for v in vas[:-1]] + [(vas[-1], nms[0])]
        else:
            pairs = [(v, nms[k] if k < len(nms) else None) for k, v in enumerate(vas)]
        isfirst = not out
        out += [(v, n, bool(lead) and isfirst) for v, n in pairs]
    return out


def prose_ok(va, name, last, vanames):
    """A prose address (not leading its comment) counts for definition `last` only when it is a game function start
    and symbols.csv does not name it as another function (esc433: `lost 0x4F630 MATCH` gave IntToWStr
    SetCount's address, `its 0x141010 call` gave PlaySwoosh Play's, `inlined by the game at 0x3D57A`)."""
    fs = func_starts()
    if fs is not None and va not in fs:
        return False
    if vanames and va in vanames and last not in vanames[va]:
        return False
    return True


def comment_block(raw, pos, maxlines=12):
    """(the definition's own line, the contiguous `//` comment lines directly above it, top first)."""
    ls = raw.rfind('\n', 0, pos)
    own = raw[ls + 1:raw.find('\n', pos) if raw.find('\n', pos) >= 0 else len(raw)]
    lines, end = [], ls
    while end > 0 and len(lines) < maxlines:
        st = raw.rfind('\n', 0, end) + 1
        ln = raw[st:end]
        if not ln.lstrip().startswith('//'):
            break
        lines.append(ln)
        end = st - 1
    return own, lines[::-1]


def file_named_vas(defs):
    """{function last-name: va} for `0x<va> Name` comments anywhere in one file that name a function defined in
    that file (esc352: online_003.drv.cpp's `// 0x1C1B20 CFeSpriteDef::SetupFontText` sat above the static
    MeasureFontText helper, so the VA went to the helper and the real stand-in had none)."""
    if not defs:
        return {}, set()
    raw = defs[0]['raw']
    defined = {dd['name'].split('::')[-1] for dd in defs}
    named = {}
    for line in raw.split('\n'):
        _, sep, com = line.partition('//')
        if not sep:
            continue
        for va, nm, _ in comment_pairs(com):
            if nm and nm.split('::')[-1] in defined and 0x11000 <= va < 0x2CC200:
                named.setdefault(nm.split('::')[-1], set()).add(va)
    return {k: next(iter(v)) for k, v in named.items() if len(v) == 1}, defined


_VANAMES = {}


def _va_names(names):
    """{va: {last names}} inverted from standin_va's `names` ({name: {va}}), cached per dict."""
    if not names:
        return {}
    k = id(names)
    if k not in _VANAMES:
        inv = {}
        for n, vs in names.items():
            for v in vs:
                inv.setdefault(v, set()).add(n.split('::')[-1])
        _VANAMES.clear()
        _VANAMES[k] = (names, inv)
    return _VANAMES[k][1]


def standin_va(dd, dvas, names, named=None, defined=frozenset()):
    """(va, how) for a harness definition: a `0x..` on its line or in the comment block above (skipping an address
    whose comment names another function), else a `0x<va> Name` comment elsewhere in the file naming it, else a
    header declaration comment (decl_vas), else a unique symbols.csv / src FUNCTION name."""
    nm = dd['name']
    last = nm.split('::')[-1]
    own, block = comment_block(dd['raw'], dd['pos'])
    # own line, the line directly above (any address in it, as before esc352), then higher block lines nearest
    # first, but only those that start with the address (`// 0x...`): prose higher up cites other functions.
    # esc433: `// ---- 0x1B2EF0 IntToWStr` (a section rule before the address) is a leading address too.
    lines = [t for k, t in enumerate([own] + block[::-1]) if k < 2 or re.match(r'\s*//\s*(?:-+\s*)?0x', t)]
    # an address paired with this function's own name wins, anywhere in the contiguous block (esc433: hud_standins.h
    # IntToWStr's `// ---- 0x1B2EF0 IntToWStr` sits 8 lines up, behind prose citing 0x4F630)
    for txt in [own] + block[::-1]:
        for va, other, _ in comment_pairs(txt):
            if other and other.split('::')[-1] == last and 0x11000 <= va < 0x2CC200:
                return va, 'comment'
    # esc358: a placeholder name with the address as its suffix (Func_2A140, C_vt_..::Func_89DC0) is its VA; prose
    # above it may cite the callers (onlinemodeglobals.v02.standins.h: "FOLD/CALL/icf in 0x27DE0, ..." gave Func_2A140 0x27DE0).
    m = re.search(r'_([0-9A-Fa-f]{5,6})$', last)
    if m and 0x11000 <= int(m.group(1), 16) < 0x2CC200:
        return int(m.group(1), 16), 'name'
    vanames = _va_names(names)
    for txt in lines:
        for va, other, leading in comment_pairs(txt):
            if not 0x11000 <= va < 0x2CC200:
                continue
            if other and other.split('::')[-1] != last and other.split('::')[-1] in defined:
                continue    # the comment describes another function defined in this file
            if not leading and not prose_ok(va, other, last, vanames):
                continue    # esc433: prose citing another function's address
            if func_starts() and va not in func_starts():
                continue    # esc433: a call-site address (`// 0x18d68f: idxp=EAX` above a driver helper)
            return va, 'comment'
    if named and last in named:
        return named[last], 'comment'
    c = dvas.get(nm) if '::' in nm else (dvas.get(nm) or dvas.get(last))
    if c and len(c) == 1:
        return next(iter(c)), 'decl'
    c = names.get(nm) or (names.get(last) if '::' not in nm else None)
    if c and len(c) == 1:
        return next(iter(c)), 'name'
    return None, '-'


THISCALL_RE = re.compile(r'\?(~?\w+)@([\w@]+?)@@([ABEFIJMNQRUV])[A-D]E')
VIRTUAL_CODES = set('EFMNUV')
INT64_RE = re.compile(r'\b(?:CgsID|__int64|long\s+long|u64|s64|uint64_t|int64_t|ULONGLONG|LONGLONG|UINT64|INT64)\b'
                      r'(?!\s*[*&])')


def fixed_thiscall(sym, syms):
    """esc364/esc365: our build's function keeps the declared thiscall (this in ECX even when its body never reads
    it, e.g. it only forwards ECX to a pinned `Touch` that tail-jumps through g_fp) when it is virtual (address in a
    vtable) or pinned with PIN_METHOD (`harness_pin_<Class>_<name>`)."""
    m = THISCALL_RE.match(sym or '')
    if not m:
        return False
    if m.group(3) in VIRTUAL_CODES:
        return True
    cls = m.group(2).split('@')[0]
    pin = '?harness_pin_%s_%s@' % (cls, m.group(1))
    return any(s.startswith(pin) for s in syms or ())


def sig_has_int64(dd):
    """True if the definition's parameter list has a 64-bit by-value parameter (CgsID, __int64 ...): it fills two
    stack dwords, and a stand-in that reads one half shows a subset of the game's slots (esc357/esc359)."""
    raw = dd['raw']
    b = raw.find('{', dd['pos'])
    head = raw[dd['pos']:b if b >= 0 else dd['pos'] + 400]
    p = head.find('(')
    return bool(p >= 0 and INT64_RE.search(head[p:]))


def conv_status(o, n, convprobe, va, sym=None, syms=None, int64=False):
    """SAME / DIFF:<parts> / DIFF?:<parts> / LIB:<parts> for one stand-in (esc365).
    DIFF? = only weak parts: stack? (caller-pop subset) or stack64 (the subset is the other half of a 64-bit
    by-value parameter of the stand-in's signature). LIB = the game VA is outside the LTCG regions (library code:
    DirtySock, CRT sprintf/_snprintf, RW: fixed standard conventions) and our build takes no register param; a
    library stand-in that does take one stays DIFF (it must be pinned cdecl/stdcall, RULES 8)."""
    import harness as H
    dk = conv_diff(o, n, convprobe, ignore=('ecx',) if fixed_thiscall(sym, syms) else ())
    if not dk:
        return 'SAME'
    parts = dk.split('+')
    if int64 and 'stack?' in parts:
        parts[parts.index('stack?')] = 'stack64'
    dk = '+'.join(parts)
    # D3D (d3d8ltcg.lib, its own section) is LTCG code with register conventions: a game-side register param keeps
    # the row DIFF (D3D_DestroyResource 0x34C750, D3DDevice_SetRenderTargetFast 0x34CEF0)
    if not any(lo <= va < hi for lo, hi in H.LTCG_REGIONS) and n and not n['xmm_in'] and not n['reg_in'] \
            and 'regs' not in parts and 'xmm' not in parts:
        return 'LIB:' + dk
    if all(p in ('stack?', 'stack64') for p in parts):
        return 'DIFF?:' + dk
    return 'DIFF:' + dk


def conv_diff(o, n, convprobe, ignore=()):
    """'' when the conventions agree, else the differing parts (regs/xmm/ret/stack). A function ending in a
    tail jump (ours often `jmp [g_fp]`) has no own ret: ret and stack slots are then not compared.
    `ignore`: registers left out on both sides (a fixed thiscall's ECX)."""
    if not o or not n:
        return 'nocode'
    import harness as H
    # a register "read" only because it is forwarded into non-LTCG code (XAPI/RW/CRT: standard conventions,
    # typically a `push ecx` slot allocation there) is not an input
    def lib(c, r, depth=0):    # follow the forwarding chain in the original
        t = c.get('why', {}).get(r, (0, None))[1]
        if not t or t >= 0x10000000 or depth > 6:
            return False
        if not any(lo <= t < hi for lo, hi in H.LTCG_REGIONS):
            return True
        try:
            return lib(convprobe.analyse(_OIMG, t), r, depth + 1)
        except Exception:
            return False
    oregs = [r for r in o['reg_in'] if not lib(o, r) and r not in ignore]
    nregs = [r for r in n['reg_in'] if not lib(n, r) and r not in o.get('maybe', []) and r not in ignore]   # orig "maybe" = either
    d = []
    if oregs != nregs:
        d.append('regs')
    if o['xmm_in'] != n['xmm_in']:
        d.append('xmm')
    if o['ret'] is not None and n['ret'] is not None:
        if o['ret'] != n['ret']:
            d.append('ret')
        elif convprobe.arg_slots(o) != convprobe.arg_slots(n):
            # caller-pop: slots are only the ones the body reads; a stand-in that CONV_STACKs a param but never
            # reads it (or a varargs CRT stub) shows a subset. Weak evidence: 'stack?'.
            # esc365: also the reverse (the game skips a param ours reads: DrawFeIcon 0x1C4320 game +4,+8,+10,+14,
            # ours +4..+14) when both sides are caller-pop with the same highest slot
            so, sn = convprobe.arg_slots(o), convprobe.arg_slots(n)
            weak = not o['ret'] and (set(sn) <= set(so) or not n['ret'] and so and sn and max(so) == max(sn))
            d.append('stack?' if weak else 'stack')
    return '+'.join(d)


def conv_tu(job):
    """One TU's rows (runs in a worker process)."""
    global _OIMG
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import convprobe, harness as H
    src, results, names, dvas = job
    if _OIMG is None:
        _OIMG = convprobe.xbe_image()
    # esc365: convprobe caches per (id(img), va); a worker builds one DLL image per TU, and a freed image's id is
    # reused by the next one, which then got the previous TU's analyses at the same address (nondeterministic
    # rows between runs). Keep only the XBE's entries.
    for cache in (convprobe._CONV, convprobe._CLOB):
        for k in [k for k in cache if k[0] != id(_OIMG)]:
            del cache[k]
    cases = tu_case_files(src)
    tu = rel(src)
    outdir = os.path.join(ROOT, 'build', 'harness', os.path.splitext(os.path.relpath(src, ROOT))[0]
                          .replace(os.sep, '__').replace('/', '__'))
    dll, mapf = os.path.join(outdir, 'case.dll'), os.path.join(outdir, 'case.map')
    if not (os.path.exists(dll) and os.path.exists(mapf)):
        return [(tu, '-', 0, '-', '-', '-', 'NOBUILD', 0, 0, '', '')]
    hfiles = harness_closure(cases)
    stale = 'STALE' if max(os.path.getmtime(p) for p in cases + hfiles) > os.path.getmtime(dll) else ''
    try:
        img, syms = convprobe.dll_image(dll, mapf)
    except Exception as e:
        return [(tu, '-', 0, '-', '-', str(e)[:60], 'NOBUILD', 0, 0, '', stale)]
    targets = H.find_targets([src])
    tvas = {int(v, 16) for v, _ in targets}
    # direct callees of every target in our build
    calls = {}
    for v, sub in targets:
        cand = [s for s in syms if sub in s]
        if len(cand) != 1:
            continue
        st = results.get('%#010x' % int(v, 16), '?')
        try:
            fn = img.func(syms[cand[0]])
        except Exception:
            continue
        for i in fn:
            if i.mnemonic in ('call', 'jmp') and i.op_str.startswith('0x'):
                calls.setdefault(int(i.op_str, 16), set()).add((int(v, 16), st))
    rows, done = [], set()
    for p in hfiles:
        if p.endswith('.nogl.cpp'):
            continue    # non-LTCG stubs keep the declared convention by construction
        fdefs = list(iter_defs(p))
        named, defined = file_named_vas(fdefs)
        for dd in fdefs:
            nm = dd['name']
            if re.match(r'(HarnessEntry|Harness_|Call[A-Z_]|Drive)', nm) or nm.split('::')[-1] in KEYWORDS:
                continue
            va, how = standin_va(dd, dvas, names, named, defined)
            if va in tvas:
                continue
            cand = map_candidates(nm, syms)
            if va is None:     # counted only: a harness helper or a stand-in nobody tied to an address
                if (nm, 0) not in done:
                    done.add((nm, 0))
                    # esc352: NONMATCHING targets that call it, so an unattributed stand-in in their path shows
                    ad = sorted({syms[s] for s in cand})
                    cl = calls.get(ad[0], set()) if len(ad) == 1 else set()
                    nmc = sorted(v for v, st in cl if st != 'MATCH')
                    rows.append((tu, nm, 0, '-', '-', '-', 'NOVA', len(nmc), len(cl), ' '.join('%#x' % v for v in nmc),
                                 stale, '%s:%d' % (rel(p), dd['line'])))
                continue
            addrs = sorted({syms[s] for s in cand})
            loc = '%s:%d' % (rel(p), dd['line'])
            key = (nm, va)
            if key in done:
                continue
            done.add(key)
            if not addrs:
                rows.append((tu, nm, va, how, '-', '-', 'INLINED', 0, 0, '', stale, loc))
                continue
            if len(addrs) > 1:
                rows.append((tu, nm, va, how, '-', '-', 'AMBIG', 0, 0, '', stale, loc))
                continue
            a = addrs[0]
            try:
                oc, nc = convprobe.analyse(_OIMG, va), convprobe.analyse(img, a)
            except Exception as e:
                rows.append((tu, nm, va, how, '-', str(e)[:40], 'ERR', 0, 0, '', stale, loc))
                continue
            st_ = conv_status(oc, nc, convprobe, va, cand[0] if len(cand) == 1 else
                              next((s for s in cand if syms[s] == a), None), syms, sig_has_int64(dd))
            cl = calls.get(a, set())
            nmc = sorted(v for v, st in cl if st != 'MATCH')
            rows.append((tu, nm, va, how, convprobe.fmt_conv(oc), convprobe.fmt_conv(nc), st_,
                         len(nmc), len(cl), ' '.join('%#x' % v for v in nmc), stale, loc))
    return rows


def report_conv(args):
    import multiprocessing
    sfuncs, _ = symbols()
    names = {}
    for va, n in sfuncs.items():
        names.setdefault(n, set()).add(va)
        names.setdefault(n.split('::')[-1], set()).add(va)
    for va, (n, tu, a) in src_functions(set()).items():
        if n:
            names.setdefault(n, set()).add(va)
            names.setdefault(n.split('::')[-1], set()).add(va)
    dvas = decl_vas()
    led = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    srcs = [s for s in files('src/**/*.cpp') if not args.tu or args.tu.replace('\\', '/') in rel(s)]
    jobs = [(s, led.get(os.path.relpath(s, os.path.join(ROOT, 'src')), {}).get('results', {}), names, dvas)
            for s in srcs]
    if args.jobs > 1 and len(jobs) > 1:
        with multiprocessing.Pool(args.jobs) as pool:
            res = pool.map(conv_tu, jobs, chunksize=4)
    else:
        res = [conv_tu(j) for j in jobs]
    rows = [r for rs in res for r in rs if r[1] != '-']
    out = args.out or os.path.join(ROOT, 'build', 'reports', 'standinaudit.tsv')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, 'w', encoding='utf-8') as f:
        f.write('tu\tstandin\tva\thow\torig_conv\tbuild_conv\tstatus\tnm_callers\ttarget_callers\tnm_caller_vas\tstale\tdefined\n')
        for r in sorted(rows, key=lambda r: (not r[6].startswith('DIFF'), -r[7], r[0], r[1])):
            f.write('\t'.join(('%#x' % x) if i == 2 else str(x) for i, x in enumerate(r)) + '\n')
    cnt = {}
    for r in rows:
        k = r[6].split(':')[0]
        cnt[k] = cnt.get(k, 0) + 1
    nob = sum(1 for rs in res for r in rs if r[6] == 'NOBUILD')
    stale = sum(1 for r in rows if r[10])
    print('%d TUs (%d without a build), %d stand-ins with a known VA (%d in stale builds): %s -> %s'
          % (len(srcs), nob, len(rows), stale, ' '.join('%s=%d' % kv for kv in sorted(cnt.items())), rel(out)))
    print('(DIFF? = only stack?/stack64: a caller-pop stand-in reading a subset of the slots / one half of a 64-bit '
          'param, usually benign; LIB = library VA outside LTCG with a standard-convention stand-in)')
    diff = [r for r in rows if r[6].startswith('DIFF:') and (r[7] or args.all)]
    print('%d DIFF stand-ins with NONMATCHING callers' % sum(1 for r in diff if r[7]))
    for r in sorted(diff, key=lambda r: -r[7])[:args.top]:
        print('%2d/%-2d %-36s %#08x %-12s %-36s %s\n      orig : %s\n      build: %s'
              % (r[7], r[8], r[1][:36], r[2], r[6][5:], r[0][:36], r[10], r[4], r[5]))


# ----------------------------------------------------------------------------------------------- (4) leaf / calls
# esc184/esc172/esc174: whether a stand-in calls out must agree with the game function. A leaf game function
# with an opaque-call stand-in (g_fp()) makes LTCG assume every global may change (the caller parks globals in
# stack slots instead of re-reading them); a game function that calls with a call-free plain stand-in lets LTCG
# cache globals across a call the game treats as opaque. Static: no builds needed.

def game_shape(md, d, secs, va, size):
    """(calls, gwrites, pwrites, ncalls) of the original function at va: call/tail-jmp-out instructions, direct
    stores to an absolute address (global), stores through a register pointer (out-param/object)."""
    import capstone.x86 as X
    code = read(d, secs, va, size)
    ncall = gw = pw = 0
    for ins in md.disasm(code, va):
        if ins.id == 0:
            continue
        m = ins.mnemonic
        if m == 'call':
            ncall += 1
            continue
        if m == 'jmp' and ins.operands and ins.operands[0].type == X.X86_OP_IMM \
                and not (va <= (ins.operands[0].imm & 0xFFFFFFFF) < va + size):
            ncall += 1
            continue
        if m in ('lea', 'cmp', 'test', 'push', 'nop') or m.startswith('j'):
            continue
        if re.match(r'(rep\w* )?(stos|movs)[bwd]$', m):
            pw += 1
            continue
        ops = ins.operands
        if not ops or ops[0].type != X.X86_OP_MEM or not (ops[0].access & 2):
            continue
        mem = ops[0].mem
        base = ins.reg_name(mem.base) if mem.base else None
        if base in ('esp', 'ebp'):
            continue
        if not mem.base and not mem.index:
            gw += 1
        else:
            pw += 1
    return ncall, gw, pw


FP_DECL = re.compile(r'\(\s*(?:__\w+\s+)?\*\s*(?:const\s+)?(?:volatile\s+)?(\w+)\s*\)\s*\(')
FP_TYPEDEF = re.compile(r'typedef\s+[^;()]*\(\s*(?:__\w+\s+)?\*\s*(\w+)\s*\)\s*\(')
_fp_cache = {}


def fp_names(paths):
    """Names of function-pointer variables declared in the given harness files: `R (*name)(...)` declarators
    (incl. volatile/const, __cdecl) and variables of a typedef'd function-pointer type (esc186: g_mpFp, g_rwHook,
    g_*Clob ... are called as `name(...)`, which looks like a plain call)."""
    out = set()
    for p in paths:
        if p not in _fp_cache:
            s = strip_comments(open(p, encoding='utf-8', errors='replace').read())
            names = set(FP_DECL.findall(s))
            for t in FP_TYPEDEF.findall(s):
                for m in re.finditer(r'\b' + re.escape(t) + r'\s+(?:(?:volatile|const)\s+)*\*?\s*(\w+)\s*[;=\[]', s):
                    names.add(m.group(1))
            _fp_cache[p] = names
        out |= _fp_cache[p]
    return out


def standin_class(body, opat, defined, fpn=frozenset()):
    """opaque-call | asm-clobber | plain | plain-calls for a stand-in body (comments already stripped).
    opaque-call = a call through a function-pointer variable (name declared as `(*name)(...)` or a typedef'd
    pointer in the harness closure `fpn`, or the g_fp*/g_*Clob*/*FnPtr* naming) or a call into a *.nogl.cpp function."""
    if re.search(r'\b(g_fp\w*|g_\w*[Cc]lob\w*|\w*[Ff]n[Pp]tr\w*)\s*\(|\(\s*\*\s*\w+\s*\)\s*\(', body):
        return 'opaque-call'
    names = {c for c in re.findall(r'\b(\w+)\s*\(', body) if c not in KEYWORDS and c not in NONCALL}
    if fpn and names & fpn:
        return 'opaque-call'
    if opat and names & opat:
        return 'opaque-call'   # call into a .nogl.cpp (non-LTCG, external) function
    if re.search(r'\bLEAF_CLOBBER\s*\(\s*\)', body):
        return 'asm-clobber'
    if '__asm' in re.sub(r'if \(0\) \{\s*__asm[^}]*\}', '', body):
        return 'asm-clobber'
    real = [n for n in names if n in defined]
    return 'plain-calls' if real else 'plain'


def report_leaf(args):
    import multiprocessing, capstone
    sfuncs, _ = symbols()
    names = {}
    for va, n in sfuncs.items():
        names.setdefault(n, set()).add(va)
        names.setdefault(n.split('::')[-1], set()).add(va)
    sf = src_functions(set())
    for va, (n, tu, a) in sf.items():
        if n:
            names.setdefault(n, set()).add(va)
            names.setdefault(n.split('::')[-1], set()).add(va)
    dvas = decl_vas()
    led = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    score = {}
    bs = os.path.join(ROOT, 'build', 'reports', 'blockscan.tsv')
    if os.path.exists(bs):
        for r in csv.DictReader(open(bs, newline=''), delimiter='\t'):
            try:
                score[int(r['va'], 16)] = int(r['score'])
            except (ValueError, KeyError):
                pass
    callers_of = {}
    for r in rcsv('calls.csv'):
        callers_of.setdefault(int(r['callee_va'], 16), set()).add(int(r['caller_va'], 16))
    fsize = {int(r['va'], 16): int(r['size']) for r in rcsv('functions.csv') if r['section'] == '.text'}
    d, secs = load_xbe()
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    md.skipdata = True
    H = asm_helpers()
    nogl = set()
    for p in files('harness/**/*.nogl.cpp'):
        nogl |= {dd['name'].split('::')[-1] for dd in iter_defs(p)}
    opat = nogl
    hpat =re.compile(r'\b(' + '|'.join(sorted(H)) + r')\s*\(') if H else None
    srcs = [s for s in files('src/**/*.cpp') if not args.tu or args.tu.replace('\\', '/') in rel(s)]
    rows = {}
    gcache = {}
    for src in srcs:
        cases = tu_case_files(src)
        hfiles = [p for p in harness_closure(cases) if not p.endswith('.nogl.cpp')]
        led_e = led.get(os.path.relpath(src, os.path.join(ROOT, 'src')), {}).get('results', {})
        tvas = {int(v, 16) for v in led_e}
        nm = {v for v in tvas if led_e['%#010x' % v] != 'MATCH'}
        defs = []
        for p in hfiles:
            defs += [(p, dd) for dd in iter_defs(p)]
        defined = {dd['name'].split('::')[-1] for p, dd in defs}
        fpn = fp_names(hfiles)
        fnamed = {}
        for p, dd in defs:
            n = dd['name']
            if re.match(r'(HarnessEntry|Harness_|Call[A-Z_]|Drive)', n) or n.split('::')[-1] in KEYWORDS:
                continue
            if p not in fnamed:
                fnamed[p] = file_named_vas([e for q, e in defs if q == p])
            va, _ = standin_va(dd, dvas, names, *fnamed[p])
            if va is None or va in tvas or va not in fsize:
                continue
            if va not in gcache:
                gcache[va] = game_shape(md, d, secs, va, fsize[va])
            ncall, gw, pw = gcache[va]
            body = dd['body']
            kind = standin_class(body, opat, defined - {n.split('::')[-1]}, fpn)
            if kind == 'plain' and hpat and hpat.search(body):
                kind = 'asm-clobber'
            if va in sf and body.count(';') >= 8 and kind in ('plain', 'plain-calls'):
                kind = 'real-body'
            gcls = 'calls' if ncall else 'leaf'
            wr = ('gwrite' if gw else '') + ('+' if gw and pw else '') + ('ptrwrite' if pw else '') or 'nowrite'
            if not any(lo <= va < hi for lo, hi in LTCG_REGIONS):
                st = 'LIB'      # CRT/XAPI/RW/EA stubs: non-LTCG, rule 8 wants the g_fp clobber and stores
            elif gcls == 'leaf' and kind == 'opaque-call':
                st = 'LEAF-OPAQUE' if wr == 'nowrite' else 'LEAF-OPAQUE-WRITES'
            elif gcls == 'calls' and kind == 'plain':
                st = 'CALLS-PLAIN'
            else:
                st = 'OK'
            cl = sorted(c for c in callers_of.get(va, ()) if c in nm)
            key = (n, va, rel(p))
            e = rows.setdefault(key, {'st': st, 'gcls': gcls, 'wr': wr, 'kind': kind, 'tu': set(), 'cl': set(),
                                      'ncall': ncall, 'line': dd['line']})
            e['tu'].add(rel(src))
            e['cl'].update(cl)
    out = []
    for (n, va, f), e in rows.items():
        best = min((score[c] for c in e['cl'] if c in score), default=None)
        out.append((e['st'], n, va, sfuncs.get(va) or (sf.get(va) or ('',))[0] or '-', e['gcls'], e['ncall'], e['wr'],
                    e['kind'], len(e['cl']), best, ' '.join('%#x' % c for c in sorted(e['cl'])),
                    '%s:%d' % (f, e['line']), ' '.join(sorted(e['tu']))))
    out.sort(key=lambda r: (r[0] in ('OK', 'LIB'),-r[8], r[9] if r[9] is not None else 10**9, r[1]))
    path = args.out or os.path.join(ROOT, 'build', 'reports', 'standinaudit_leaf.tsv')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8') as f:
        f.write('status\tstandin\tva\tgame_name\tgame\tgame_calls\tgame_writes\tstandin_kind\tnm_callers\tbest_score'
                '\tnm_caller_vas\tdefined\ttus\n')
        for r in out:
            f.write('\t'.join(('%#x' % x) if i == 2 else ('-' if x is None else str(x)) for i, x in enumerate(r)) + '\n')
    cnt = {}
    for r in out:
        cnt[r[0]] = cnt.get(r[0], 0) + 1
    print('%d stand-ins with a known VA: %s -> %s' % (len(out), ' '.join('%s=%d' % kv for kv in sorted(cnt.items())),
                                                      rel(path)))
    flagged = [r for r in out if r[0] not in ('OK', 'LIB')]
    print('%d flagged, %d with NONMATCHING callers (sorted by callers, then best caller score)'
          % (len(flagged), sum(1 for r in flagged if r[8])))
    for r in flagged[:args.top]:
        print('%-12s %-30s %#08x %-26s game=%s/%s stand-in=%s  nm=%d best=%s  %s'
              % (r[0], r[1][:30], r[2], r[3][:26], r[4], r[6], r[7], r[8], r[9] if r[9] is not None else '-', r[11]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--asm', action='store_true')
    ap.add_argument('--esc', action='store_true')
    ap.add_argument('--conv', action='store_true', help='stand-in conventions vs the original (esc77), TSV report')
    ap.add_argument('--leaf', action='store_true',
                    help='stand-in call shape vs the game function (leaf/calls), esc184/esc172 -> standinaudit_leaf.tsv')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--top', type=int, default=30)
    ap.add_argument('--out')
    ap.add_argument('--tu')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--rebuild', action='store_true')
    ap.add_argument('--global', dest='glob')
    args = ap.parse_args()
    if args.conv:
        return report_conv(args)
    if args.leaf:
        return report_leaf(args)
    cache = get_cache(args.rebuild)
    if args.glob:
        va = int(args.glob, 16)
        for k, v in sorted(cache['acc'].items(), key=lambda kv: int(kv[0], 16)):
            if va <= int(k, 16) < va + 0x40:
                for site, c in v:
                    print('%s %s from %#x' % (k, c, site))
        return
    if not args.esc:
        report_asm(args, cache, asm_helpers())
    if not args.asm:
        report_esc(args, cache)


if __name__ == '__main__':
    main()

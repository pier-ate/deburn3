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
  python tools/standinaudit.py --tu src/audio/audio_015.cpp   # only harness files of that TU (harness/audio/audio_015.*)
  python tools/standinaudit.py --all              # also list OK rows (written globals, asm-expanding stand-ins)
  python tools/standinaudit.py --global 0x3EC414  # access summary for one data VA (reads/writes/address-taken sites)
  python tools/standinaudit.py --rebuild          # recompute the XBE cache (build/standinaudit_cache.json)

How it decides:
  * "contains asm" = a src/ FUNCTION body with `__asm` or a call to an asm helper (inline functions/macros in
    include/, src/, harness/ whose body has `__asm`, closed over inline/header callers), OR the original bytes
    show an asm signature: x87 transcendental ops (fsin/fcos/fpatan/...), MMX registers, `fld m; fabs; fstp m`
    on one slot, or `movss xmm0,[stack]; maxss/minss xmm0,[m]` (the ClampF shape - VC7.1 never emits
    maxss/minss from C). Byte signatures are heuristics: check the disassembly before acting.
  * A stand-in is a function definition in harness/ tied to a VA by a `0x...` comment on/above its line, or
    by a unique name match (src FUNCTION annotations, config/symbols.csv). It is "plain" when its body has no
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
XBE = os.path.join(ROOT, 'orig', 'default.xbe')
CACHE = os.path.join(ROOT, 'build', 'standinaudit_cache.json')
DATA_LO, DATA_HI = 0x36B7C0, 0x76B940
INIT_HI = 0x3B2360 + 0x6844C        # end of the initialised part of .data; above it is .bss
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
    with open(os.path.join(ROOT, 'build', 'map', name), newline='') as f:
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


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--asm', action='store_true')
    ap.add_argument('--esc', action='store_true')
    ap.add_argument('--tu')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--rebuild', action='store_true')
    ap.add_argument('--global', dest='glob')
    args = ap.parse_args()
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

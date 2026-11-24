"""Switch jump tables and byte index tables, game vs our last harness build. No compile.

usage: python tools/switchcheck.py [tu-substr ..] [--va 0x..] [--nonmatching] [--all-status] [--no-lowprio]
                                   [--out F] [-v]

tools/harness.py masks addresses, so a switch's tables (data MSVC places after the function's code in .text)
are never compared: FlowOptionsResult 0x674A0 kept `case 65` where the game has `case 64` as a harness MATCH
(the byte table 0x67620[64 - 6] = 3, [65 - 6] = default) and froze Crash mode after its totals. This tool
finds every table dispatch `jmp [reg*4 + T]` on both sides, walks back from it for
  - a byte index table `movzx r, byte ptr [s + B]` (VC 7.1's two-level form),
  - the range check `cmp r, N` + `ja default` (or `and r, M`, `jae`),
  - the bias `add r, -k` / `sub r, k` / `dec r` / `inc r` / `lea r, [s - k]`,
  (a bound in a register: `mov edi, N .. cmp r, edi`; a bound set in another block: the byte table is read up
  to the next table of the function or the first byte no dword entry backs, shape marked `?`),
reads the tables (dword table entries = case arms, byte table entries = dword table indices) and maps every
case value to its arm as an INSTRUCTION INDEX of the function (absolute addresses differ). Our indices are
mapped to the game's through the address-masked instruction alignment (identity for a MATCH of equal length).
Two tables that are one table (tail merging, two dispatch sites) are read twice: harmless. A sparse switch
compiled as a compare tree has no table: its case values are compare immediates, which the harness already
compares.

Rows (build/reports/switchcheck.tsv): tu, va, name, status, sw (dispatch number), kind, game shape, our
shape, detail. Kinds for a MATCH (exact instruction identity):
  CASES     case values going to different arms: a wrong case label (0x674A0, 0x722C0, 0x1B43C0) unless the
            arms do the same thing (0x1BDE00: the game's table jumps past the default's `if (event == 1)` tests)
  ARMORDER  CASES whose arms call the same function on both sides (detail `calls game / ours =`): the arm
            blocks sit in another order (0x68C50: case 0x1A/0x1B's bodies; the harness masks the call targets)
  DEFAULT   the default arm differs;  RANGE  same mapping, other bias/bound/form;  UNMAPPED  an arm of ours has
            no game instruction;  COUNT  number of dispatches differs;  UNRES  a table not resolved
for a NONMATCHING function (fuzzy alignment) the case PARTITION is compared first:
  GROUPS    a value shares its arm with other values than in the game (0x76FD0's cases 2/3 that were 3/4;
            0x923F0: ours tail-merged two PollDialog4 arms the game keeps apart)
  SHAPE     same groups, plain dword table vs byte index table;  ARMS?  same groups, arm identities disagree
            through the alignment only (weak: mostly alignment noise)
detail lists `case: game arm / our arm`, an arm written `i<n>@<game address>` (instruction n of the game's
function) or `def` (the default arm); GROUPS rows list `value: game {group} / ours {group}`.

Default scope: harness MATCH functions of build/progress.json; --nonmatching adds `differs` ones; lowprio
TUs (build/lowprio_tus.txt) are included unless --no-lowprio. ~15 s tree-wide.
"""
import difflib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import callsiteaudit as ca  # noqa: E402
import dllcmp  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
import tuscore  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, 'build', 'reports', 'switchcheck.tsv')

_JMP = re.compile(r'^dword ptr \[(\w+)\*4 \+ (0x[0-9a-f]+)\]$')
_BYTE = re.compile(r'^(\w+), byte ptr \[(\w+) \+ (0x[0-9a-f]+)\]$')
_LEA = re.compile(r'^(\w+), \[(\w+) ([+-]) (0x[0-9a-f]+|\d+)\]$')
_REGIMM = re.compile(r'^(\w+), (-?0x[0-9a-f]+|-?\d+)$')
_REGREG = re.compile(r'^(\w+), (\w+)$')
_SUB8 = {'eax': ('ax', 'al', 'ah'), 'ebx': ('bx', 'bl', 'bh'), 'ecx': ('cx', 'cl', 'ch'), 'edx': ('dx', 'dl', 'dh'),
         'esi': ('si',), 'edi': ('di',), 'ebp': ('bp',)}
_NOWRITE = ('cmp', 'test', 'push', 'jmp', 'call', 'nop')
MAX_BACK = 24
MAX_CASES = 1024


def _imm(s):
    return int(s, 0)


def _writes(ins, reg):
    """Does `ins` (probably) write `reg` or a part of it?"""
    m = ins.mnemonic
    if m.startswith('j') or m in _NOWRITE:
        return False
    if m == 'cdq':
        return reg == 'edx'
    first = ins.op_str.split(',')[0].strip()
    names = (reg,) + _SUB8.get(reg, ())
    if m in ('xchg',):
        return any(n in ins.op_str.replace(' ', '').split(',') for n in names)
    return first in names


def _reg_const(ins, k, reg):
    """The constant `reg` holds at instruction k (a `mov reg, imm` before it in straight-line code), or None."""
    for y in reversed(ins[max(0, k - MAX_BACK):k]):
        if y.mnemonic == 'mov':
            c = _REGIMM.match(y.op_str)
            if c and c.group(1) == reg:
                return _imm(c.group(2)) & 0xFFFFFFFF
        if _writes(y, reg) or y.mnemonic.startswith('j') or y.mnemonic in ('call', 'ret'):
            return None
    return None


def dispatches(ins, read):
    """Every table dispatch of a function's instruction list -> list of dicts:
    jmp (index), table, btable, bias, bound (largest index the range check lets through, or None), default
    (address or None), cases {value: arm address}, error (str or None)."""
    out = []
    for j, x in enumerate(ins):
        if x.mnemonic != 'jmp':
            continue
        m = _JMP.match(x.op_str)
        if not m:
            continue
        cur, table = m.group(1), int(m.group(2), 16)
        sw = {'jmp': j, 'table': table, 'btable': None, 'bias': 0, 'bound': None, 'default': None,
              'cases': {}, 'error': None, 'jae': False}
        ja_seen = cmp_seen = False
        for k in range(j - 1, max(-1, j - 1 - MAX_BACK), -1):
            y = ins[k]
            mn, op = y.mnemonic, y.op_str
            if mn == 'movzx' and sw['btable'] is None and not ja_seen:
                b = _BYTE.match(op)
                if b and b.group(1) == cur:
                    sw['btable'], cur = int(b.group(3), 16), b.group(2)
                    continue
            if mn in ('ja', 'jae') and not ja_seen and y.operands and y.operands[0].type == 2:
                ja_seen, sw['default'], sw['jae'] = True, y.operands[0].imm, mn == 'jae'
                continue
            if mn == 'cmp' and ja_seen and not cmp_seen:
                c = _REGIMM.match(op)
                n = None
                if c and c.group(1) == cur:
                    n = _imm(c.group(2)) & 0xFFFFFFFF
                else:
                    r = _REGREG.match(op)       # `mov edi, 0x10 ... cmp ecx, edi` (0x7DBD0, 0x1A4260)
                    if r and r.group(1) == cur:
                        n = _reg_const(ins, k, r.group(2))
                if n is not None:
                    cmp_seen = True
                    sw['bound'] = n - 1 if sw['jae'] else n
                    continue
            if not _writes(y, cur):
                if mn.startswith('j') and not ja_seen and mn != 'jmp':
                    break           # another conditional branch before the range check: stop
                continue
            # an instruction writing the index register: bias, a copy, or the start of the index computation
            if mn in ('add', 'sub'):
                c = _REGIMM.match(op)
                if c and c.group(1) == cur:
                    v = _imm(c.group(2))
                    v = v - (1 << 32) if v >= 1 << 31 else v
                    sw['bias'] += -v if mn == 'add' else v
                    continue
                break
            if mn in ('dec', 'inc') and op == cur:
                sw['bias'] += 1 if mn == 'dec' else -1
                continue
            if mn == 'lea':
                c = _LEA.match(op)
                if c and c.group(1) == cur:
                    v = _imm(c.group(4))
                    sw['bias'] += v if c.group(3) == '-' else -v
                    cur = c.group(2)
                    continue
                break
            if mn == 'and' and not cmp_seen:
                c = _REGIMM.match(op)
                if c and c.group(1) == cur:
                    sw['bound'] = _imm(c.group(2)) & 0xFFFFFFFF
                    cmp_seen = True
                break
            if mn == 'mov':
                c = _REGREG.match(op)
                if c and c.group(1) == cur and c.group(2) in _SUB8:
                    cur = c.group(2)
                    continue
            break
        out.append(sw)
    tables = sorted({s['table'] for s in out} | {s['btable'] for s in out if s['btable'] is not None})
    for sw in out:
        resolve(sw, read, ins, tables)
    return out


def _infer_bytes(sw, read, ins, tables):
    """(esc: the bound sits in a register set in another block, 0x7CF30's `cmp eax, ecx`) the byte table up to
    the next table of the function, stopping at the first byte no dword entry backs (alignment padding)."""
    lo = ins[0].address
    code_end = ins[-1].address + ins[-1].size
    nxt = [t for t in tables if t > sw['table']]
    dlimit = (nxt[0] - sw['table']) // 4 if nxt else MAX_CASES
    ndw = 0
    while ndw < dlimit:
        t = int.from_bytes(read(sw['table'] + 4 * ndw, 4), 'little')
        if not lo <= t < max(code_end, sw['table']):
            break
        ndw += 1
    nb = [t for t in tables if t > sw['btable']]
    blimit = min(nb[0] - sw['btable'] if nb else MAX_CASES, MAX_CASES)
    idx = []
    for b in read(sw['btable'], blimit):
        if b >= ndw:
            break
        idx.append(b)
    return idx


def resolve(sw, read, ins, tables=()):
    """Fill sw['cases'] from the tables."""
    lo = ins[0].address
    code_end = ins[-1].address + ins[-1].size
    try:
        if sw['btable'] is not None:
            if sw['bound'] is None or sw['bound'] >= MAX_CASES:
                idx = _infer_bytes(sw, read, ins, tables)
                if not idx:
                    sw['error'] = 'byte table without a range check'
                    return
                sw['bound'], sw['inferred'] = len(idx) - 1, True
            else:
                idx = list(read(sw['btable'], sw['bound'] + 1))
            n = max(idx) + 1
            arms = [int.from_bytes(read(sw['table'] + 4 * i, 4), 'little') for i in range(n)]
            sw['cases'] = {sw['bias'] + i: arms[b] for i, b in enumerate(idx)}
        else:
            if sw['bound'] is not None and sw['bound'] < MAX_CASES:
                n = sw['bound'] + 1
                arms = [int.from_bytes(read(sw['table'] + 4 * i, 4), 'little') for i in range(n)]
            else:
                arms = []
                while len(arms) < MAX_CASES:
                    t = int.from_bytes(read(sw['table'] + 4 * len(arms), 4), 'little')
                    if not lo <= t < max(code_end, sw['table']):
                        break
                    arms.append(t)
                if not arms:
                    sw['error'] = 'empty table'
                    return
                sw['bound'] = len(arms) - 1
                sw['inferred'] = True
            sw['cases'] = {sw['bias'] + i: a for i, a in enumerate(arms)}
    except (ValueError, IndexError) as e:
        sw['error'] = 'unreadable table: %s' % e


def shape(sw):
    s = '%s[%d..%d]' % ('byte+dword' if sw['btable'] is not None else 'dword', sw['bias'],
                        sw['bias'] + (sw['bound'] if sw['bound'] is not None else -1))
    if sw.get('inferred'):
        s += '?'
    if sw['default'] is None:
        s += ' nodefault'
    return s


def index_map(go, ours, identity):
    """{our instruction index: game instruction index} from the address-masked alignment."""
    if identity:
        return {i: i for i in range(len(ours))}
    a = dllcmp.mask(dllcmp.texts(go))
    b = dllcmp.mask(dllcmp.texts(ours))
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    m = {}
    for blk in sm.get_matching_blocks():
        for t in range(blk.size):
            m[blk.b + t] = blk.a + t
    return m


def _labeller(ins, default, imap=None):
    at = {x.address: i for i, x in enumerate(ins)}

    def label(t):
        if default is not None and t == default:
            return 'def'
        i = at.get(t)
        if i is None:
            return 'x%+#x' % (t - ins[0].address)
        if imap is not None:
            g = imap.get(i)
            return 'i%d' % g if g is not None else '?%d' % i
        return 'i%d' % i
    return label


def arm_call(ins, addr, limit=16):
    """Target of the first direct call in the arm starting at `addr` (None if it reaches a ret/jmp first)."""
    at = {x.address: i for i, x in enumerate(ins)}
    i = at.get(addr)
    if i is None:
        return None
    for x in ins[i:i + limit]:
        if x.mnemonic == 'call' and x.operands and x.operands[0].type == 2:
            return x.operands[0].imm
        if x.mnemonic in ('ret', 'jmp'):
            return None
    return None


def _groups(sw, keys):
    """{value: frozenset of the values sharing its arm} over `keys` (absent values = the default arm)."""
    arm = {v: sw['cases'].get(v, sw['default']) for v in keys}
    arm = {v: ('def' if a == sw['default'] else a) for v, a in arm.items()}
    by = {}
    for v, a in arm.items():
        by.setdefault(a, set()).add(v)
    return {v: frozenset(by[a]) for v, a in arm.items()}, arm


def _fmt_set(s):
    s = sorted(s)
    return ','.join(str(v) for v in s[:8]) + (',..' if len(s) > 8 else '')


def partition_diff(gsw, osw, keys):
    gg, ga = _groups(gsw, keys)
    og, oa = _groups(osw, keys)
    bad = [v for v in keys if gg[v] != og[v]]
    if not bad:
        return ''
    out = []
    for v in bad[:6]:
        out.append('%d: game {%s}%s / ours {%s}%s' % (v, _fmt_set(gg[v]), ' def' if ga[v] == 'def' else '',
                                                      _fmt_set(og[v]), ' def' if oa[v] == 'def' else ''))
    return '; '.join(out) + (' (+%d)' % (len(bad) - 6) if len(bad) > 6 else '')


def compare_sw(gsw, gins, osw, oins, imap, namers=None, exact=True):
    """(kind, detail) for one dispatch pair. `namers` = (game call target -> set of names, our call target ->
    name): a CASES pair whose arms call the same function on both sides is ARMORDER (our arm blocks sit in
    another order: the case -> callee mapping agrees, only the layout differs, as in 0x68C50)."""
    if gsw['error'] or osw['error']:
        return 'UNRES', 'game: %s; ours: %s' % (gsw['error'], osw['error'])
    gl = _labeller(gins, gsw['default'])
    ol = _labeller(oins, osw['default'], imap)
    gname = lambda lab: lab if not lab.startswith('i') else '%s@%#x' % (lab, gins[int(lab[1:])].address)
    rows, unm, sames = [], 0, []
    gd = gl(gsw['default']) if gsw['default'] is not None else None
    od = _labeller(oins, None, imap)(osw['default']) if osw['default'] is not None else None
    gd_n = _labeller(gins, None)(gsw['default']) if gsw['default'] is not None else None
    default_diff = (gd is None) != (od is None) or (gd is not None and gd_n != od)
    keys = sorted(set(gsw['cases']) | set(osw['cases']))
    for v in keys:
        g = gl(gsw['cases'][v]) if v in gsw['cases'] else 'def'
        o = ol(osw['cases'][v]) if v in osw['cases'] else 'def'
        if o.startswith('?'):
            unm += 1
        if g != o and not o.startswith('?'):
            note = ''
            if namers:
                ga = gsw['cases'].get(v, gsw['default'])
                oa = osw['cases'].get(v, osw['default'])
                gc = arm_call(gins, ga) if ga is not None else None
                oc = arm_call(oins, oa) if oa is not None else None
                gn = namers[0](gc) if gc is not None else set()
                on = namers[1](oc) if oc is not None else None
                if gc is not None or oc is not None:
                    same_callee = on is not None and _same_name(gn, on)
                    note = ' (calls %s / %s%s)' % ('|'.join(sorted(gn)) or ('%#x' % gc if gc else '-'), on or '-',
                                                    ' =' if same_callee else '')
                    sames.append(same_callee)
                else:
                    sames.append(False)
            rows.append('%d: %s / %s%s' % (v, gname(g), gname(o) if o.startswith('i') else o, note))
    if not exact:
        # NONMATCHING: the arm identities rest on a fuzzy alignment, so judge the case partition first (which
        # values share an arm, the default being one class): a value in another group is a real lead
        pd = partition_diff(gsw, osw, keys)
        if pd:
            return 'GROUPS', pd
        if (gsw['btable'] is None) != (osw['btable'] is None):
            return 'SHAPE', 'same case groups; table form differs'
        if rows or default_diff or unm:
            return 'ARMS?', ('; '.join(rows) or 'default/unaligned arms only') + ' (same case groups)'
        return 'SAME', ''
    if rows:
        if namers and sames and all(sames):
            return 'ARMORDER', '; '.join(rows)
        return 'CASES', '; '.join(rows)
    if default_diff:
        return 'DEFAULT', 'default game %s / ours %s' % (gname(gd_n) if gd_n else None, gname(od) if od else od)
    if unm:
        return 'UNMAPPED', '%d case(s) with an unaligned arm of ours' % unm
    if (gsw['bias'], gsw['bound'], gsw['btable'] is None) != (osw['bias'], osw['bound'], osw['btable'] is None):
        return 'RANGE', 'same mapping'
    return 'SAME', ''


def check_function(va, gins, gread, oins, oread, identity, namers=None):
    """[(sw number, kind, game shape, our shape, detail)] for one function."""
    gs = dispatches(gins, gread)
    os_ = dispatches(oins, oread) if oins else []
    if not gs and not os_:
        return []
    imap = index_map(gins, oins, identity)
    out = []
    for n in range(max(len(gs), len(os_))):
        if n >= len(gs) or n >= len(os_):
            have = gs[n] if n < len(gs) else os_[n]
            out.append((n, 'COUNT', shape(gs[n]) if n < len(gs) else '-', shape(os_[n]) if n < len(os_) else '-',
                        'game %d dispatch(es), ours %d' % (len(gs), len(os_)) if have else ''))
            continue
        kind, detail = compare_sw(gs[n], gins, os_[n], oins, imap, namers, identity)
        out.append((n, kind, shape(gs[n]), shape(os_[n]), detail))
    return out


_game = {}


def game_reader():
    if 'xbe' not in _game:
        dllcmp.game_insns(0x11000)
    orig = dllcmp._game['xbe']
    return lambda va, n: orig.read_va(va, n)


def dll_reader(tva, text):
    def read(va, n):
        o = va - tva
        if o < 0 or o + n > len(text):
            raise ValueError('va %#x outside .text' % va)
        return text[o:o + n]
    return read


_names = {}


def game_names(va):
    """Names a game code address goes by (symbols.csv, FUNCTION annotations, address comments), plus its
    `Func_<VA>` / `0x<VA>` spellings."""
    if 'm' not in _names:
        import fieldcheck
        _names['m'] = fieldcheck.code_names()
    out = {nm for _d, nm in _names['m'].get(va, ())}
    out |= {'Func_%X' % va, 'Func_%06X' % va}
    return out


def our_name(sym, va):
    """Plain name of one of our call targets (the harness map's symbol at va)."""
    if not sym:
        return None
    import fieldcheck
    return fieldcheck.undecorate(sym) or sym


def _same_name(gn, on):
    if on in gn:
        return True
    last = on.split('::')[-1]
    return any(n.split('::')[-1] == last for n in gn) and last.startswith('Func_')


def game_has_table(gins):
    return any(x.mnemonic == 'jmp' and _JMP.match(x.op_str) for x in gins)


def check_tu(tu, statuses, only_va=None, build_dir=None):
    """Rows for every annotated function of src/<tu> whose harness status is in `statuses` (a dict va -> status;
    None = every annotated function)."""
    rows = []
    gread = game_reader()
    try:
        dll, mapf = dllcmp.locate(build_dir or tuscore.default_dir(tu))
    except FileNotFoundError:
        return [(tu, 0, '', '', '-', 'NOBUILD', '', '', 'no harness build')]
    loaded = None
    for va, deco, name, _nm in ca.annotated(tu):
        if only_va and va not in only_va:
            continue
        st = statuses.get(va) if statuses is not None else 'any'
        if st is None:
            continue
        gins, _ = dllcmp.game_insns(va)
        if not gins or not game_has_table(gins):
            continue
        if loaded is None:
            base, tva, text = harness.pe_text(dll)
            syms = harness.map_symbols(mapf)
            rev = {}
            for s, a in syms.items():
                rev.setdefault(a, s)
            loaded = (tva, text, syms, sorted(set(syms.values())), rev)
        tva, text, syms, starts, rev = loaded
        namers = (game_names, lambda a, rev=rev: our_name(rev.get(a), a))
        c = tuscore.candidates(syms, deco, name)
        if len(c) != 1:
            rows.append((tu, va, name, st, '-', 'UNRES', '', '', '%d map symbols' % len(c)))
            continue
        v = syms[c[0]]
        oins = harness.func_insns(text[v - tva:], v, next((s for s in starts if s > v), None))
        identity = st == 'MATCH' and len(oins) == len(gins)
        for n, kind, gsh, osh, detail in check_function(va, gins, gread, oins, dll_reader(tva, text), identity,
                                                        namers):
            rows.append((tu, va, name, st, n, kind, gsh, osh, detail))
    return rows


def load_statuses():
    import json
    with open(os.path.join(ROOT, 'build', 'progress.json'), encoding='utf-8') as f:
        files = json.load(f)['files']
    out = {}
    for tu, rec in files.items():
        out[tu.replace('\\', '/')] = {int(k, 16): s for k, s in (rec.get('results') or {}).items()}
    return out


def lowprio():
    p = os.path.join(ROOT, 'build', 'lowprio_tus.txt')
    if not os.path.exists(p):
        return set()
    return {ln.strip().replace('\\', '/') for ln in open(p, encoding='utf-8') if ln.strip() and not ln.startswith('#')}


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    opts = {'--out': OUT}
    only_va = set()
    for flag in ('--out', '--va'):
        while flag in argv:
            i = argv.index(flag)
            if flag == '--va':
                only_va.add(int(argv[i + 1], 16))
            else:
                opts[flag] = argv[i + 1]
            del argv[i:i + 2]
    verbose = '-v' in argv
    want = {'MATCH'}
    if '--nonmatching' in argv:
        want.add('differs')
    allstat = '--all-status' in argv
    nolow = '--no-lowprio' in argv
    subs = [a for a in argv if not a.startswith('-')]
    st = load_statuses()
    low = lowprio() if nolow else set()
    rows = []
    for tu in sorted(st):
        if subs and not any(s.replace('\\', '/') in tu for s in subs):
            continue
        if nolow and any(tu.startswith(x) or x in tu for x in low):
            continue
        sel = {va: s for va, s in st[tu].items() if allstat or s in want}
        if only_va:
            sel = {va: s for va, s in sel.items() if va in only_va}
        if not sel:
            continue
        rows += check_tu(tu, sel, only_va or None)
    os.makedirs(os.path.dirname(os.path.abspath(opts['--out'])), exist_ok=True)
    with open(opts['--out'], 'w', encoding='utf-8') as f:
        f.write('tu\tva\tname\tstatus\tsw\tkind\tgame\tours\tdetail\n')
        for r in rows:
            f.write('%s\t0x%X\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8]))
    counts = {}
    for r in rows:
        counts[r[5]] = counts.get(r[5], 0) + 1
    for r in rows:
        if r[5] != 'SAME' or verbose:
            print('%-8s 0x%X %-9s sw%s %s | %s | %s  %s  [%s]' % (r[5], r[1], r[3], r[4], r[6], r[7], r[8], r[2], r[0]))
    print('dispatches: %s -> %s' % (', '.join('%s %d' % kv for kv in sorted(counts.items())), opts['--out']))
    return rows


if __name__ == '__main__':
    main()

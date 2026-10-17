"""Find NONMATCHING functions at risk of single-call-site specialisation (docs/research/ltcg-matching.md,
"callsiteaudit.py (single-call-site specialisation)").

Under /GL + /LTCG a function with exactly one call site in the whole program is specialised to that site: constant
stack arguments are copied into the callee, the prologue schedule changes, and so on. If the game calls a function
from several sites but our harness build (the TU's src file + its harness/<tu>.drv.cpp and harness/<tu>.*.cpp)
calls it from only one, the callee can never match until the driver calls it from two or more noinline helpers
with different arguments (esc154: 0xCB470 Setup, the game has 3-4 sites, the driver had 1; score 28 -> MATCH).

For every `// FUNCTION: 0x<va>` in src/ that is not a MATCH in build/progress.json (annotated NONMATCHING, or
'differs'):
  game sites   direct calls to the VA in the original (build/map/calls.csv, same set as xbedis.py --callers),
               plus whether the sites pass different constants: the push-immediates and `mov reg, imm` that
               precede each call (decoded backwards to the previous call/jmp/ret). 'diff' = some argument is a
               different immediate (or immediate vs. non-immediate) at two sites, 'same' = identical constant
               setup, 'none' = no immediates seen.
  our sites    E8/E9 targets to the function in the last built harness DLL (build/harness/src__<tu>/case.dll,
               symbol from case.map: the post-inlining truth, which is what LTCG's single-site test sees). If
               the DLL or the symbol is missing/ambiguous, a text count of call expressions in the TU's files is
               used instead (column `via` = txt; over-counts same-named methods of other classes).
Rows are reported where game sites >= 2 and our sites <= 1 (0 = inlined into its caller, or only the
HarnessEntry call). Output: build/reports/callsiteaudit.tsv, sorted by NONMATCHING score (build/reports/
scores.tsv, lowest = nearest miss first; unscored last).

usage:
  python tools/callsiteaudit.py                    # tree-wide, ~20 s
  python tools/callsiteaudit.py --tu frontend/widgets/C_vt_003AB5B0   # one TU (substring of the src path)
  python tools/callsiteaudit.py --text             # force text counting (no DLLs)
  python tools/callsiteaudit.py --override harness/x/y.drv.cpp=C:/path/old.cpp   # count against other file contents
  python tools/callsiteaudit.py --va 0xcb470 --tu widgets/C_vt_003AB5B0 --all   # force-check a MATCHing function
  python tools/callsiteaudit.py --all              # also list functions that are not at risk
"""
import argparse, collections, csv, glob, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import standinaudit as sa   # strip_comments, DEF_RE, load_xbe/read (no side effects on import)

ROOT = sa.ROOT
OUT = os.path.join(ROOT, 'build', 'reports', 'callsiteaudit.tsv')
ANN = re.compile(r'// FUNCTION: 0x([0-9A-Fa-f]+)[ \t]*([^\n]*)')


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
    def __init__(self, tu):
        d = os.path.join(ROOT, 'build', 'harness', 'src__' + os.path.splitext(tu)[0].replace('/', '__'))
        self.ok = False
        self.stale = False
        dll, mapf = os.path.join(d, 'case.dll'), os.path.join(d, 'case.map')
        if not (os.path.exists(dll) and os.path.exists(mapf)):
            return
        self.tva, text = pe_text(dll)
        self.syms = map_symbols(mapf)
        self.targets = collections.Counter()
        for m in re.finditer(rb'[\xe8\xe9]', text):
            i = m.start()
            if i + 5 > len(text):
                continue
            self.targets[self.tva + i + 5 + struct.unpack_from('<i', text, i + 1)[0]] += 1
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


# ------------------------------------------------------------------------------------------ game side
class Game:
    def __init__(self):
        import capstone
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.cs.detail = True
        self.d, self.secs = sa.load_xbe()
        self.sites = collections.defaultdict(list)
        with open(os.path.join(ROOT, 'build', 'map', 'calls.csv'), newline='') as f:
            for r in csv.DictReader(f):
                self.sites[int(r['callee_va'], 16)].append((int(r['site_va'], 16), int(r['caller_va'], 16)))

    def args(self, site):
        """Argument setup immediately before the call at `site`: list of tokens ('push', imm|None) / ('reg', r, imm)."""
        code = sa.read(self.d, self.secs, site - 96, 96)
        if len(code) < 96:
            return []
        best = None
        for start in range(0, 40):
            ins = list(self.cs.disasm(code[start:], site - 96 + start))
            if ins and ins[-1].address + ins[-1].size == site and sum(
                    1 for i in ins if i.mnemonic in ('int3',) or i.id == 0) == 0:
                best = ins
                break
        if not best:
            return []
        toks = []
        for i in reversed(best):
            if i.mnemonic in ('call', 'ret', 'jmp', 'retn') or i.mnemonic.startswith('j'):
                break
            ops = i.op_str
            if i.mnemonic == 'push':
                m = re.fullmatch(r'(0x[0-9a-f]+|\d+)', ops)
                toks.append(('push', int(m.group(1), 0) if m else None))
            elif i.mnemonic == 'mov':
                m = re.fullmatch(r'(e[a-d]x|e[sd]i|ebp), (0x[0-9a-f]+|\d+)', ops)
                if m:
                    toks.append(('reg', m.group(1), int(m.group(2), 0)))
            elif i.mnemonic == 'xor':
                m = re.fullmatch(r'(e\w\w), (e\w\w)', ops)
                if m and m.group(1) == m.group(2):
                    toks.append(('reg', m.group(1), 0))
        toks.reverse()
        return toks

    def verdict(self, va):
        sigs = [self.args(s) for s, c in self.sites[va]]
        pushes = [tuple(t[1] for t in s if t[0] == 'push') for s in sigs]
        regs = [tuple(sorted((t[1], t[2]) for t in s if t[0] == 'reg')) for s in sigs]
        if not any(any(v is not None for v in p) for p in pushes) and not any(regs):
            return 'none'
        return 'same' if len(set(pushes)) == 1 and len(set(regs)) == 1 else 'diff'


# ------------------------------------------------------------------------------------------ main
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tu', help='only src TUs whose path contains this')
    ap.add_argument('--text', action='store_true', help='force text counting')
    ap.add_argument('--all', action='store_true', help='list every NONMATCHING function, not only the at-risk ones')
    ap.add_argument('--override', action='append', default=[], metavar='REL=FILE',
                    help='count against FILE instead of REL (implies --text), e.g. an old driver from git show')
    ap.add_argument('--va', action='append', default=[], type=lambda s: int(s, 16),
                    help='also check this function even if it MATCHes (validation)')
    ap.add_argument('--top', type=int, default=15, help='rows printed on stdout (default 15)')
    a = ap.parse_args()
    over = {k.replace('\\', '/'): v for k, v in (o.split('=', 1) for o in a.override)}
    force_text = a.text or bool(over)

    prog = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    score = {}
    sp = os.path.join(ROOT, 'build', 'reports', 'scores.tsv')
    if os.path.exists(sp):
        for r in csv.DictReader(open(sp), delimiter='\t'):
            score[int(r['va'], 16)] = int(r['score'])
    game = Game()
    rows, nfn = [], 0
    for k, ent in sorted(prog.items()):
        tu = k.replace('\\', '/')
        if a.tu and a.tu not in tu:
            continue
        res = {int(v, 16): st for v, st in ent.get('results', {}).items()}
        if not os.path.exists(os.path.join(ROOT, 'src', tu)):
            continue
        ann = [x for x in annotated(tu) if x[0] in a.va or
               (res.get(x[0]) != 'MATCH' and (x[3] or res.get(x[0]) is not None))]
        # only functions with >= 2 game sites need our count
        ann = [x for x in ann if len(game.sites.get(x[0], ())) >= 2 or a.all]
        if not ann:
            continue
        dll = None if force_text else Dll(tu)
        ftext = None
        for va, deco, name, nm in ann:
            nfn += 1
            gs = len(game.sites.get(va, ()))
            ours, via = None, 'dll'
            if dll and dll.ok:
                ours, sym = dll.count(deco, name)
                if ours is None:
                    via = 'txt(%s)' % sym
                elif dll.stale:
                    via = 'dll-stale'
            else:
                via = 'txt'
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
            if risk or a.all:
                rows.append({'va': '%#x' % va, 'name': name, 'tu': tu, 'score': score.get(va, ''), 'game_sites': gs,
                             'our_sites': ours, 'via': via, 'game_args': game.verdict(va) if gs >= 2 else '-',
                             'at_risk': 'YES' if risk else '', 'game_callers': ' '.join(
                                 '%#x' % s for s, c in sorted(game.sites.get(va, ()))[:6])})
    rows.sort(key=lambda r: (r['score'] == '', r['score'] if r['score'] != '' else 0, int(r['va'], 16)))
    cols = ['va', 'name', 'tu', 'score', 'game_sites', 'our_sites', 'via', 'game_args', 'at_risk', 'game_callers']
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, 'w', newline='') as f:
        w = csv.writer(f, delimiter='\t')
        w.writerow(cols)
        for r in rows:
            w.writerow([r[c] for c in cols])
    risk = [r for r in rows if r['at_risk']]
    print('%d NONMATCHING functions with >= 2 game call sites checked; %d at risk (our build has <= 1 site); '
          '%d of those with differing constant args' % (nfn, len(risk), sum(1 for r in risk if r['game_args'] == 'diff')))
    print('\t'.join(cols[:9]))
    for r in (rows if a.all else risk)[:a.top]:
        print('\t'.join(str(r[c]) for c in cols[:9]))
    print('full table: %s' % os.path.relpath(OUT, ROOT).replace('\\', '/'))


if __name__ == '__main__':
    main()

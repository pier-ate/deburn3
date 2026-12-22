"""(h3s) Test whether a harness callee needs its pointer pins: CONV_STACK(p) & co. on a pointer or reference parameter
make the callers' locals escape (ltcg-matching.md, h3d rule 1; tools/ptrescape.py lists them as PINNED-OURS).

For each callee body named in a ptrescape.tsv row it builds the TU in a scratch overlay (build/pinprune/<tu>/: copies of
the TU's src and harness files, the repo files are not touched) and scores every function of the TU:
  drop    the pointer pins of that body removed
  single  one build per pin when the body has several (0x156D50: dropping CText3D::Draw's four pins scored worse, dropping
          only CONV_STACK(view) gave the MATCH)
  export  drop, plus `/EXPORT:<symbol>`: LTCG keeps an exported function's declared convention (all parameters on
          the stack), so a stand-in that needed the pins only for its stack arguments keeps them without an escape
  real    the stand-in's definition replaced by the text of the matching src/ body (compile errors = types or helpers
          missing in the harness file: link the body by hand if the lead is worth it)
Verdicts: GAIN / BETTER / MIXED (some better, some worse) / WORSE / SAME / LOSS (a MATCH lost) / FAIL.

usage: python tools/pinprune.py [--tu S ..] [--va 0x<callee> ..] [--exclude S ..] [--kinds drop,single,export,real]
                                [--jobs 2] [--escapes] [--timeout 6000] [--list] [--keep]
--escapes also tries `real` on ESCAPES-OURS rows (stand-ins that store the pointer).
Run tools/ptrescape.py first. Appends to build/reports/pinprune.tsv after every body; ~5-15 s per variant.
"""
import argparse
import csv
import os
import re
import shutil
import sys
import time
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness  # noqa: E402
import progress  # noqa: E402
import ptrescape as PE  # noqa: E402
import standinaudit as SA  # noqa: E402
import tsweep  # noqa: E402

ROOT = harness.ROOT
FLAGS = progress.FLAGS
AT = re.compile(r'@((?:src|harness|include)/[^\s@]+?):(\d+)')


def body_span(raw, line):
    """(definition start, brace open, brace close) of the function whose name is on `line` (1-based)."""
    s = SA.strip_comments(raw)
    for m in SA.DEF_RE.finditer(s):
        if raw.count('\n', 0, m.start()) + 1 == line and m.group(1).split('::')[-1] not in SA.KEYWORDS:
            o = m.end() - 1
            start = max(s.rfind(';', 0, m.start()), s.rfind('}', 0, m.start()), s.rfind('{', 0, m.start())) + 1
            # a preprocessor line between the previous statement and the definition is not part of it
            for p in re.finditer(r'^[ \t]*#[^\n]*\n', s[start:m.start()], re.M):
                start = start + p.end()
                break
            return start, o, SA.match_brace(s, o)
    return None


def drop_pins(raw, line, pins):
    """raw with the named pins (`STACK(p)`, `STACK_THIS`) of the body at `line` blanked."""
    sp = body_span(raw, line)
    if not sp:
        return None
    _, o, c = sp
    body = raw[o:c + 1]
    for p in pins:
        kind, arg = re.match(r'(\w+)(?:\((\w+)\))?', p).groups()
        body = re.sub(r'\bCONV_%s\s*\(\s*%s\s*\)\s*;?' % (kind, arg or ''), '', body)
    return raw[:o] + body + raw[c + 1:]


def real_definition(va, tu):
    """Text of the src/ definition annotated `// FUNCTION: va` in src/<tu>, comments kept, or None."""
    raw = open(os.path.join(ROOT, 'src', tu), encoding='utf-8', errors='replace').read()
    m = re.search(r'//\s*FUNCTION:\s*0x0*%X\b[^\n]*\n' % va, raw, re.I)
    if not m:
        return None
    s = SA.strip_comments(raw)
    d = SA.DEF_RE.search(s, m.end())
    if not d:
        return None
    return raw[m.end():SA.match_brace(s, d.end() - 1) + 1]


def bodies(row, escapes):
    """[(file, line, pins, symbol or None)] of the callee bodies a ptrescape row names."""
    out = []
    f, _, ln = row['our_body'].rpartition(':')
    own = [t for t in row['pins'].split(' ') if t != '-' and '@' not in t]
    if f and (own or escapes):
        out.append((f, int(ln), sorted({p for t in own for p in t.split(',')}), row['our_symbol']))
    for t in row['pins'].split(' '):
        m = AT.search(t)
        if m:
            out.append((m.group(1), int(m.group(2)), t[:m.start()].split(','), None))
    return out


def verdict(base, r):
    gained = [v for v, s in r.items() if s == 0 and base.get(v) != 0]
    lost = [v for v, s in base.items() if s == 0 and r.get(v) != 0]
    better = [v for v, s in r.items() if s and base.get(v) and s < base[v]]
    worse = [v for v, s in r.items() if s and base.get(v) and s > base[v]]
    name = 'LOSS' if lost else 'GAIN' if gained else 'MIXED' if better and worse else 'BETTER' if better \
        else 'WORSE' if worse else 'SAME'
    fmt = ' '.join('%#x:%s->%s' % (v, base[v], r.get(v)) for v in sorted(set(gained + lost + better + worse)))
    return name, fmt


class Tu:
    """One TU's overlay, base objects and base scores."""

    def __init__(self, tu, scorer):
        self.tu, self.scorer = tu, scorer
        _, cases = progress.tu_files(os.path.join(ROOT, 'src', tu.replace('/', os.sep)))
        self.cases = [os.path.normpath(os.path.abspath(c)) for c in cases]
        self.targets = harness.find_targets(self.cases)
        self.root = os.path.join(ROOT, 'build', 'pinprune', tu[:-4].replace('/', '__'))
        shutil.rmtree(self.root, ignore_errors=True)
        pins = PE.Pins()
        self.deps = {c: [p for p in pins.closure([c]) if not PE.rel(p).startswith('include/')] for c in self.cases}
        self.files = sorted({p for d in self.deps.values() for p in d})
        self.lflags = tsweep.link_extra(self.cases, 'drv', 20, [])
        self.base_dir = os.path.join(self.root, 'base')
        os.makedirs(self.base_dir)
        self.overlay(self.base_dir)
        self.objs = [self.compile(self.base_dir, c) for c in self.cases]
        self.support = harness.build_support(self.base_dir)
        self.base, _ = self.link(self.base_dir, self.objs)

    def overlay(self, d, changed=None):
        for p in self.files:
            q = os.path.join(d, 'tree', PE.rel(p))
            os.makedirs(os.path.dirname(q), exist_ok=True)
            if changed and p in changed:
                with open(q, 'w', encoding='utf-8') as f:
                    f.write(changed[p])
            else:
                shutil.copyfile(p, q)

    def compile(self, d, case):
        i = self.cases.index(case)
        t = os.path.join(d, 'tree')
        fl = FLAGS.replace('/GL', '') if '.nogl.' in os.path.basename(case) else FLAGS
        return harness.compile_obj(os.path.join(t, PE.rel(case)), fl, os.path.join(d, 'case%d.obj' % i),
                                   extra_includes=(os.path.join(t, 'harness'), os.path.join(t, 'src')))

    def link(self, d, objs, extra=()):
        dll, mapf = harness.link_dll(objs, self.support, FLAGS, d, self.lflags + list(extra))
        return self.scorer.score_dll(dll, mapf, self.targets), harness.map_symbols(mapf)

    def variant(self, tag, path, text, extra=(), need=None):
        """(scores, error)"""
        d = os.path.join(self.root, tag)
        try:
            self.overlay(d, {path: text})
            objs = [self.compile(d, c) if path in self.deps[c] else o for c, o in zip(self.cases, self.objs)]
            r, syms = self.link(d, objs, extra)
            if need and need not in syms:
                return None, 'symbol gone (inlined, or another signature)'
            return r, ''
        except harness.BuildError as e:
            err = [x for x in str(e).splitlines() if 'error' in x]
            return None, (err or ['?'])[0].split('error')[-1].strip()[:110]
        finally:
            shutil.rmtree(d, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tu', nargs='*', default=[])
    ap.add_argument('--va', nargs='*', default=[], help='callee addresses')
    ap.add_argument('--exclude', nargs='*', default=[])
    ap.add_argument('--kinds', default='drop,single,export,real')
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--escapes', action='store_true')
    ap.add_argument('--timeout', type=int, default=6000)
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--keep', action='store_true')
    ap.add_argument('--tsv', default=os.path.join(ROOT, 'build', 'reports', 'ptrescape.tsv'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'reports', 'pinprune.tsv'))
    a = ap.parse_args()
    t0, kinds, vas = time.time(), a.kinds.split(','), {int(v, 0) for v in a.va}
    work = {}
    for row in csv.DictReader(open(a.tsv, encoding='utf-8'), delimiter='\t'):
        if row['status'] not in ('PINNED-OURS', 'ESCAPES-OURS') or vas and int(row['callee'], 0) not in vas:
            continue
        if a.tu and not any(t in row['tu'] for t in a.tu) or any(x in row['tu'] for x in a.exclude):
            continue
        esc = a.escapes and row['status'] == 'ESCAPES-OURS'
        for f, ln, pins, sym in bodies(row, esc):
            work.setdefault(row['tu'], {}).setdefault((f, ln), (pins, sym, row))
    if a.list:
        for tu, w in work.items():
            for (f, ln), (pins, sym, row) in w.items():
                print(tu, row['callee'], '%s:%d' % (f, ln), ','.join(pins), row['nm_caller_vas'])
        return
    scorer = tsweep.Scorer()
    new = not os.path.exists(a.out)
    with open(a.out, 'a', encoding='utf-8') as out:
        if new:
            out.write('verdict\tkind\ttu\tcallee\tcallee_name\tbody\tpins\tchanges\n')
        for tu, w in work.items():
            if time.time() - t0 > a.timeout:
                print('timeout: stopped before', tu)
                break
            try:
                T = Tu(tu, scorer)
            except (harness.BuildError, SystemExit) as e:
                print('%s: base build failed: %s' % (tu, str(e)[-200:]))
                continue
            jobs = []
            for (f, ln), (pins, sym, row) in w.items():
                path = os.path.normpath(os.path.join(ROOT, f))
                raw = open(path, encoding='utf-8', errors='replace').read()
                if path not in T.files:
                    continue
                if not body_span(raw, ln):
                    print('%s: no body at %s:%d, edited since ptrescape.py ran: skipped' % (tu, f, ln))
                    continue
                dropped = drop_pins(raw, ln, pins) if pins else None
                for k in kinds:
                    text, extra, need = None, (), None
                    if k == 'single' and len(pins) > 1:
                        for p in pins:
                            jobs.append((k, f, ln, [p], row, path, drop_pins(raw, ln, [p]), (), None))
                    elif k == 'drop':
                        text = dropped
                    elif k == 'export' and sym and sym.startswith('?'):
                        text, extra = dropped, ('/EXPORT:' + sym,)
                    elif k == 'real' and sym and f.startswith('harness/') and row['real_body'].startswith('MATCH ') \
                            and '(linked)' not in row['real_body']:
                        real = real_definition(int(row['callee'], 0), row['real_body'].split()[1])
                        sp = body_span(raw, ln)
                        if real and sp:
                            text, need = raw[:sp[0]] + '\n' + real + raw[sp[2] + 1:], sym
                    if text is not None:
                        jobs.append((k, f, ln, pins, row, path, text, extra, need))

            def one(j):
                n, (k, f, ln, pins, row, path, text, extra, need) = j
                r, err = T.variant('v%d' % n, path, text, extra, need)
                if k == 'real' and r is None and 'symbol gone' not in err:
                    # once more with the #includes of the TU the body comes from
                    src = open(os.path.join(ROOT, 'src', row['real_body'].split()[1]), encoding='utf-8',
                               errors='replace').read()
                    incs = '\n'.join(m.group(0).strip() for m in PE.INC_RE.finditer(src))
                    r, err2 = T.variant('w%d' % n, path, incs + '\n' + text, extra, need)
                    k, err = ('real+inc', err2) if r else (k, err)
                v, ch = verdict(T.base, r) if r else ('FAIL', err)
                return v, k, tu, row['callee'], row['callee_name'], '%s:%d' % (f, ln), ','.join(pins) or '-', ch
            with ThreadPoolExecutor(a.jobs) as ex:
                for res in ex.map(one, enumerate(jobs)):
                    out.write('\t'.join(res) + '\n')
                    out.flush()
                    print(*res, flush=True)
            if not a.keep:
                shutil.rmtree(T.root, ignore_errors=True)
    print('done %d s' % (time.time() - t0))


if __name__ == '__main__':
    main()

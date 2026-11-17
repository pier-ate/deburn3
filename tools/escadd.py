"""(esc689) Missing-escape probe: the reverse of tools/escprune.py.

usage: python tools/escadd.py <tu-substr | 0x<va>> .. [--each] [--only NAME,..] [--skip NAME,..] [--keep]
                              [--all-symbols] [--timeout 240] [--out build/reports/escadd.tsv]

(esc690) Symbols already listed in an escape array of the TU's case files or their harness headers are skipped
(--all-symbols keeps them), and an all-at-once build whose link fails on `_escadd_N` aliases (the target is
itself an alias or a folded constant) is retried without them (NOLINK rows).

The whole-program link exports (escapes) nearly every game global; a harness driver escapes only what somebody
listed. A global that escapes in the game but not in the harness lets LTCG hoist its loads, forward stores and
schedule copies differently (CB3HUDCrashStyle::SetLabel 0x4F520: 11 -> MATCH with g_hudManager / g_textBank
escaped; ltcg-matching.md "esc689"). This tool measures it without touching harness/:

1. takes the TU's last harness build (build/harness/src__<tu>/case.map) and lists the public data symbols its
   case objects define (`?name@@3..`),
2. builds the TU again in build/escadd/<tu>/ from a copy of the src file (so the output directory is its own and
   progress.py's build stays as it was) plus one extra case file that takes the address of every such symbol
   through linker aliases (`/alternatename:_escadd_N=<decorated>`, no declarations needed),
3. scores every annotated function before/after with tools/tuscore.py: GAIN / LOST / better / worse rows.

--each builds once per symbol and prints only the symbols that move a score (~10-20 s each): use it when the
all-at-once build has gains and losses, or to find the one that matters. --only / --skip filter the symbols by
undecorated name. A TU whose driver is `// HARNESS-ORDER: drv-first` is skipped (its output dir follows the driver).

Act on a GAIN by adding the named globals to the driver's `void *volatile harness_escape[]` (or a stand-in
file), then `progress.py <tu>.cpp`; keep with no MATCH lost. Escaping is not always right: a global the game
never takes the address of must stay unescaped (RULES.md "Aliasing and escape").
"""
import glob
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
DATA = re.compile(r'^\?([A-Za-z_]\w*)@@3')


def find_tus(args):
    out = []
    srcs = sorted(glob.glob(os.path.join(ROOT, 'src', '**', '*.cpp'), recursive=True))
    for a in args:
        if a.lower().startswith('0x'):
            pat = re.compile(r'^// FUNCTION: 0x0*%x\b' % int(a, 16), re.I | re.M)
            hit = [s for s in srcs if pat.search(open(s, encoding='utf-8', errors='replace').read())]
        else:
            hit = [s for s in srcs if a.replace('\\', '/') in s.replace('\\', '/')]
        for s in hit:
            if s not in out and '_variant_' not in s:
                out.append(s)
    return out


def harness_files(src):
    rel = os.path.relpath(src, os.path.join(ROOT, 'src'))
    base = os.path.join(ROOT, 'harness', os.path.splitext(rel)[0])
    extras = sorted(glob.glob(base + '.*.cpp'))
    drv = base + '.drv.cpp'
    rest = [e for e in extras if e != drv]
    if not os.path.exists(drv):
        return rel, None, rest
    return rel, drv, rest


def data_symbols(mapfile):
    """Public data symbols (decorated, undecorated) defined by case objects."""
    out = []
    for line in open(mapfile, errors='replace').read().splitlines():
        if line.strip().startswith('Static symbols'):
            break
        p = line.split()
        if len(p) < 4 or not re.fullmatch(r'[0-9a-fA-F]{8}', p[2]):
            continue
        m = DATA.match(p[1])
        if m and re.fullmatch(r'case\d*\.obj', p[-1]) and 'harness_escape' not in p[1] and 'escadd' not in p[1]:
            out.append((p[1], m.group(1)))
    return out


ESC_ARRAY = re.compile(r'\bvoid\s*\*\s*(?:const\s+)?volatile\s+\w+\s*(?:\[[^\]]*\])?\s*=\s*(\{[^}]*\}|[^;{]+);')
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


def escaped_names(files):
    """(esc690) Identifiers already listed in an escape array (`void *volatile X[] = {..}` / `= &g;`, any name) of
    the case files and of the harness headers they include: escaping those again cannot move anything."""
    names, seen, todo = set(), set(), list(files)
    hroot = os.path.join(ROOT, 'harness')
    while todo:
        f = os.path.normpath(todo.pop())
        if f in seen or not os.path.isfile(f):
            continue
        seen.add(f)
        text = open(f, encoding='utf-8', errors='replace').read()
        text = re.sub(r'//[^\n]*', '', text)
        for m in ESC_ARRAY.finditer(text):
            names.update(re.findall(r'[A-Za-z_]\w*', m.group(1)))
        for inc in INCLUDE.findall(text):
            for base in (os.path.dirname(f), hroot):
                p = os.path.normpath(os.path.join(base, inc))
                if p.startswith(hroot) and os.path.isfile(p):
                    todo.append(p)
    return names


def failed_aliases(text):
    """(esc690) Indices of the `_escadd_N` aliases a failed link names (an alias target that is itself an alias
    or a folded constant cannot be resolved)."""
    lines = [ln for ln in text.splitlines() if 'unresolved external' in ln]
    return sorted({int(n) for ln in lines for n in re.findall(r'\bescadd_(\d+)\b|_escadd_(\d+)\b', ln) for n in n if n})


def write_case(path, syms):
    lines = ['// generated by tools/escadd.py: takes the address of harness globals through linker aliases']
    for i, (dec, _) in enumerate(syms):
        lines.append('#pragma comment(linker, "/alternatename:_escadd_%d=%s")' % (i, dec))
        lines.append('extern "C" char escadd_%d;' % i)
    lines.append('extern "C" void *volatile g_escaddList[] = { %s };'
                 % ', '.join('&escadd_%d' % i for i in range(len(syms))))
    lines.append('#pragma comment(linker, "/INCLUDE:_g_escaddList")')
    open(path, 'w').write('\n'.join(lines) + '\n')


def tuscore(args, timeout=120):
    r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'tuscore.py')] + args, cwd=ROOT,
                       capture_output=True, text=True, timeout=timeout)
    return r.stdout


def build(files, timeout):
    try:
        r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'harness.py'), *files, '--flags', FLAGS,
                            '--no-conv', '--no-datacheck'], cwd=ROOT, capture_output=True, text=True,
                           timeout=timeout)
    except subprocess.TimeoutExpired:
        return 'timeout'
    if 'error' in (r.stdout + r.stderr).lower() and 'matched' not in r.stdout:
        build.last_output = r.stdout + r.stderr
        return (r.stdout + r.stderr).strip().splitlines()[-1][:200]
    return None


build.last_output = ''


def changes(text):
    return [ln for ln in text.splitlines() if re.match(r'(GAIN|LOST|better|worse)\b', ln.strip())]


def main():
    argv = sys.argv[1:]
    opt = {'--timeout': '240', '--out': os.path.join('build', 'reports', 'escadd.tsv'), '--only': '', '--skip': ''}
    for k in list(opt):
        if k in argv:
            i = argv.index(k)
            opt[k] = argv[i + 1]
            del argv[i:i + 2]
    each = '--each' in argv
    keep = '--keep' in argv
    all_syms = '--all-symbols' in argv
    argv = [a for a in argv if not a.startswith('--')]
    if not argv:
        sys.exit(__doc__)
    timeout = int(opt['--timeout'])
    only = set(filter(None, opt['--only'].split(',')))
    skip = set(filter(None, opt['--skip'].split(',')))
    rows = []
    for src in find_tus(argv):
        rel, drv, rest = harness_files(src)
        tu = os.path.splitext(rel)[0].replace('\\', '/')
        if drv is None:
            continue
        if '// HARNESS-ORDER: drv-first' in open(drv, encoding='utf-8', errors='replace').read():
            print('# %s: drv-first driver, skipped' % tu, flush=True)
            continue
        hdir = os.path.join(ROOT, 'build', 'harness', 'src__' + tu.replace('/', '__'))
        mp = os.path.join(hdir, 'case.map')
        if not os.path.isfile(mp):
            print('# %s: no harness build (run progress.py on it)' % tu, flush=True)
            continue
        syms = [s for s in data_symbols(mp) if (not only or s[1] in only) and s[1] not in skip]
        if not all_syms:
            done = escaped_names([drv] + rest)
            had = [s[1] for s in syms if s[1] in done]
            syms = [s for s in syms if s[1] not in done]
            if had:
                print('# %s: %d symbols already in an escape array, skipped (--all-symbols keeps them)'
                      % (tu, len(had)), flush=True)
        if not syms:
            print('# %s: no public data symbols' % tu, flush=True)
            continue
        work = os.path.join(ROOT, 'build', 'escadd', tu.replace('/', '__'))
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work)
        copy = os.path.join(work, os.path.basename(src))
        shutil.copyfile(src, copy)
        base = os.path.join(work, 'base.json')
        tuscore([src, hdir, '--save', base])
        outdir = os.path.join(ROOT, 'build', 'harness',
                              os.path.splitext(os.path.relpath(copy, ROOT))[0].replace(os.sep, '__'))
        sets = [[s] for s in syms] if each else [syms]
        print('# %s: %d symbols%s' % (tu, len(syms), ', one build each' if each else ''), flush=True)
        for group in sets:
            case = os.path.join(work, 'escadd_case.cpp')
            write_case(case, group)
            label = group[0][1] if each else 'ALL(%d)' % len(group)
            err = build([copy, drv] + rest + [case], timeout)
            for _ in range(4):
                # (esc690) drop the aliases the failed link names and try again (ALL mode: 13 of 64 TUs in esc689)
                bad = [i for i in failed_aliases(build.last_output) if i < len(group)] if err and not each else []
                if not bad:
                    break
                print('  %-28s dropped (alias does not link): %s'
                      % (label, ', '.join(group[i][1] for i in bad)), flush=True)
                for i in bad:
                    rows.append((tu, group[i][1], 'NOLINK', 'alias target unresolved'))
                group = [s for i, s in enumerate(group) if i not in bad]
                if not group:
                    break
                write_case(case, group)
                label = 'ALL(%d)' % len(group)
                build.last_output = ''
                err = build([copy, drv] + rest + [case], timeout)
            if err:
                print('  %-28s build failed: %s' % (label, err), flush=True)
                rows.append((tu, label, 'ERROR', err))
                continue
            ch = changes(tuscore([src, outdir, '--cmp', base]))
            if ch or not each:
                print('  %-28s %s' % (label, '; '.join(c.strip() for c in ch) if ch else 'no change'), flush=True)
            for c in ch:
                rows.append((tu, label, c.split()[0], ' '.join(c.split()[1:])))
        if not keep:
            shutil.rmtree(outdir, ignore_errors=True)
            shutil.rmtree(work, ignore_errors=True)
    out = os.path.join(ROOT, opt['--out'])
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, 'w') as f:
        f.write('tu\tsymbols\tclass\tdetail\n')
        for r in rows:
            f.write('\t'.join(r) + '\n')
    print('%d rows -> %s' % (len(rows), opt['--out']))


if __name__ == '__main__':
    main()

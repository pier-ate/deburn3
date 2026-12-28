"""callset.py: call-set comparison, game vs our last harness build, per NONMATCHING function (esc484/486/488/490).

For every NONMATCHING (or not-compiling) annotated src function whose TU has a harness DLL from progress.py:
  extra          direct call targets in OUR harness DLL that resolve to a game function the game's copy never calls
                 (=> the game expanded that callee inline: esc483/esc484)
  ours_expands   game callees whose symbol exists in our DLL but that our copy never calls
                 (=> ours inlined something the game calls out of line: the esc486 inline-budget pattern)
  game_unpaired  every game callee with no counterpart call in ours (includes callees ours lacks entirely)

Game side: build/map/calls.csv plus a linear disassembly of the function, extent = up to the first int3 past every
forward branch target, cut at the next known start (symbols.csv func rows and every annotated src function, esc488)
or an instruction that spans it (jump-table desync, esc486). Our side: the function's code in the TU's harness DLL,
re-read with a 0x10000 window for big functions (esc486: callsiteaudit's 0x1000 FUNC_MAX cut them short).

usage:
  python tools/callset.py                       # every TU -> build/reports/callset.tsv
  python tools/callset.py --tu vehicle/playercarphysics
  python tools/callset.py --va 0x123FD0 [--va 0x367C0]
  python tools/callset.py --out build/agent_x/callset.tsv

Reads build/progress.json, build/reports/scores.tsv, build/map/calls.csv, config/symbols.csv, the harness DLLs
(no compile, ~1 min tree-wide). Rows are leads: read both listings before acting (ltcg-matching.md "esc490").
"""
import argparse, bisect, collections, csv, json, os, re, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import repo_paths  # noqa: E402
import callsiteaudit as ca
import standinaudit as sa

ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
ap.add_argument('--tu', help='TU path substring')
ap.add_argument('--va', action='append', default=[], help='only this function VA (repeatable)')
ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'reports', 'callset.tsv'))
a = ap.parse_args()
only_va = {int(v, 16) for v in a.va}

# game call sets
gcalls = collections.defaultdict(set)
for r in csv.DictReader(open(repo_paths.build_map('calls.csv'), newline='')):
    gcalls[int(r['caller_va'], 16)].add(int(r['callee_va'], 16))

# names -> VA, function starts
byname = collections.defaultdict(set)
fstarts = set()
for r in csv.DictReader(open(os.path.join(ROOT, 'config', 'symbols.csv'), newline='', encoding='utf-8', errors='replace')):
    try:
        v = int(r['address'], 16)
    except (ValueError, KeyError, TypeError):
        continue
    byname[r['name']].add(v)
    if r.get('kind') in ('func', 'function', 'method', 'code'):
        fstarts.add(v)
prog = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
# esc488: every annotated src function is a start too (0x119C90 is decompiled but not in symbols.csv, so
# 0x119C00's extent ran through its `ret` into it: false rows Max/IsShowingReplay/Play)
for _f in prog.values():
    for _va in (_f.get('results') or {}):
        try:
            fstarts.add(int(_va, 16))
        except ValueError:
            pass
fset = set(fstarts)
fstarts = sorted(fstarts)
bydeco = {}
for tu in [k.replace('\\', '/') for k in prog]:
    if not os.path.exists(os.path.join(ROOT, 'src', tu)):
        continue
    for va, deco, name, _ in ca.annotated(tu):
        if deco:
            bydeco[deco] = va
        if name:
            byname[name].add(va)

score, size = {}, {}
for r in csv.DictReader(open(os.path.join(ROOT, 'build', 'reports', 'scores.tsv')), delimiter='\t'):
    score[int(r['va'], 16)] = int(r['score'])
    size[int(r['va'], 16)] = int(r['size'])
_xbe = sa.load_xbe()
_gcs = ca.new_cs()


def game_calls(va):
    """direct call/jmp targets of the game function (linear over its extent), plus calls.csv's."""
    out = set(gcalls.get(va, set()))
    j = bisect.bisect_right(fstarts, va)
    n = max(size.get(va, 0), (fstarts[j] - va) if j < len(fstarts) else 0)
    if not min(n, 0x4000):
        return out
    code = sa.read(_xbe[0], _xbe[1], va, 0x4000)
    reach = va + size.get(va, 1) - 1
    ins = []
    # esc486: the next known start past the size; an instruction that spans it (linear disassembly of a
    # jump table desynchronised: 0x169BCD `lcall` swallowed 0x169BD0) ends the extent too
    k = bisect.bisect_left(fstarts, va + size.get(va, 1))
    nxt = fstarts[k] if k < len(fstarts) else 1 << 32
    for i in _gcs.disasm(code, va):
        if i.address > reach and i.mnemonic == 'int3':
            break
        if i.address >= nxt or i.address + i.size > nxt:
            break
        if i.address in fset and i.address >= va + size.get(va, 1):
            break
        ins.append(i)
        if i.mnemonic.startswith('j') and i.op_str.startswith('0x'):
            t = int(i.op_str, 16)
            if va < t < va + 0x4000 and t - i.address < 0x1000:
                reach = max(reach, t)
    end = ins[-1].address + 1 if ins else va
    for i in ins:
        if i.mnemonic in ('call', 'jmp') and i.op_str.startswith('0x'):
            t = int(i.op_str, 16)
            if not va <= t < end or (t in fset and t != va):
                out.add(t)
    return out


low = set(l.strip() for l in open(os.path.join(ROOT, 'build', 'lowprio_tus.txt')) if l.strip())


def undecorate(sym):
    if sym in bydeco:
        return {bydeco[sym]}
    m = re.match(r'\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@', sym)
    if m:
        owners = [x for x in m.group(2).split('@') if x]
        return byname.get('::'.join(list(reversed(owners)) + [m.group(1)]), set())
    m = re.match(r'\?\?([01])((?:[A-Za-z_]\w*@)+)@', sym)
    if m:
        owners = [x for x in m.group(2).split('@') if x]
        cl = owners[0]
        return byname.get('::'.join(list(reversed(owners)) + [cl if m.group(1) == '0' else '~' + cl]), set())
    m = re.match(r'[_@]?([A-Za-z_]\w*?)(?:@\d+)?$', sym)
    if m:
        return byname.get(m.group(1), set())
    return set()


cs = ca.new_cs()
rows = []
for k, ent in sorted(prog.items()):
    tu = k.replace('\\', '/')
    if a.tu and a.tu not in tu:
        continue
    if not os.path.exists(os.path.join(ROOT, 'src', tu)):
        continue
    res = {int(v, 16): st for v, st in ent.get('results', {}).items()}
    ann = [x for x in ca.annotated(tu) if res.get(x[0]) not in (None, 'MATCH')
           and (not only_va or x[0] in only_va)]
    if not ann:
        continue
    dll = ca.Dll(tu)
    if not dll.ok:
        continue
    multi = collections.defaultdict(list)
    for k_, v_ in dll.syms.items():
        multi[v_].append(k_)
    for va, deco, name, nm in ann:
        n, sym = dll.count(deco, name)
        if n is None:
            continue
        ins = dll.func_ins(cs, sym)
        if ins and ins[-1].address + ins[-1].size - ins[0].address >= ca.FUNC_MAX - 16:
            # esc486: re-read big functions with a 0x10000 window
            o = ins[0].address - dll.tva
            ins = [i for i in cs.disasm(dll.text[o:o + 0x10000], ins[0].address)]
            cut = next((n for n, i in enumerate(ins) if i.mnemonic == 'int3'), len(ins))
            ins = ins[:cut]
        if ins:
            st = ins[0].address
            j = bisect.bisect_right(dll.starts, st)
            end = dll.starts[j] if j < len(dll.starts) else 1 << 32
            ins = [i for i in ins if i.address < end]
        ours = collections.Counter()
        for i in ins:
            if i.mnemonic in ('call', 'jmp') and i.bytes[0] in (0xE8, 0xE9) and i.op_str.startswith('0x'):
                t = int(i.op_str, 16)
                if i.bytes[0] == 0xE9 and ins[0].address <= t <= ins[-1].address:
                    continue
                s = dll.rev.get(t)
                if s:
                    ours[s] += 1
        g = game_calls(va)
        extra, missing_res = [], set()
        for s, c in ours.items():
            vas = set()
            for alias in multi.get(dll.syms.get(s), [s]):     # ICF-folded stand-ins share an address
                vas |= undecorate(alias)
            if not vas or va in vas:
                continue
            if len(multi.get(dll.syms.get(s), [s])) > 1 and (vas & g):
                missing_res |= vas
                continue
            if not (vas & g):
                extra.append('%s=%s' % (s, '/'.join('%#x' % v for v in sorted(vas))))
            missing_res |= vas
        missing = sorted(t for t in g if t not in missing_res)
        if not hasattr(dll, '_vas'):
            dll._vas = {}
            for k_ in dll.syms:
                for v_ in undecorate(k_):
                    dll._vas.setdefault(v_, k_)
        expands = ['%#x=%s' % (t, dll._vas[t]) for t in missing if t in dll._vas]
        if extra or expands:
            rows.append({'va': '%#x' % va, 'tu': tu, 'score': score.get(va, ''), 'low': 'low' if tu in low else '',
                         'stale': 'stale' if dll.stale else '', 'name': name,
                         'extra': ' '.join(sorted(extra)), 'n_extra': len(extra),
                         'ours_expands': ' '.join(expands),
                         'game_unpaired': ' '.join('%#x' % t for t in missing)})
rows.sort(key=lambda r: (r['low'] != '', r['score'] if r['score'] != '' else 99999))
cols = ['va', 'score', 'tu', 'low', 'stale', 'name', 'n_extra', 'extra', 'ours_expands', 'game_unpaired']
os.makedirs(os.path.dirname(a.out), exist_ok=True)
with open(a.out, 'w', newline='') as f:
    w = csv.writer(f, delimiter='\t')
    w.writerow(cols)
    for r in rows:
        w.writerow([r[c] for c in cols])
print('%d hits -> %s' % (len(rows), a.out))
for r in rows[:90]:
    print('\t'.join(str(r[c]) for c in ['va', 'score', 'tu', 'name', 'extra', 'ours_expands'])[:230])

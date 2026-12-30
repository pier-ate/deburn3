"""retslot.py: how a caller reads a by-value struct result right after the call (docs/research/ltcg-matching.md,
"retslot.py (return-slot reads)", esc179).

A callee returning a struct by value gets a hidden return-slot pointer (EAX or a stack push) and returns the slot
pointer in EAX. The caller reads the result either through the returned pointer (`call f; movaps xmm0,[eax]`) or
straight from the slot (`movaps xmm0,[esp+N]`). The game uses one or the other per site depending on the source form
(direct call vs a forceinline wrapper, `T q; q = f();` vs `T q = f();`); a mismatch changes the block's bytes.

Per call site (E8 to a direct target) whose set-up (the 12 instructions before the call, back to the previous
call/branch) contains a `lea reg,[esp+N]` / `lea reg,[ebp-N]` slot candidate (only `lea eax,..` ones when there is
one: the LTCG hidden slot travels in EAX), the first event in the next 40 instructions (to the next call/branch/ret)
decides:
  eax    EAX is read within the first 3 instructions, before it is overwritten: a dereference [eax+..] (or index),
         `mov r,eax`, `push eax` (`call; movaps xmm0,[eax]`)
  late   the same read of a still-live EAX, but 4..40 instructions after the call (an in-expression temporary whose
         read the scheduler moved down; reason column `+N ...`). Still the returned-pointer form. (esc179's 0x181F56,
         0x189FCF, 0x18AE1D are `late` here, not slot: the game reads [eax] at +23/+6/+26; ours read the slot there.)
  slot   a read of a candidate slot ([esp+N] with esp tracked through pushes/pops/add esp, [ebp-N]) or a `lea` of it
  none   neither (the result is unused, or the call is not a slot call)
Whichever comes first wins; a slot read after EAX was overwritten still counts as slot. Sites without a slot
candidate are not reported. (An out-parameter call that returns an int is also classified; both builds agree there, so
it only shows up as noise in the per-callee counts.)

Game side: every caller in build/map/calls.csv (original XBE, cached in build/retslot_game.json keyed by the XBE and
this file's mtime). Our side: for every NONMATCHING function of src/ (as callsiteaudit.py selects them) the last built
harness DLL (build/harness/src__<tu>/case.dll + case.map). The callee of an our-side call is identified by symbol name
(src annotation decoration / name, config/symbols.csv name), and our sites are paired with the game's by callee and
order within the function (the n-th call of the callee in each).

Output: build/reports/retslot.tsv (one row per paired/unpaired site of a NONMATCHING function) and a stdout summary of
the callees with the most disagreements. A disagreement is game class != our class where both are eax/slot, or one
side has no site at that ordinal while the other is eax/slot (`miss`).

usage:
  python tools/retslot.py                    # tree-wide (~1 min cold, game side cached afterwards)
  python tools/retslot.py --va 0x1834E0      # one function: both sides' sites with the instructions after the call
  python tools/retslot.py --callee 0x17E600  # only sites of this callee
  python tools/retslot.py --tu fx/effectsmanager
  python tools/retslot.py --game-only --callee 0x17E600   # the game's per-site classes for a callee (all callers)
  python tools/retslot.py --top 30 --rebuild
"""
import argparse, collections, csv, json, os, re, sys, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import capstone
from capstone import x86 as X
import callsiteaudit as ca
import standinaudit as sa

ROOT = ca.ROOT
OUT = os.path.join(ROOT, 'build', 'reports', 'retslot.tsv')
CACHE = os.path.join(ROOT, 'build', 'retslot_game.json')
FMAX = 0x10000
PRE, POST, EAXWIN, LATE = 12, 10, 3, 40


def new_cs():
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    return cs


def func_ins(cs, code, addr):
    out = []
    for i in cs.disasm(code[:FMAX], addr):
        if i.mnemonic == 'int3':
            break
        out.append(i)
    return out


def _mem_ops(i):
    return [o for o in i.operands if o.type == X86_MEM]


X86_MEM = X.X86_OP_MEM
READS = ('eax', 'slot', 'late')
BRANCH = ('call', 'ret', 'retn', 'jmp')


def is_branch(i):
    return i.mnemonic in BRANCH or i.mnemonic.startswith('j')


def reads_eax(i):
    """EAX is read as a pointer/value to forward: [eax+..] / [..+eax], mov r,eax, push eax."""
    for o in i.operands:
        if o.type == X86_MEM and X.X86_REG_EAX in (o.mem.base, o.mem.index) and i.mnemonic != 'lea':
            return True
    if i.mnemonic == 'lea':
        for o in i.operands:
            if o.type == X86_MEM and X.X86_REG_EAX in (o.mem.base, o.mem.index):
                return True
        return False
    ops = i.operands
    if i.mnemonic == 'push' and ops and ops[0].type == X.X86_OP_REG and ops[0].reg == X.X86_REG_EAX:
        return True
    if i.mnemonic == 'mov' and len(ops) == 2 and ops[1].type == X.X86_OP_REG and ops[1].reg == X.X86_REG_EAX \
            and ops[0].type == X.X86_OP_REG:
        return True
    return False


def writes_eax(i):
    if i.mnemonic in ('cmp', 'test', 'push'):
        return False
    try:
        _, wr = i.regs_access()
    except Exception:
        return False
    return X.X86_REG_EAX in wr or X.X86_REG_AX in wr or X.X86_REG_AL in wr


def slot_candidates(ins, k):
    """[(base, disp, P)]: `lea r,[esp+N]` / `lea r,[ebp-N]` in the set-up before the call at ins[k]; P = bytes pushed
    between the lea and the call."""
    out = []
    pushed = 0
    for j in range(k - 1, max(-1, k - 1 - PRE), -1):
        i = ins[j]
        if is_branch(i):
            break
        if i.mnemonic == 'push':
            pushed += 4
        elif i.mnemonic == 'pop':
            pushed -= 4
        elif i.mnemonic == 'lea' and len(i.operands) == 2 and i.operands[1].type == X86_MEM:
            m = i.operands[1].mem
            if m.index == 0 and m.base in (X.X86_REG_ESP, X.X86_REG_EBP):
                out.append(('esp' if m.base == X.X86_REG_ESP else 'ebp', m.disp, pushed,
                            i.operands[0].type == X.X86_OP_REG and i.operands[0].reg == X.X86_REG_EAX))
    # the hidden slot of an LTCG callee is passed in EAX: when a lea targets EAX, only those are candidates (the other
    # leas are pointer arguments, e.g. the range of RandPointInRange)
    if any(c[3] for c in out):
        out = [c for c in out if c[3]]
    return [c[:3] for c in out]


def classify(ins, k):
    """(class, reason) of the call at ins[k], or None when it has no slot candidate."""
    cands = slot_candidates(ins, k)
    if not cands:
        return None
    # possible esp deltas (esp_lea - esp_now) right after the call, per candidate: the callee pops 0..P bytes
    ds = {}
    for n, (b, disp, P) in enumerate(cands):
        ds[n] = {P, 0} if b == 'esp' else {0}
    eax_live = True
    for pos, i in enumerate(ins[k + 1:k + 1 + LATE]):
        if is_branch(i):
            break
        # slot read / address of the slot
        for o in i.operands:
            if o.type != X86_MEM or o.mem.index != 0:
                continue
            for n, (b, disp, P) in enumerate(cands):
                if b == 'esp' and o.mem.base == X.X86_REG_ESP and any(o.mem.disp == disp + d for d in ds[n]):
                    if i.mnemonic == 'lea' or (o.access & capstone.CS_AC_READ):
                        return 'slot', '+%d %s %s' % (pos + 1, i.mnemonic, i.op_str)
                if b == 'ebp' and o.mem.base == X.X86_REG_EBP and o.mem.disp == disp:
                    if i.mnemonic == 'lea' or (o.access & capstone.CS_AC_READ):
                        return 'slot', '+%d %s %s' % (pos + 1, i.mnemonic, i.op_str)
        if eax_live and reads_eax(i):
            if pos < EAXWIN:
                return 'eax', '+%d %s %s' % (pos + 1, i.mnemonic, i.op_str)
            return 'late', '+%d %s %s' % (pos + 1, i.mnemonic, i.op_str)
        if eax_live and writes_eax(i):
            eax_live = False
        # esp tracking
        dd = 0
        if i.mnemonic == 'push':
            dd = 4
        elif i.mnemonic == 'pop':
            dd = -4
        elif i.mnemonic in ('add', 'sub') and len(i.operands) == 2 and i.operands[0].type == X.X86_OP_REG \
                and i.operands[0].reg == X.X86_REG_ESP and i.operands[1].type == X.X86_OP_IMM:
            dd = -i.operands[1].imm if i.mnemonic == 'add' else i.operands[1].imm
        if dd:
            for n in ds:
                ds[n] = {d + dd for d in ds[n]}
    return 'none', ''


def site_list(ins):
    """[(site va, target va, class, reason, k)] for every E8 call with a slot candidate."""
    out = []
    for k, i in enumerate(ins):
        if i.mnemonic == 'call' and i.operands and i.operands[0].type == X.X86_OP_IMM and i.bytes[0] == 0xE8:
            r = classify(ins, k)
            if r is not None:
                out.append((i.address, i.operands[0].imm, r[0], r[1], k))
    return out


# ------------------------------------------------------------------------------------------ game side
def _scan_chunk(callers):
    cs = new_cs()
    d, secs = sa.load_xbe()
    res = {}
    for va in callers:
        ins = func_ins(cs, sa.read(d, secs, va, FMAX), va)
        sl = [(s, t, c, why) for s, t, c, why, _ in site_list(ins)]
        if sl:
            res[va] = sl
    return res


def game_sites(cs, rebuild=False):
    """{caller_va: [(site, target, class, reason)]} for every caller in calls.csv (cached)."""
    stamp = [os.path.getmtime(sa.XBE), os.path.getmtime(repo_paths.build_map('calls.csv')),
             os.path.getmtime(os.path.abspath(__file__))]
    if not rebuild and os.path.exists(CACHE):
        try:
            c = json.load(open(CACHE))
            if c.get('stamp') == stamp:
                return {int(k): [tuple(x) for x in v] for k, v in c['sites'].items()}
        except (ValueError, KeyError):
            pass
    callers = set()
    with open(repo_paths.build_map('calls.csv'), newline='') as f:
        for r in csv.DictReader(f):
            callers.add(int(r['caller_va'], 16))
    callers = sorted(callers)
    import multiprocessing
    chunks = [callers[i::12] for i in range(12)]
    res = {}
    with multiprocessing.Pool(6) as pool:
        for part in pool.map(_scan_chunk, chunks):
            res.update(part)
    json.dump({'stamp': stamp, 'sites': {str(k): v for k, v in res.items()}}, open(CACHE, 'w'))
    return res


def game_context(cs, va, site, d, secs):
    ins = func_ins(cs, sa.read(d, secs, va, FMAX), va)
    return ins, [k for k, i in enumerate(ins) if i.address == site]


# ------------------------------------------------------------------------------------------ names
def build_names():
    """callee va -> [(deco, name)] from src annotations and config/symbols.csv."""
    names = collections.defaultdict(list)
    p = os.path.join(ROOT, 'config', 'symbols.csv')
    if os.path.exists(p):
        for r in csv.DictReader(open(p, newline='', encoding='utf-8', errors='replace')):
            try:
                names[int(r['address'], 16)].append(('', r['name']))
            except (ValueError, KeyError):
                pass
    return names


def resolve(dll, deco, name):
    """Symbol of `name` in the DLL (unique), or None. Mirrors callsiteaudit.Dll.count."""
    if deco and deco in dll.syms:
        return deco
    if not name:
        return None
    parts = name.split('::')
    if len(parts) == 1:
        if name in dll.syms:
            return name
        pfx = ['?%s@@' % name, '_%s' % name, name]
    else:
        last, owner = parts[-1], parts[:-1]
        if last == owner[-1]:
            last = '?0'
        elif last == '~' + owner[-1]:
            last = '?1'
        pfx = ['?%s@%s@@' % (last, '@'.join(reversed(owner))), '??%s@%s@@' % (last[2:], '@'.join(reversed(owner)))
               if last.startswith('?') else '?%s@%s@@' % (last, '@'.join(reversed(owner)))]
    cand = {k for k in dll.syms if any(k == p or k.startswith(p) for p in pfx[:2])}
    return next(iter(cand)) if len(cand) == 1 else None


def pretty(va, names):
    ns = names.get(va)
    return ns[0][1] if ns else ''


# ------------------------------------------------------------------------------------------ main
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--va', action='append', default=[], type=lambda s: int(s, 16),
                    help='only this function (also if it MATCHes); prints both sides with context')
    ap.add_argument('--callee', action='append', default=[], type=lambda s: int(s, 16), help='only sites of this callee')
    ap.add_argument('--tu', help='only src TUs whose path contains this')
    ap.add_argument('--top', type=int, default=15)
    ap.add_argument('--rebuild', action='store_true', help='redo the game-side scan (ignore the cache)')
    ap.add_argument('--game-only', action='store_true', help='print the game classes of --callee, no harness side')
    a = ap.parse_args()
    t0 = time.time()
    cs = new_cs()
    game = game_sites(cs, a.rebuild)
    names = build_names()
    # per-callee game counts (every caller)
    gcnt = collections.defaultdict(collections.Counter)
    for caller, sl in game.items():
        for s, t, c, why in sl:
            gcnt[t][c] += 1
    if a.game_only:
        for caller, sl in sorted(game.items()):
            for s, t, c, why in sl:
                if not a.callee or t in a.callee:
                    print('%#x\t%#x\t%#x\t%s\t%s' % (caller, s, t, c, why))
        for t in (a.callee or []):
            print('callee %#x %s: %s' % (t, pretty(t, names), dict(gcnt[t])))
        return
    d, secs = sa.load_xbe()
    prog = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    score = {}
    sp = os.path.join(ROOT, 'build', 'reports', 'scores.tsv')
    if os.path.exists(sp):
        for r in csv.DictReader(open(sp), delimiter='\t'):
            score[int(r['va'], 16)] = int(r['score'])
    rows = []
    ocnt = collections.defaultdict(collections.Counter)       # callee -> our classes over NONMATCHING callers
    fn_aff = collections.defaultdict(set)                     # callee -> functions with a disagreement
    nfn = 0
    for k, ent in sorted(prog.items()):
        tu = k.replace('\\', '/')
        if a.tu and a.tu not in tu:
            continue
        res = {int(v, 16): st for v, st in ent.get('results', {}).items()}
        if not os.path.exists(os.path.join(ROOT, 'src', tu)):
            continue
        ann = [x for x in ca.annotated(tu) if x[0] in a.va or
               (not a.va and res.get(x[0]) != 'MATCH' and (x[3] or res.get(x[0]) is not None))]
        if not ann:
            continue
        dll = ca.Dll(tu)
        if not dll.ok:
            continue
        # decorations from this TU's annotations are names for those VAs too
        local = {va: (deco, name) for va, deco, name, _ in ca.annotated(tu)}
        for va, deco, name, nm in ann:
            gl = game.get(va, [])
            if a.callee:
                gl = [x for x in gl if x[1] in a.callee]
            n, sym = dll.count(deco, name)
            if n is None:
                continue
            nfn += 1
            ins = dll.func_ins(ca_cs(), sym)
            osites = site_list(ins)
            # our target address -> game callee va, via symbol names
            gcallees = {t for _, t, _, _ in gl}
            tmap = {}
            for t in gcallees | set(x[1] for x in []):
                cands = list(names.get(t, []))
                if t in local:
                    cands.insert(0, local[t])
                for de, nm_ in cands:
                    sy = resolve(dll, de, nm_)
                    if sy:
                        tmap[dll.syms[sy]] = t
                        break
            ours_by = collections.defaultdict(list)
            for s, t, c, why, kk in osites:
                g = tmap.get(t)
                if g is not None:
                    ours_by[g].append((s, c, why, kk))
                    ocnt[g][c] += 1
            game_by = collections.defaultdict(list)
            for s, t, c, why in gl:
                game_by[t].append((s, c, why))
            for t in sorted(game_by):
                gs, os_ = game_by[t], ours_by.get(t, [])
                for n_ in range(max(len(gs), len(os_))):
                    g = gs[n_] if n_ < len(gs) else None
                    o = os_[n_] if n_ < len(os_) else None
                    gc = g[1] if g else '-'
                    oc = o[1] if o else '-'
                    if t not in tmap.values():
                        oc = '?'                     # callee not identified in our DLL
                    dis = ''
                    if oc != '?':
                        if (gc in READS or oc in READS) and gc != oc:
                            dis = 'YES'
                    if dis:
                        fn_aff[t].add(va)
                    rows.append({'va': '%#x' % va, 'name': name, 'tu': tu, 'score': score.get(va, ''),
                                 'callee': '%#x' % t, 'callee_name': pretty(t, names), 'n': n_,
                                 'game_site': '%#x' % g[0] if g else '', 'ours_site': '%#x' % o[0] if o else '',
                                 'game': gc, 'ours': oc, 'disagree': dis,
                                 'game_ins': g[2] if g else '', 'ours_ins': o[2] if o else ''})
    cols = ['va', 'name', 'tu', 'score', 'callee', 'callee_name', 'n', 'game_site', 'ours_site', 'game', 'ours',
            'disagree', 'game_ins', 'ours_ins']
    rows.sort(key=lambda r: (r['disagree'] == '', r['score'] == '', r['score'] if r['score'] != '' else 0,
                             int(r['va'], 16), r['callee'], r['n']))
    if not a.va and not a.callee and not a.tu:
        os.makedirs(os.path.dirname(OUT), exist_ok=True)
        with open(OUT, 'w', newline='') as f:
            w = csv.writer(f, delimiter='\t')
            w.writerow(cols)
            for r in rows:
                w.writerow([r[c] for c in cols])
    if a.va:
        show_va(cs, a.va, rows, game, d, secs, names)
        return
    dis = collections.Counter()
    for r in rows:
        if r['disagree']:
            dis[int(r['callee'], 16)] += 1
    print('%d NONMATCHING functions with a harness DLL; %d paired/unpaired sites; %d disagreements in %d functions; %.0f s'
          % (nfn, len(rows), sum(dis.values()), len({r['va'] for r in rows if r['disagree']}), time.time() - t0))
    print('callee\tname\tgame eax/slot/late\tours eax/slot/late (NONMATCHING callers)\tdisagreements\tfunctions')
    for t, nd in dis.most_common(a.top):
        g, o = gcnt[t], ocnt[t]
        print('%#x\t%s\t%d/%d/%d\t%d/%d/%d\t%d\t%d' % (t, pretty(t, names), g['eax'], g['slot'], g['late'], o['eax'],
                                                     o['slot'], o['late'], nd, len(fn_aff[t])))
    if not a.va and not a.callee and not a.tu:
        print('full table: %s' % os.path.relpath(OUT, ROOT).replace('\\', '/'))


_cs = None


def ca_cs():
    global _cs
    if _cs is None:
        _cs = new_cs()
    return _cs


def show_va(cs, vas, rows, game, d, secs, names):
    """Both sides' sites of the function(s) with the instructions after each call."""
    for va in vas:
        print('== %#x' % va)
        ins, _ = game_context(cs, va, 0, d, secs)
        for s, t, c, why, kk in site_list(ins):
            post = ['%s %s' % (p.mnemonic, p.op_str) for p in ins[kk + 1:kk + 4]]
            print('  game %#x -> %#x %s %s: %s | %s' % (s, t, pretty(t, names), c, why, '; '.join(post)))
        for r in rows:
            if r['va'] == '%#x' % va:
                print('  site %s n=%d game=%s(%s) ours=%s(%s)%s' % (r['callee'], r['n'], r['game'], r['game_ins'],
                                                                     r['ours'], r['ours_ins'],
                                                                     '  <-- DISAGREE' if r['disagree'] else ''))


if __name__ == '__main__':
    main()

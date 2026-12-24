"""(j1x/k1x) Branch targets and conditions, game vs our last harness build, compared through an instruction alignment.

In a NONMATCHING function harness.py prints a branch target as an offset, so every branch behind the first extra
byte differs and a branch to the WRONG PLACE cannot be told from a shifted one: "only registers left" can hide a
`break`, a statement outside its `if`, or a missing test. This tool aligns the two listings with registers, stack
slots, image addresses and branch targets / conditions masked, maps each aligned branch's target through the
alignment, and prints:

  TARGET  the target is another place in the game (game target / our target as a game address). Suppressed when the
          code at both places is the same (tail copies) or both reach the same place through a jump.
  PLACE   the same code at our target as at the game's, but that block stands elsewhere: an arm or tail in another
          order, not a wrong branch.
  COND    aligned branch, same place, another condition: INVERTED (je / jne), STRICT (jb / jbe, jg / jge) or SIGN
          (jl / jb). SWAP = the mirrored condition (ja / jb), normal when the compare's operands are exchanged.
  LACK    a conditional branch of the game with no aligned branch in ours: a missing test or break.
  EXTRA   the reverse.

An inverted condition WITH another target is an ordinary arm-order difference; it is printed as TARGET with
`game je, ours jne`. Rows are leads from an alignment heuristic: read each in both listings before acting.
Switch tables are not compared (switchcheck.py). A harness MATCH needs no check: harness.compare() / score() compare
in-function branch targets as offsets from the function start and conditions as mnemonics, so 0 proves them;
--matches runs the check over MATCH functions anyway (0 rows expected, 2026-12-24).

  python tools/branchmap.py [tu-substr ..] [--va 0x.. ..] [--slack N] [--kinds TARGET,PLACE,COND,LACK,EXTRA] [--all]
                            [--matches] [--dir D] [--out F]

--slack N: ignore targets that land within N rows of the game's (default 2; 0 shows a target one row off, often only
a scheduling difference). --all includes build/lowprio_tus.txt TUs; --dir reads another build of the one named TU
(an ltcgfull dir, a scratch build). Default kinds TARGET,PLACE,COND (LACK / EXTRA are noisy in functions with a low
alignment share). Reads build/harness/, no compile, ~1-2 min tree-wide.
-> build/reports/branchmap.tsv (branchmap_part.tsv for a filtered run): va, tu, name, score, aligned %, kind,
branch address, game mnemonic, our mnemonic, game target, our target. docs/research/batches/j1x.md rule 1, k1x.md.
(tests: tools/test_branchmap.py)
"""
import argparse
import glob
import os
import re
import sys
from difflib import SequenceMatcher

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
GAME_IMG = (0x11000, 0x800000)
_REG = re.compile(r'\b(e?[abcd]x|e?[sd]i|ebp|[abcd][lh])\b')
_NUM = re.compile(r'0x[0-9a-f]+')
_ESP = re.compile(r'\[esp( [-+] [0-9a-fx]+)?\]')
_EBP = re.compile(r'\[ebp( \+ \w+\*\d)? - [0-9a-fx]+\]')
INVERSE = {}
for _a, _b in (('je', 'jne'), ('jb', 'jae'), ('ja', 'jbe'), ('jl', 'jge'), ('jg', 'jle'), ('js', 'jns'), ('jp', 'jnp')):
    INVERSE[_a], INVERSE[_b] = _b, _a
STRICT = {frozenset(p) for p in (('jb', 'jbe'), ('ja', 'jae'), ('jl', 'jle'), ('jg', 'jge'))}
SWAP = {frozenset(p) for p in (('jb', 'ja'), ('jbe', 'jae'), ('jl', 'jg'), ('jle', 'jge'))}


def is_branch(ins):
    return ins.mnemonic[0] == 'j'


def target(ins):
    """The absolute target of a direct jump, else None (a switch jump, a call)."""
    if not is_branch(ins):
        return None
    m = re.fullmatch(r'(0x[0-9a-f]+|\d+)', ins.op_str.strip())
    return int(m.group(1), 0) if m else None


def norm(insns, img):
    """Masked text per instruction: registers R, stack slots [S], image addresses A, branches `jcc T` / `jmp T`."""
    framed = len(insns) > 1 and insns[1].op_str == 'ebp, esp'
    out = []
    for i in insns:
        if is_branch(i):
            out.append('jmp T' if i.mnemonic == 'jmp' else 'jcc T')
            continue
        if i.mnemonic == 'call':
            out.append('call T')
            continue
        t = _ESP.sub('[S]', i.op_str)
        if framed:
            t = _EBP.sub(r'[S\1]', t)
        t = _NUM.sub(lambda m: 'A' if img[0] <= int(m.group(), 16) < img[1] else m.group(), t)
        out.append(i.mnemonic + ' ' + _REG.sub('R', t).replace('dword ptr ', '').replace('xmmword ptr ', 'x'))
    return out


def follow(insns, index, row):
    """Row reached from `row` through unconditional jumps."""
    for _ in range(8):
        if not 0 <= row < len(insns) or insns[row].mnemonic != 'jmp':
            break
        n = index.get(target(insns[row]))
        if n is None or n == row:
            break
        row = n
    return row


def cond_class(g, h):
    if INVERSE.get(g) == h:
        return 'INVERTED'
    p = frozenset((g, h))
    if p in STRICT:
        return 'STRICT'
    return 'SWAP' if p in SWAP else 'SIGN'


def compare(game, ours, game_img=GAME_IMG, our_img=(0x10000000, 0x11000000), slack=2):
    """(aligned share, [(kind, game address or None, game mnemonic, our mnemonic, game target, our target)])."""
    a, b = norm(game, game_img), norm(ours, our_img)
    m = {}
    for x, y, n in SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks():
        for t in range(n):
            m[y + t] = x + t
    ia, ib = {i.address: k for k, i in enumerate(game)}, {i.address: k for k, i in enumerate(ours)}

    def to_game(row):
        for d in (0, 1, -1, 2, -2):
            if row + d in m:
                return m[row + d] - d
        return None

    rows, used = [], set(m.values())
    for y, x in sorted(m.items(), key=lambda p: p[1]):
        g, h = game[x], ours[y]
        gt, ht = target(g), target(h)
        if gt is None or ht is None:
            continue
        gi, hi = ia.get(gt), ib.get(ht)
        if gi is None or hi is None:
            continue
        hm = to_game(hi)
        if hm is None:
            continue
        hm = min(max(hm, 0), len(game) - 1)
        # an unaligned target row is only known to within its neighbours
        moved = abs(hm - gi) > slack + (hi not in m) + (gi not in used)
        if moved:
            f1, f2 = follow(game, ia, gi), to_game(follow(ours, ib, hi))
            if f2 is not None and abs(f1 - f2) <= slack or a[gi:gi + 4] == a[hm:hm + 4]:
                moved = False
        if moved:
            rows.append(('PLACE' if a[gi:gi + 4] == b[hi:hi + 4] else 'TARGET',g.address, g.mnemonic, h.mnemonic, gt, game[hm].address))
        elif g.mnemonic != h.mnemonic:
            rows.append(('COND:' + cond_class(g.mnemonic, h.mnemonic), g.address, g.mnemonic, h.mnemonic, gt, game[hm].address))
    for k, i in enumerate(game):
        if k not in used and is_branch(i) and i.mnemonic != 'jmp':
            rows.append(('LACK', i.address, i.mnemonic, '', target(i) or 0, 0))
    for k, i in enumerate(ours):
        if k not in m and is_branch(i) and i.mnemonic != 'jmp':
            near = next((game[m[j]].address for j in range(k, -1, -1) if j in m), 0)
            hi = ib.get(target(i))
            hm = to_game(hi) if hi is not None else None
            rows.append(('EXTRA', near, '', i.mnemonic, 0, game[hm].address if hm is not None and 0 <= hm < len(game) else 0))
    return len(m) / max(len(a), 1), rows


def lowprio():
    p = os.path.join(ROOT, 'build', 'lowprio_tus.txt')
    return {s.replace('src/', '', 1) for s in open(p, encoding='utf-8').read().split()} if os.path.exists(p) else set()


def tu_functions(tu, d=None):
    """(va, name, game insns, our insns, our image, game image) per annotated function of a built TU."""
    import callsiteaudit as ca
    import dllcmp
    import harness
    import tuscore
    dll, mapf = dllcmp.locate(d or tuscore.default_dir(tu))
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    starts = sorted(set(syms.values()))
    for va, deco, name, _nm in ca.annotated(tu):
        c = tuscore.candidates(syms, deco, name)
        if len(c) != 1:
            continue
        v = syms[c[0]]
        o, oimg = dllcmp.game_insns(va)
        u = harness.func_insns(text[v - tva:], v, next((s for s in starts if s > v), None))
        yield va, name, o, u, (base, base + 0x1000000), oimg


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('tu', nargs='*')
    ap.add_argument('--va', nargs='*', default=[])
    ap.add_argument('--slack', type=int, default=2)
    ap.add_argument('--kinds', default='TARGET,PLACE,COND')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--matches', action='store_true', help='MATCH functions instead of NONMATCHING ones')
    ap.add_argument('--dir')
    ap.add_argument('--out')
    args = ap.parse_args()
    import harness
    kinds, vas = tuple(args.kinds.upper().split(',')), {int(v, 16) for v in args.va}
    skip = set() if args.all or args.tu or vas else lowprio()
    out = ['va\ttu\tname\tscore\taligned\tkind\tat\tgame\tours\tgame_target\tour_target']
    funcs = hits = checked = nobuild = 0
    for f in sorted(glob.glob(os.path.join(ROOT, 'src', '**', '*.cpp'), recursive=True)):
        tu = os.path.relpath(f, os.path.join(ROOT, 'src')).replace('\\', '/')
        if '_variant_' in tu or tu in skip or args.tu and not any(s.replace('src/', '', 1) in tu for s in args.tu):
            continue
        with open(f, encoding='utf-8', errors='replace') as fh:
            text = fh.read()
        if 'FUNCTION:' not in text or vas and not any(re.search('0x0*%x' % v, text, re.I) for v in vas):
            continue
        try:
            fns = list(tu_functions(tu, args.dir))
        except (OSError, ValueError):
            nobuild += 1
            continue
        for va, name, o, u, img, oimg in fns:
            if vas and va not in vas:
                continue
            match = harness.compare(o, u, oimg, img, False, quiet=True)
            if match != args.matches and not vas:
                continue
            checked += 1
            share, rows = compare(o, u, our_img=img, slack=args.slack)
            rows = [r for r in rows if r[0].split(':')[0] in kinds]
            if not rows:
                continue
            funcs, hits = funcs + 1, hits + len(rows)
            sc = 0 if match else harness.score(o, u, oimg, img)
            print('0x%X %s %s score %d insns %d/%d aligned %d%%' % (va, tu, name, sc, len(o), len(u), 100 * share))
            for k, at, g, h, gt, ht in rows:
                print('    %-13s %X %s%s game %X ours %X' % (k, at, g or '-', '' if g == h else ' / ' + (h or '-'), gt, ht))
                out.append('0x%X\t%s\t%s\t%d\t%d\t%s\t0x%X\t%s\t%s\t0x%X\t0x%X' % (va, tu, name, sc, 100 * share, k, at, g, h, gt, ht))
    part = args.tu or vas or args.dir or args.matches
    dst = args.out or os.path.join(ROOT, 'build', 'reports', 'branchmap_part.tsv' if part else 'branchmap.tsv')
    os.makedirs(os.path.dirname(os.path.abspath(dst)), exist_ok=True)
    with open(dst, 'w', encoding='utf-8') as fh:
        fh.write('\n'.join(out) + '\n')
    print('%d functions checked, %d with rows, %d rows, %d TUs without a build -> %s' % (checked, funcs, hits, nobuild, dst))


if __name__ == '__main__':
    main()

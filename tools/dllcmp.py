"""(esc674/esc676) Score one function of any built DLL(s) against the game and diff OUR two builds against
each other. No compile.

usage: python tools/dllcmp.py 0x<va> <name-substr> <dirA|dll,map> [<dirB|dll,map>] [--game] [--gameB] [--mask]

--mask (esc679, from esc678's mdiff.py) masks absolute addresses and jump targets on both sides of every
diff, so only real differences are listed; --gameB diffs the game against the second build.

A dir holds case.dll+case.map (harness), game.dll+game.map (ltcgfull) or x.dll+x.map (ebxhunt sub); a
relative dir is taken from the repo root. Prints each build's score against the game; with two builds, the
unified diff of their address-masked instruction texts (what our harness context changes relative to the
other context); --game also prints the game's listing diffed against A.

The name must select exactly one map symbol (use a decorated piece such as "OnMessage@C_vt_003A9398").
"""
import difflib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = repo_paths.ROOT
STEMS = ('case', 'game', 'x')


def locate(arg):
    """(dll, map) of a build: `dll,map`, or a directory holding one of case/game/x .dll + .map."""
    if ',' in arg:
        dll, mapf = arg.split(',', 1)
        return dll, mapf
    d = arg if os.path.isabs(arg) else os.path.join(ROOT, arg)
    for stem in STEMS:
        dll, mapf = os.path.join(d, stem + '.dll'), os.path.join(d, stem + '.map')
        if os.path.exists(dll) and os.path.exists(mapf):
            return dll, mapf
    raise FileNotFoundError('no dll/map in %s' % arg)


def pick(syms, name):
    """The one map symbol containing `name`; raises LookupError otherwise."""
    c = [s for s in syms if name in s]
    if len(c) != 1:
        raise LookupError('%d symbols match %r: %s' % (len(c), name, c[:5]))
    return c[0]


def load(arg, name):
    """(instructions, image range) of the symbol matching `name` in build `arg`."""
    dll, mapf = locate(arg)
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    v = syms[pick(syms, name)]
    starts = sorted(set(syms.values()))
    ins = harness.func_insns(text[v - tva:], v, next((s for s in starts if s > v), None))
    return ins, (base, base + 0x1000000)


_game = {}


def game_insns(va):
    """(instructions, image range) of the game's function at va."""
    if 'xbe' not in _game:
        _game['xbe'] = Xbe(repo_paths.orig('default.xbe'))
        _game['starts'] = harness.original_function_starts()
    orig = _game['xbe']
    end = next((f for f in _game['starts'] if f > va), None)
    o = harness.func_insns(harness.orig_code(orig, va, end), va, end)
    return o, (orig.base, orig.base + orig.hdr['size_image'])


def score_of(va, name, build):
    """Score of `name` in `build` against the game's function at va (0 = MATCH)."""
    o, oimg = game_insns(va)
    ins, img = load(build, name)
    return harness.score(o, ins, oimg, img, unresolved(build, img))


def unresolved(build, img):
    """The address range of undefined symbols in a whole-program link (game.dll: ltcgfull, relink, sublinks), for
    harness.score(); None for a harness DLL, where an undefined symbol counts."""
    return (img[0], img[0] + 0x1000) if os.path.basename(locate(build)[0]) == 'game.dll' else None


def texts(ins):
    lo, hi = ins[0].address, ins[-1].address + ins[-1].size
    return [harness.text(i, lo, hi) for i in ins]


_ADDR = re.compile(r'(?<![+\-] )(?<![+\-])0x[0-9a-f]{5,8}\b')


def mask(ts):
    """(esc678/esc679 --mask) instruction texts with absolute addresses and jump targets masked, so that a
    game-vs-ours or harness-vs-ltcgfull diff shows only real differences (call targets become ADDR too)."""
    out = []
    for t in ts:
        if t.startswith('j') or t.startswith('loop'):
            t = t.split()[0] + ' L'
        else:
            t = _ADDR.sub('ADDR', t)
        out.append(t)
    return out


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    args = [a for a in argv if not a.startswith('--')]
    if len(args) < 3:
        sys.exit(__doc__)
    va, name, builds = int(args[0], 16), args[1], args[2:]
    o, oimg = game_insns(va)
    loaded = []
    for b in builds:
        try:
            ins, img = load(b, name)
        except (FileNotFoundError, LookupError) as e:
            sys.exit('%s: %s' % (b, e))
        print('%s: score %d (%d insns, game %d)' % (b, harness.score(o, ins, oimg, img, unresolved(b, img)), len(ins), len(o)))
        loaded.append(ins)
    tx = (lambda ins: mask(texts(ins))) if '--mask' in argv else texts
    if len(loaded) == 2:
        print('--- A vs B (ours vs ours)')
        for line in difflib.unified_diff(tx(loaded[0]), tx(loaded[1]), 'A', 'B', n=2, lineterm=''):
            print(line)
    for flag, idx in (('--game', 0), ('--gameB', 1)):
        if flag in argv and idx < len(loaded):
            print('--- game vs %s' % 'AB'[idx])
            for line in difflib.unified_diff(tx(o), tx(loaded[idx]), 'game', 'AB'[idx], n=2, lineterm=''):
                print(line)


if __name__ == '__main__':
    main()

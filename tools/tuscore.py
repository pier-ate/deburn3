"""(esc675/esc676) Score every annotated function of a TU in a built DLL dir against the game. No compile.

usage: python tools/tuscore.py <tu, e.g. hud/stylisedtext2d.cpp> [dll dir | dll,map] [--save F.json] [--cmp F.json]

Default dir: build/harness/src__<tu> (the TU's last harness build; harness__<tu>.drv for a drv-first driver). Any dir holding case/game/x .dll + .map
works (ltcgfull, ebxhunt sub). Prints `va score name` per function and the matched count.
--save F.json writes {va: score}; --cmp F.json compares against a saved table and prints the functions that
changed (LOST = was 0, GAIN = now 0, better / worse) plus a verdict line: the before/after table for a harness
repair (keep it only with `0 lost`).
If the last build of the TU failed there are no scores: it says so with the first error and ends with exit code 1.
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import callsiteaudit as ca  # noqa: E402
import dllcmp  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT


def candidates(syms, deco, name):
    """Map symbols of one annotated function (decorated name if the annotation has one, else by name)."""
    parts = name.split('::')
    if deco and deco in syms:
        return [deco]
    if deco:
        return [s for s in syms if s.startswith(deco)]
    if len(parts) == 1:
        return [s for s in syms if s.startswith('?%s@@' % name) or s in ('_' + name, name)]
    return [s for s in syms if s.startswith('?%s@%s@@' % (parts[-1], '@'.join(reversed(parts[:-1]))))]


def default_dir(tu):
    """The TU's last harness build. harness.py names it after its first file, which is the driver for a TU whose
    driver has `HARNESS-ORDER: drv-first` (progress.tu_files); src__<tu> is then an old build."""
    stem = os.path.splitext(tu)[0]
    drv = os.path.join(ROOT, 'harness', stem + '.drv.cpp')
    if os.path.exists(drv):
        with open(drv, encoding='utf-8', errors='replace') as f:
            if '// HARNESS-ORDER: drv-first' in f.read():
                return os.path.join(ROOT, 'build', 'harness', 'harness__' + stem.replace('/', '__') + '.drv')
    return os.path.join(ROOT, 'build', 'harness', 'src__' + stem.replace('/', '__'))


def scores(tu, d=None):
    """[(va, score or None, name)] for every annotated function of src/<tu> in build `d`."""
    tu = tu.replace('\\', '/')
    if tu.startswith('src/'):
        tu = tu[4:]
    if not tu.endswith('.cpp'):
        tu += '.cpp'
    dll, mapf = dllcmp.locate(d or default_dir(tu))
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    sstarts = sorted(set(syms.values()))
    img = (base, base + 0x1000000)
    unres = dllcmp.unresolved(d or default_dir(tu), img)
    out = []
    for va, deco, name, _nm in ca.annotated(tu):
        c = candidates(syms, deco, name)
        if len(c) != 1:
            out.append((va, None, '%s (%d symbols)' % (name, len(c))))
            continue
        v = syms[c[0]]
        o, oimg = dllcmp.game_insns(va)
        ins = harness.func_insns(text[v - tva:], v, next((s for s in sstarts if s > v), None))
        out.append((va, harness.score(o, ins, oimg, img, unres), name))
    return out


def why_not(tu, d):
    """What to say when the last build of `d` failed (harness.failed), or None if there is no note of it."""
    note = os.path.join(d, harness.BUILD_ERROR)
    if not os.path.isfile(note):
        return None
    with open(note, encoding='utf-8', errors='replace') as f:
        lines = [ln.strip() for ln in f if ln.strip()]
    first = next((ln for ln in lines if 'error' in ln), lines[0] if lines else '')
    return 'no scores: %s does not build, so there is nothing to compare. First error:\n  %s\n(all of it: %s)' % (tu, first, note)


def compare(before, rows):
    """Lines + (lost, gained) for a saved {va: score} table against fresh rows."""
    lines, lost, gained = [], 0, 0
    for va, sc, name in rows:
        b = before.get('0x%X' % va)
        if b == sc:
            continue
        if b == 0:
            kind, lost = 'LOST', lost + 1
        elif sc == 0:
            kind, gained = 'GAIN', gained + 1
        elif b is None or sc is None:
            kind = 'changed'
        else:
            kind = 'better' if sc < b else 'worse'
        lines.append('%-7s 0x%X %s -> %s  %s' % (kind, va, b, sc, name))
    return lines, lost, gained


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    opt = {}
    for flag in ('--save', '--cmp'):
        if flag in argv:
            i = argv.index(flag)
            opt[flag] = argv[i + 1]
            del argv[i:i + 2]
    if not argv:
        sys.exit(__doc__)
    try:
        rows = scores(argv[0], argv[1] if len(argv) > 1 else None)
    except FileNotFoundError as e:
        sys.exit(why_not(argv[0], argv[1] if len(argv) > 1 else default_dir(argv[0])) or str(e))
    if '--cmp' in opt:
        with open(opt['--cmp'], encoding='utf-8') as f:
            lines, lost, gained = compare(json.load(f), rows)
        for line in lines:
            print(line)
        print('%d/%d score 0; %d changed, %d gained, %d lost' % (
            sum(1 for r in rows if r[1] == 0), len(rows), len(lines), gained, lost))
    else:
        for va, sc, name in rows:
            print('0x%X\t%s\t%s' % (va, '?' if sc is None else sc, name))
        print('%d/%d score 0' % (sum(1 for r in rows if r[1] == 0), len(rows)))
    if '--save' in opt:
        with open(opt['--save'], 'w', encoding='utf-8') as f:
            json.dump({'0x%X' % va: sc for va, sc, _ in rows}, f, indent=0)


if __name__ == '__main__':
    main()

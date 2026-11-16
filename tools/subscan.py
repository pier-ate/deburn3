"""(esc675/esc676) Which single ltcgfull objects change a function's sublink score?

usage: python tools/subscan.py <tu> 0x<va> <name-substr> <group> [<group> ..] [--dir build/ltcgfull]

esc674's sublink method, automated: links <tu> alone, then <tu> + one object at a time from the given
top-level groups (src/ folder names: render, camera, app ..) with `tools/ebxhunt.py sub --ltcgfull` (the
finished whole-program run's objects, no compile, ~4 s each) and prints the objects whose score differs
from <tu> alone. Those are the callee TUs whose real bodies the harness is missing.

Limit (esc675, 0x116E30): finds a context made of one callee TU; when no single object reproduces the
full-link score it is a combination or a property of the full link.
"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dllcmp  # noqa: E402
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT


def objects(obj_dir, groups, tu):
    """TU names (a/b form) of the .obj files of the wanted top-level groups, without `tu` itself."""
    out = []
    for o in sorted(os.listdir(obj_dir)):
        if not o.endswith('.obj') or o.split('__')[0] not in groups:
            continue
        t = o[:-4].replace('__', '/')
        if t != tu:
            out.append(t)
    return out


def score(tu, va, name, extra, d, tag):
    subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'ebxhunt.py'), 'sub', '--ltcgfull', '--dir', d,
                    '--name', tag, tu] + extra, cwd=ROOT, capture_output=True, text=True, timeout=200)
    # esc687: ebxhunt writes its sublinks under $B3_EBXHUNT_WORK when that is set (esc593); read them there.
    work = os.path.abspath(os.environ.get('B3_EBXHUNT_WORK') or os.path.join(ROOT, 'build', 'ebxhunt'))
    try:
        return dllcmp.score_of(va, name, os.path.join(work, 'sub', 'sub_' + tag))
    except (FileNotFoundError, LookupError):
        return -1


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    d = 'build/ltcgfull'
    if '--dir' in argv:
        i = argv.index('--dir')
        d = argv[i + 1]
        del argv[i:i + 2]
    if len(argv) < 4:
        sys.exit(__doc__)
    tu, va, name, groups = argv[0], int(argv[1], 16), argv[2], argv[3:]
    tag = 'scan_%X' % va
    base = score(tu, va, name, [], d, tag)
    print('alone %d' % base, flush=True)
    for t in objects(os.path.join(ROOT, d, 'obj'), groups, tu):
        s = score(tu, va, name, [t], d, tag)
        if s != base:
            print('%s %d' % (t, s), flush=True)
    print('done', flush=True)


if __name__ == '__main__':
    main()

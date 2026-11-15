"""(esc676) Switch a TU's harness from per-driver stand-ins of the 2D batch draws to the real render2d_006.cpp.

usage: python tools/r2d6switch.py                      # list: every TU whose harness defines render2d_006 functions
       python tools/r2d6switch.py <tu> [--apply] [--own] [--link "<libs/flags>"]

esc675 rule 1: a stand-in of Draw2DRects 0x1C7430 / Draw2DTexturedStrip 0x1C7710 / Draw2DFlatRects 0x1C75C0 /
Draw2DColouredVerts / Flush2D that stores its pointer arguments lets the callers' CVec2/CVec4 locals escape. The
faithful context is the real body: a case file harness/<tu>.r2d6.cpp that includes
harness/cg1/render2d/render2d006_real.h (= src/cg1/render2d/render2d_006.cpp whole).

Without --apply: prints the harness definitions (file:line, name) of the TU's closure that collide with a function
render2d_006.cpp defines, and the other TUs that share each file (a shared stand-in file must be switched for all
of them together). With --apply: deletes those definitions (a one-line `// esc676:` note stays in their place)
and writes harness/<tu>.r2d6.cpp. Then build the TU (python tools/progress.py <tu>.cpp) and compare with
tools/tuscore.py --save/--cmp; keep the switch only with 0 lost. LNK2005 on a DATA symbol means the driver also
defines one of render2d_006.cpp's globals: remove that definition by hand.
--own touches only harness/<tu>.*.cpp, never a shared stand-in header: switch the shared definitions off by hand
(widget_standins.h is opt-in: drop the driver's `#define FE_ALLOC` / `FE_FEFREE`; hud_standins.h has no guard yet).
--link overrides the HARNESS-LINK line (default "d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED",
without the libraries when the TU's harness defines a D3D* function itself: LNK2005 against the library's).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import standinaudit as sa  # noqa: E402

ROOT = sa.ROOT
REAL = 'src/cg1/render2d/render2d_006.cpp'
OWN = 'src/cg1/render2d/render2d_006.cpp'


def real_names():
    """Names of the functions render2d_006.cpp defines (out of line)."""
    return {dd['name'] for dd in sa.iter_defs(os.path.join(ROOT, REAL)) if not dd['head'].strip().startswith('static')}


def collisions(src, names):
    """[(path, def)] of the TU's harness closure defining one of `names` (excluding the shared real header)."""
    out = []
    for p in sa.harness_closure(sa.tu_case_files(src)):
        if p.endswith('.r2d6.cpp') or p.endswith('render2d006_real.h'):
            continue
        for dd in sa.iter_defs(p):
            if dd['name'] in names:
                out.append((p, dd))
    return out


def has_r2d6(src):
    return any(p.endswith('.r2d6.cpp') for p in sa.tu_case_files(src))


def span(raw, dd):
    """(start, end) character range of a definition in the raw file: from the start of its first line (return
    type and specifiers) to the newline after its closing brace. iter_defs positions are in the comment-stripped
    text, which keeps offsets (comments are blanked), so they index raw as well."""
    start = raw.rfind('\n', 0, dd['pos']) + 1
    b = raw.find('{', dd['pos'])
    s = sa.strip_comments(raw)
    e = sa.match_brace(s, s.find('{', dd['pos']))
    end = raw.find('\n', e)
    return start, (len(raw) if end < 0 else end + 1), b


def remove_defs(raw, defs):
    """raw with the given definitions (dicts from iter_defs of this file) replaced by a one-line note."""
    for dd in sorted(defs, key=lambda d: -d['pos']):
        start, end, _ = span(raw, dd)
        raw = raw[:start] + '// esc676: %s = the real render2d_006.cpp body (r2d6 case file).\n' % dd['name'] + raw[end:]
    return raw


def main():
    argv = sys.argv[1:]
    names = real_names()
    srcs = [s for s in sa.files('src/**/*.cpp') if sa.rel(s) != OWN]
    if not [a for a in argv if not a.startswith('--')]:
        for src in srcs:
            col = collisions(src, names)
            if col:
                print('%-44s %s %s' % (sa.rel(src)[4:], 'r2d6' if has_r2d6(src) else '    ',
                                       ' '.join(sorted({'%s:%s' % (os.path.basename(p), dd['name']) for p, dd in col}))))
        return
    tu = argv[0].replace('\\', '/')
    link = None
    if '--link' in argv:
        link = argv[argv.index('--link') + 1]
    match = [s for s in srcs if sa.rel(s)[4:-4] == tu.replace('.cpp', '').replace('src/', '')]
    if len(match) != 1:
        sys.exit('%d TUs match %r' % (len(match), tu))
    src = match[0]
    if link is None:
        own_d3d = any(dd['name'].startswith('D3D') for p in sa.harness_closure(sa.tu_case_files(src))
                      for dd in sa.iter_defs(p))
        link = '/FORCE:UNRESOLVED' if own_d3d else 'd3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED'
    col = collisions(src, names)
    byfile = {}
    stem = os.path.basename(src)[:-4] + '.'
    for p, dd in col:
        if '--own' in argv and not os.path.basename(p).startswith(stem):
            print('skipped (--own): %s %s (line %d)' % (sa.rel(p), dd['name'], dd['line']))
            continue
        byfile.setdefault(p, []).append(dd)
    for p, defs in sorted(byfile.items()):
        users = [sa.rel(s)[4:] for s in srcs if s != src and
                 os.path.normcase(p) in {os.path.normcase(q) for q in sa.harness_closure(sa.tu_case_files(s))}]
        print('%s: %s%s' % (sa.rel(p), ', '.join('%s (line %d)' % (dd['name'], dd['line']) for dd in defs),
                            ('   SHARED with ' + ' '.join(users)) if users else ''))
    if '--apply' not in argv:
        return
    for p, defs in byfile.items():
        # iter_defs positions are in the universal-newline text: read the same way, keep the file's line ends
        crlf = b'\r\n' in open(p, 'rb').read()
        raw = open(p, encoding='utf-8', errors='replace').read()
        new = remove_defs(raw, defs)
        with open(p, 'w', encoding='utf-8', newline='\r\n' if crlf else '\n') as f:
            f.write(new)
    base = os.path.join(ROOT, 'harness', sa.rel(src)[4:-4])
    case = base + '.r2d6.cpp'
    if not os.path.exists(case):
        incl = os.path.relpath(os.path.join(ROOT, 'harness', 'cg1', 'render2d', 'render2d006_real.h'),
                               os.path.dirname(case)).replace('\\', '/')
        with open(case, 'w', encoding='utf-8', newline='\n') as f:
            f.write('// %s extra (esc676): the REAL render2d_006.cpp bodies of the 2D batch draws instead of\n'
                    '// pointer-storing stand-ins (esc675 rule 1; see harness/cg1/render2d/render2d006_real.h).\n'
                    '// HARNESS-LINK: %s\n#include "%s"\n' % (os.path.basename(base), link, incl))
        print('wrote', sa.rel(case))


if __name__ == '__main__':
    main()

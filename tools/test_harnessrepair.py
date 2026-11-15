"""Tests for the esc676 harness-repair tools: alignneed.py, r2d6switch.py, dropifdef.py (pure helpers, no build).

run: python tools/test_harnessrepair.py
"""
import os
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import alignneed as alignaudit  # noqa: E402
import dropifdef  # noqa: E402
import r2d6switch  # noqa: E402
import standinaudit as sa  # noqa: E402


def test_has_need():
    assert alignaudit.has_need('{ ALIGN_NEED(); g_fp(); }')
    assert alignaudit.has_need('{ CONV_STACK(a); ALIGN_NEED ( ) ; }')
    assert not alignaudit.has_need('{ CONV_ALIGN_NEED(); g_fp(); }')
    assert not alignaudit.has_need('{ ALIGN_PROVIDER(); }')


def test_classify():
    assert alignaudit.classify('plain', False, [], None) == 'NOVA'
    assert alignaudit.classify('ebp8', False, [], 0x1000) == 'BACKED'
    assert alignaudit.classify('realign16', False, [], 0x1000) == 'BACKED'
    assert alignaudit.classify('plain', True, [], 0x1000) == 'BACKED'
    assert alignaudit.classify('plain', False, ['0x2000'], 0x1000) == 'CALLEE'
    assert alignaudit.classify('plain', False, [], 0x1000) == 'UNBACKED'


SRC = ('// 0x1C69C0\n'
       'static int g_n;\n'
       'void Flush2D()\n'
       '{\n'
       '    g_n = 0;   // } a brace in a comment\n'
       '}\n'
       'static unsigned Pack(int a) { return a << 8; }\n'
       '\n'
       'void Draw2DRects(const int *colour, const int *origin,\n'
       '                 int count)\n'
       '{\n'
       '    if (count) { g_n += *colour + *origin; }\n'
       '}\n'
       'void Keep() { g_n = 1; }\n')


def test_remove_defs():
    with tempfile.TemporaryDirectory() as d:
        p = os.path.join(d, 'x.drv.cpp')
        with open(p, 'w', encoding='utf-8', newline='\r\n') as f:    # CRLF on disk: positions are in LF text
            f.write(SRC)
        defs = [dd for dd in sa.iter_defs(p) if dd['name'] in ('Flush2D', 'Draw2DRects')]
        assert [dd['name'] for dd in defs] == ['Flush2D', 'Draw2DRects']
        raw = open(p, encoding='utf-8').read()
        new = r2d6switch.remove_defs(raw, defs)
    assert new == ('// 0x1C69C0\n'
                   'static int g_n;\n'
                   '// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).\n'
                   'static unsigned Pack(int a) { return a << 8; }\n'
                   '\n'
                   '// esc676: Draw2DRects = the real render2d_006.cpp body (r2d6 case file).\n'
                   'void Keep() { g_n = 1; }\n'), new


def test_dropifdef():
    t = 'a\n#ifdef X  // note\nb\n#if 1\nc\n#endif\n#else\ne\n#endif\nf\n#ifdef Y\ng\n#endif\n'
    new, spans = dropifdef.drop(t, 'X')
    assert new == 'a\n// note\ne\nf\n#ifdef Y\ng\n#endif\n', new
    assert spans == [(2, 9)]
    assert dropifdef.drop('a\nb\n', 'X') == ('a\nb\n', [])
    for bad in ('#ifndef X\n#endif\n', '#define X\n', '#ifdef X\nb\n'):
        try:
            dropifdef.drop(bad, 'X')
            assert False, bad
        except ValueError:
            pass


if __name__ == '__main__':
    for k, v in sorted(globals().items()):
        if k.startswith('test_'):
            v()
            print('ok', k)

"""Tests for tools/tuscore.py, tools/dllcmp.py and tools/subscan.py (pure helpers; no build needed).

run: python tools/test_tuscore.py
"""
import os
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dllcmp  # noqa: E402
import subscan  # noqa: E402
import tuscore  # noqa: E402


def test_candidates():
    syms = {'?Draw@CLine3D@@QAEXXZ': 1, '?Draw@CText3D@@QAEXXZ': 2, '?Flush2D@@YAXXZ': 3, '_HarnessEntry': 4,
            '?Flush2DAll@@YAXXZ': 5}
    assert tuscore.candidates(syms, None, 'CLine3D::Draw') == ['?Draw@CLine3D@@QAEXXZ']
    assert tuscore.candidates(syms, None, 'Flush2D') == ['?Flush2D@@YAXXZ']
    assert tuscore.candidates(syms, None, 'HarnessEntry') == ['_HarnessEntry']
    assert tuscore.candidates(syms, '?Draw@CText3D@@QAEXXZ', 'whatever') == ['?Draw@CText3D@@QAEXXZ']
    assert tuscore.candidates(syms, '?Flush2D', 'x') == ['?Flush2D@@YAXXZ', '?Flush2DAll@@YAXXZ']
    assert tuscore.candidates(syms, None, 'Missing') == []


def test_compare():
    before = {'0x10': 0, '0x20': 50, '0x30': 7, '0x40': 9, '0x50': 0}
    rows = [(0x10, 3, 'a'), (0x20, 0, 'b'), (0x30, 5, 'c'), (0x40, 12, 'd'), (0x50, 0, 'e')]
    lines, lost, gained = tuscore.compare(before, rows)
    assert (lost, gained) == (1, 1)
    assert [ln.split()[0] for ln in lines] == ['LOST', 'GAIN', 'better', 'worse']


def test_locate_and_pick():
    with tempfile.TemporaryDirectory() as d:
        try:
            dllcmp.locate(d)
            assert False, 'expected FileNotFoundError'
        except FileNotFoundError:
            pass
        for n in ('game.dll', 'game.map'):
            open(os.path.join(d, n), 'w').close()
        assert dllcmp.locate(d) == (os.path.join(d, 'game.dll'), os.path.join(d, 'game.map'))
    assert dllcmp.locate('a.dll,b.map') == ('a.dll', 'b.map')
    assert dllcmp.pick({'?A@@YAXXZ': 1, '?B@@YAXXZ': 2}, '?A@') == '?A@@YAXXZ'
    try:
        dllcmp.pick({'?A@@YAXXZ': 1, '?AB@@YAXXZ': 2}, '?A')
        assert False, 'expected LookupError'
    except LookupError:
        pass


def test_objects():
    with tempfile.TemporaryDirectory() as d:
        for n in ('render__streaks.obj', 'render__meshinstances.obj', 'app__feloadtask.obj', 'ai__x.obj',
                  'render__notes.txt'):
            open(os.path.join(d, n), 'w').close()
        assert subscan.objects(d, ['render', 'app'], 'render/meshinstances') == ['app/feloadtask', 'render/streaks']


if __name__ == '__main__':
    for k, v in sorted(globals().items()):
        if k.startswith('test_'):
            v()
            print('ok', k)

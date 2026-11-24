"""Tests for tools/switchcheck.py.

run: python tools/test_switchcheck.py [--build]

The default tests need only orig/default.xbe (no compile). --build also reproduces the 0x674A0 bug in a real
harness build: a scratch copy of src/frontend/flow/C_vt_003AC148.cpp with the old `case 65` (written under
build/test_switchcheck/, src/ untouched) is built with tools/harness.py (which still calls it MATCH: it
masks the tables) and switchcheck must report case 64 and 65 as CASES (~1 min).
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dllcmp  # noqa: E402
import harness  # noqa: E402
import switchcheck as sc  # noqa: E402

ROOT = sc.ROOT
VA = 0x674A0            # FlowOptionsResult: add ecx,-6; cmp ecx,0x47; ja; movzx ecx,[ecx+0x67620]; jmp [ecx*4+0x67604]
BTAB, DTAB = 0x67620, 0x67604


def _patched(read, patches):
    def r(va, n):
        b = bytearray(read(va, n))
        for a, v in patches.items():
            if va <= a < va + n:
                b[a - va] = v
        return bytes(b)
    return r


def test_game_shape():
    gins, _ = dllcmp.game_insns(VA)
    sw = sc.dispatches(gins, sc.game_reader())
    assert len(sw) == 1, sw
    s = sw[0]
    assert (s['btable'], s['table'], s['bias'], s['bound']) == (BTAB, DTAB, 6, 0x47), s
    assert s['cases'][65] == s['default'] and s['cases'][64] != s['default']


def test_case65_bug_detected():
    """Ours = the game with case 64's byte table entry moved to 65 (the draft's `case 65`)."""
    gins, _ = dllcmp.game_insns(VA)
    read = sc.game_reader()
    e64, e65 = read(BTAB + 64 - 6, 1)[0], read(BTAB + 65 - 6, 1)[0]
    bad = _patched(read, {BTAB + 64 - 6: e65, BTAB + 65 - 6: e64})
    rows = sc.check_function(VA, gins, read, gins, bad, True)
    assert [r[1] for r in rows] == ['CASES'], rows
    assert re.match(r'64: i\d+@0x[0-9a-f]+ / def; 65: def / i\d+@0x[0-9a-f]+$', rows[0][4]), rows[0][4]
    same = sc.check_function(VA, gins, read, gins, read, True)
    assert [r[1] for r in same] == ['SAME'], same


def _ins(code, va):
    return list(harness.md.disasm(code, va))


def _jmp(reg_index, table):
    return bytes([0xFF, 0x24, 0x85 + 8 * reg_index]) + table.to_bytes(4, 'little')


def test_plain_dword_table_and_bias_forms():
    """sub eax,2 / cmp eax,3 / ja / jmp [eax*4+T] and lea / dec variants, on hand-assembled code."""
    va = 0x1000
    for pre, bias in ((bytes([0x83, 0xE8, 0x02]), 2),                 # sub eax, 2
                      (bytes([0x83, 0xC0, 0xFE]), 2),                 # add eax, -2
                      (bytes([0x48]), 1),                             # dec eax
                      (bytes([0x8D, 0x41, 0xFD]), 3)):                # lea eax, [ecx - 3]
        head = pre + bytes([0x83, 0xF8, 0x03])                        # cmp eax, 3
        # ja default ; jmp [eax*4+T] ; 4 arms of `ret` ; default `ret` ; table
        ja_at = len(head)
        body_at = ja_at + 2 + 7
        default = va + body_at + 4
        code = head + bytes([0x77, default - (va + ja_at + 2)])
        table = va + body_at + 5
        code += _jmp(0, table) + b'\xC3' * 5
        arms = [va + body_at + i for i in (0, 1, 2, 3)]
        code += b''.join(a.to_bytes(4, 'little') for a in arms)
        ins = harness.func_insns(code, va)
        read = lambda a, n, c=code: c[a - va:a - va + n]
        sw = sc.dispatches(ins, read)
        assert len(sw) == 1 and sw[0]['bias'] == bias and sw[0]['bound'] == 3 and sw[0]['btable'] is None, sw
        assert sorted(sw[0]['cases']) == [bias, bias + 1, bias + 2, bias + 3]
        # ours sends case bias+1 to case bias's arm
        code2 = bytearray(code)
        code2[table - va + 4:table - va + 8] = arms[0].to_bytes(4, 'little')
        read2 = lambda a, n, c=bytes(code2): c[a - va:a - va + n]
        rows = sc.check_function(va, ins, read, ins, read2, True)
        assert rows[0][1] == 'CASES' and rows[0][4].startswith('%d: ' % (bias + 1)), rows


def test_writes():
    ins = _ins(bytes([0x8B, 0xC8]), 0)[0]     # mov ecx, eax
    assert sc._writes(ins, 'ecx') and not sc._writes(ins, 'eax')
    ins = _ins(bytes([0x83, 0xF9, 0x05]), 0)[0]   # cmp ecx, 5
    assert not sc._writes(ins, 'ecx')


def test_register_bound_and_inferred_byte_table():
    """0x1A4260: `mov edi, 0x17 .. cmp eax, edi`; 0x7CF30: `cmp eax, ecx` with ecx set in another block."""
    read = sc.game_reader()
    gins, _ = dllcmp.game_insns(0x1A4260)
    sw = sc.dispatches(gins, read)
    assert sw[0]['bound'] == 0x17 and sw[0]['bias'] == 1 and not sw[0].get('inferred'), sw[0]
    gins, _ = dllcmp.game_insns(0x7CF30)
    sw = [s for s in sc.dispatches(gins, read) if s['btable'] is not None]
    assert sw and all(s['error'] is None and s['cases'] for s in sw), sw
    assert any(s.get('inferred') for s in sw)


def test_partition_groups():
    """NONMATCHING form (0x76FD0 before its fix): ours sends 2/3 where the game sends 3/4."""
    g = {'bias': 0, 'bound': 5, 'btable': None, 'default': 99, 'error': None,
         'cases': {0: 10, 1: 20, 2: 50, 3: 30, 4: 40, 5: 50}}
    o = dict(g, cases={0: 10, 1: 20, 2: 30, 3: 40, 4: 50, 5: 50})
    d = sc.partition_diff(g, o, sorted(g['cases']))
    assert d.startswith('2: game {2,5} / ours {2}'), d
    assert sc.partition_diff(g, dict(g), sorted(g['cases'])) == ''


def build_case65():
    src = os.path.join(ROOT, 'src', 'frontend', 'flow', 'C_vt_003AC148.cpp')
    raw = open(src, encoding='utf-8').read()
    assert raw.count('    case 64:') == 1
    d = os.path.join(ROOT, 'build', 'test_switchcheck')
    os.makedirs(d, exist_ok=True)
    scratch = os.path.join(d, 'C_vt_003AC148.cpp')
    with open(scratch, 'w', encoding='utf-8') as f:
        f.write(raw.replace('    case 64:', '    case 65:'))
    hb = os.path.join(ROOT, 'harness', 'frontend', 'flow')
    files = [scratch, os.path.join(hb, 'C_vt_003AC148.drv.cpp'), os.path.join(hb, 'C_vt_003AC148.state.cpp')]
    r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'harness.py'), *files, '--flags',
                        '/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL'], capture_output=True, text=True, cwd=ROOT,
                       timeout=230)
    m = re.search(r'0x0*674a0\S*\s.*', r.stdout, re.I)
    print('harness on the case-65 copy:', m.group(0) if m else r.stdout[-400:])
    return os.path.join(ROOT, 'build', 'harness', 'build__test_switchcheck__C_vt_003AC148')


def test_build_case65():
    out = build_case65()
    statuses = {VA: 'MATCH'}
    rows = sc.check_tu('frontend/flow/C_vt_003AC148.cpp', statuses, {VA}, build_dir=out)
    kinds = [r[5] for r in rows]
    assert kinds == ['CASES'], rows
    assert rows[0][8].startswith('64: ') and '65: def / ' in rows[0][8], rows[0][8]
    print('switchcheck:', rows[0][5], rows[0][8])


if __name__ == '__main__':
    tests = [test_game_shape, test_case65_bug_detected, test_plain_dword_table_and_bias_forms, test_writes,
             test_register_bound_and_inferred_byte_table, test_partition_groups]
    if '--build' in sys.argv:
        tests.append(test_build_case65)
    for t in tests:
        t()
        print('ok', t.__name__)
    print('all %d tests passed' % len(tests))

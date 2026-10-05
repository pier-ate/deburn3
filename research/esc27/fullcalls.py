"""esc27: direct-call counts of annotated functions in the ltcgfull DLL vs the original (inline/out-of-line view).
usage: python research/esc27/fullcalls.py [dir=build/ltcgfull] [--all]"""
import os, re, sys, glob
sys.path.insert(0, 'tools')
import harness
from xbe import Xbe
d = next((a for a in sys.argv[1:] if not a.startswith(('-', '0x'))), 'build/ltcgfull')
base, tva, text = harness.pe_text(os.path.join(d, 'game.dll'))
syms = harness.map_symbols(os.path.join(d, 'game.map'))
starts = sorted(set(syms.values()))
orig = Xbe('orig/default.xbe'); ost = harness.original_function_starts()
ann = {}
for p in glob.glob('src/**/*.cpp', recursive=True):
    for m in harness.FUNC_RE.finditer(open(p, encoding='utf-8', errors='replace').read()):
        nm = m.group(2) or harness.symbol_hint(m.group(4))
        if nm: ann[int(m.group(1), 16)] = nm
dev = 0; n = 0; rows = []
for va, name in sorted(ann.items()):
    c = [s for s in syms if name in s]
    if len(c) > 1 and name in syms: c = [name]
    if len(c) != 1: continue
    sva = syms[c[0]]
    if not tva <= sva < tva + len(text): continue
    o = harness.func_insns(orig.read_va(va, 4096), va, next((f for f in ost if f > va), None))
    w = harness.func_insns(text[sva - tva:], sva, next((v for v in starts if v > sva), None))
    co, cw = sum(i.mnemonic == 'call' for i in o), sum(i.mnemonic == 'call' for i in w)
    n += 1; dev += abs(co - cw)
    want = [int(a, 16) for a in sys.argv[1:] if a.startswith('0x')]
    if va in want: print(f'{va:#x} {name[:50]} calls orig {co} ours {cw} identical={[ (i.mnemonic) for i in o] == [(i.mnemonic) for i in w]}')
    if co != cw: rows.append(f'{va:#x} {name[:50]} calls orig {co} ours {cw}')
print(f'{n} functions, {len(rows)} with a call-count difference, total |diff| {dev}')
if '--all' in sys.argv: print('\n'.join(rows))

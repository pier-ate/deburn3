"""esc27: which program-size bracket does a TU's harness link fall in? Adds research/esc27/probe_inl.cpp to the
TU's harness and finds the -inlT at which the probe's Normalise is inlined (79 - that = c2's adjustment).
usage: python research/esc27/harnessn.py 0x<va> [...]"""
import os, re, sys, glob, subprocess
sys.path.insert(0, 'tools'); sys.path.insert(0, 'research/esc27')
import harness, tryfn, capstone
ADJ = {64: '+15 (N<=50k)', 69: '+10 (N<=100k)', 74: '+5 (N<=500k)', 82: '-3 (N<=1.5M)', 84: '-5 (N<=2.5M)', 89: '-10'}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
for va in sys.argv[1:]:
    src = tryfn.find_src(int(va, 16))
    rel = os.path.splitext(os.path.relpath(src, os.path.join(harness.ROOT, 'src')))[0]
    cases = [src] + sorted(glob.glob(os.path.join(harness.ROOT, 'harness', rel + '.*.cpp'))) + ['research/esc27/probe_inl.cpp']
    out = os.path.join(harness.ROOT, 'build', 'agent_esc27', 'hn_' + re.sub(r'[\\/]', '_', rel))
    res = []
    for t in [62, 64, 67, 69, 72, 74, 80, 82, 84, 89, 95]:
        os.environ['HARNESS_LINKFLAGS'] = f'/d2:-inlT{t}'
        dll, mapf = harness.build(cases, tryfn.FLAGS, out)
        base, tva, text = harness.pe_text(dll); syms = harness.map_symbols(mapf)
        p = syms['_P_esc27Probe']
        calls = any(i.mnemonic == 'call' for i in md.disasm(text[p - tva:p - tva + 64], p))
        res.append((t, 'call' if calls else 'inl'))
        if not calls:
            break
    print(va, rel, res, 'adj', ADJ.get(res[-1][0], '?') if res[-1][1] == 'inl' else '?', flush=True)

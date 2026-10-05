"""esc27 inliner experiments: build a synthetic /GL program, link /LTCG, report which helper calls stay out of line.
usage: python research/esc27/exp.py <name> <srcdir> [linkflags...]
  srcdir holds *.cpp (compiled /GL with harness flags) - every extern "C" function named P_* is probed.
Prints, per probed function, the out-of-line calls it makes (by map symbol)."""
import os, re, sys, glob, struct
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', '..', 'tools'))
import harness, capstone
name, srcdir, extra = sys.argv[1], sys.argv[2], sys.argv[3:]
out = os.path.join(harness.ROOT, 'build', 'agent_esc27', name)
os.makedirs(out, exist_ok=True)
flags = os.environ.get("EXPFLAGS", "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL")
objs = [harness.compile_obj(c, flags, os.path.join(out, os.path.basename(c)[:-4] + '.obj'))
        for c in sorted(glob.glob(os.path.join(srcdir, '*.cpp')))]
sup = harness.build_support(out)
dll, mapf = harness.link_dll(objs, sup, flags, out, extra)
syms = harness.map_symbols(mapf)
base, tva, code = harness.pe_text(dll)
rev = {v: k for k, v in syms.items()}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
probes = sorted((v, k) for k, v in syms.items() if k.startswith('_P_'))
tot = 0
for va, k in probes:
    calls = []
    end = min([v for v in syms.values() if v > va] + [va + 4000])
    for i in md.disasm(code[va - tva:end - tva], va):
        if i.mnemonic == 'call' and i.op_str.startswith('0x'):
            calls.append(rev.get(int(i.op_str, 16), i.op_str).split('@')[0])
    tot += len(calls)
    if '-q' not in os.environ.get('EXPQ', ''):
        print(f'{k[1:]:<14} calls={len(calls)} {" ".join(calls)}')
print('TOTAL out-of-line calls', tot)

"""esc27: where does the game inline vs call CVec4 helpers? Scans game .text (0x11000-0x1CF05E)
for out-of-line calls and inlined copies (pattern match) and groups them by tu_split TU."""
import struct, sys, csv, bisect, capstone, collections
d = open('orig/default.xbe', 'rb').read()
base = struct.unpack_from('<I', d, 0x104)[0]
secha = struct.unpack_from('<I', d, 0x120)[0]
fl, sva, vsz, raw, rsz = struct.unpack_from('<IIIII', d, secha - base)
LO, HI = 0x11000, 0x1CF05E
code = d[raw + LO - sva: raw + HI - sva]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
tus = []
for r in csv.DictReader(open('config/tu_split.csv')):
    tus.append((int(r['start_va'], 16), int(r['end_va'], 16), r['tu_index'], r['provisional_path']))
tus.sort(); starts = [t[0] for t in tus]
def tu(va):
    i = bisect.bisect_right(starts, va) - 1
    return tus[i] if i >= 0 and va < tus[i][1] else (0, 0, '?', '?')
ins = []
off = 0
while off < len(code):
    got = False
    for i in md.disasm(code[off:off + 0x4000], LO + off):
        ins.append((i.address, i.mnemonic, i.op_str)); got = True
        last = i.address + i.size
    if not got:
        off += 1; continue
    off = last - LO
helpers = {int(a, 16): n for a, n in [x.split('=') for x in sys.argv[1].split(',')]}
calls = collections.defaultdict(lambda: collections.Counter())
inl = collections.defaultdict(lambda: collections.Counter())
for k, (a, m, o) in enumerate(ins):
    if m == 'call' and o.startswith('0x'):
        t = int(o, 16)
        if t in helpers and not (t <= a < t + 0x60):
            calls[helpers[t]][tu(a)[2:]] += 1
    if m == 'sqrtss':
        w = ins[max(0, k - 12):k + 8]
        if sum(1 for x in w if x[1] == 'shufps' and x[2].endswith('0x39')) >= 2 and any(x[1] == 'divss' for x in w[12:]):
            inl['Normalise'][tu(a)[2:]] += 1
    if m == 'shufps' and o.endswith('0x39'):
        w = ins[k:k + 6]
        prev = ins[max(0, k - 4):k]
        if any(x[1] == 'shufps' and x[2].endswith('0x39') for x in w[1:]) and not any(x[1] == 'shufps' and x[2].endswith('0x39') for x in prev) \
           and not any(x[1] == 'sqrtss' for x in ins[k:k + 9]) and any(x[1] == 'mulps' for x in prev):
            inl['Dot'][tu(a)[2:]] += 1
for h in sorted(set(list(calls) + list(inl))):
    keys = sorted(set(calls[h]) | set(inl[h]), key=lambda t: int(t[0]) if t[0] != '?' else -1)
    print(f'== {h}: calls {sum(calls[h].values())} inlined~{sum(inl[h].values())}')
    for t in keys:
        print(f'  tu{t[0]:>4} {t[1]:<45} call {calls[h][t]:3d}  inl {inl[h][t]:3d}')

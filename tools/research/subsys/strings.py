import sys, csv, re, struct, bisect, pickle, collections
sys.path.insert(0, 'tools')
from xbe import Xbe
import capstone
x = Xbe('orig/default.xbe')
secs = {s['name']: s for s in x.sections}
PR = set(range(0x20, 0x7f)) | {9, 10, 13}

def ascii_strings(name):
    s = secs[name]; b = x.d[s['raw']:s['raw']+s['rsize']]; out = []
    i = 0; n = len(b)
    for m in re.finditer(rb'[\x09\x0a\x0d\x20-\x7e]{4,}\x00', b):
        txt = m.group()[:-1]
        # require at least 3 alnum/punct non-space chars and some letter
        if not re.search(rb'[A-Za-z0-9]', txt): continue
        out.append((s['va']+m.start(), 'ascii', txt.decode('latin1')))
    return out

def utf16_strings(name):
    s = secs[name]; b = x.d[s['raw']:s['raw']+s['rsize']]; out = []
    for m in re.finditer(rb'(?:[\x09\x0a\x0d\x20-\x7e\xa0-\xff]\x00){4,}\x00\x00', b):
        if m.start() % 2: continue
        txt = m.group()[:-2].decode('utf-16le')
        if not re.search(r'[A-Za-z]', txt): continue
        out.append((s['va']+m.start(), 'utf16le', txt))
    return out

raw = []
for n in ('.rdata', '.data'):
    raw += ascii_strings(n) + utf16_strings(n)
# reference targets: datarefs + code imm/disp + aligned data pointers
reft = set()
for r in csv.DictReader(open('build/map/datarefs.csv')):
    reft.add(int(r['target_va'], 16))
md0 = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
for n in ('.rdata', '.data'):
    s_ = secs[n]; b_ = x.d[s_['raw']:s_['raw']+s_['rsize']]
    for v in struct.unpack_from('<%dI' % (len(b_)//4), b_):
        if 0x36B7C0 <= v < 0x76B940: reft.add(v)
t_ = secs['.text']; tb = x.d[t_['raw']:t_['raw']+0x1CF05E-0x11000]
for o in range(len(tb)-3):
    v = int.from_bytes(tb[o:o+4], 'little')
    if 0x36B7C0 <= v < 0x3B2360+0x6844c: reft.add(v)
def good(t):
    if len(set(t)) <= 2: return False
    al = sum(c.isalnum() for c in t); le = sum(c.isalpha() for c in t)
    return le >= 3 and al / len(t) >= 0.6
strs = []
for va, enc, t in raw:
    w = 2 if enc == 'utf16le' else 1
    cuts = sorted(set([0] + [k for k in range(w, len(t)*w, w) if va + k in reft]))
    for i, c in enumerate(cuts):
        e = cuts[i+1] if i+1 < len(cuts) else len(t)*w
        sub = t[c//w:e//w] if i+1 < len(cuts) else t[c//w:]
        sva = va + c
        if i + 1 < len(cuts):  # pieces before a cut are prefixes of a longer string; only keep the referenced tail pieces
            continue
        if len(sub) < 4: continue
        if sva in reft or (good(sub) and (sva % 4 == 0 or len(sub) >= 8)):
            strs.append((sva, enc, sub))
        # also keep the full run if a suffix was cut and the head is a good aligned string
    if len(cuts) > 1 and cuts[0] == 0 and va in reft and len(t) >= 4:
        strs.append((va, enc, t))
strs = sorted(set(strs))
# drop ascii false-positives that are inside a utf16 string (impossible since NUL interleave) - fine
addr = {va: (enc, t) for va, enc, t in strs}
print('strings', len(strs), collections.Counter(e for _, e, _ in strs))

funcs = sorted((int(r['va'], 16), int(r['size'])) for r in csv.DictReader(open('build/map/functions.csv')))
fstarts = [f[0] for f in funcs]
def func_of(va):
    i = bisect.bisect_right(fstarts, va) - 1
    if i >= 0 and funcs[i][0] <= va < funcs[i][0] + max(funcs[i][1], 1): return funcs[i][0]
    return None

refs = collections.defaultdict(set)
for r in csv.DictReader(open('build/map/datarefs.csv')):
    t = int(r['target_va'], 16)
    if t in addr: refs[t].add(int(r['func_va'], 16))
n_dr = sum(len(v) for v in refs.values())
# code scan: all 4-byte immediates/displacements in game .text functions
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True
text = secs['.text']
extra = 0
allimm = collections.defaultdict(set)   # every imm32 / disp32 pointing into rdata/data -> funcs  (for clustering)
for fva, fsz in funcs:
    if not (0x11000 <= fva < 0x1CF05E) or fsz <= 0: continue
    code = x.d[text['raw'] + fva - text['va']: text['raw'] + fva - text['va'] + fsz]
    for ins in md.disasm(code, fva):
        for op in ins.operands:
            v = None
            if op.type == capstone.x86.X86_OP_IMM: v = op.imm & 0xffffffff
            elif op.type == capstone.x86.X86_OP_MEM: v = op.mem.disp & 0xffffffff
            if v is None: continue
            if 0x36B7C0 <= v < 0x76B940: allimm[v].add(fva)
            if v in addr and fva not in refs[v]:
                refs[v].add(fva); extra += 1
print('datarefs hits', n_dr, 'extra from scan', extra)
# also pointer tables in data: 4-byte aligned pointers to strings, record containing location
ptrs = collections.defaultdict(list)
for n in ('.rdata', '.data'):
    s = secs[n]; b = x.d[s['raw']:s['raw']+s['rsize']]
    for o in range(0, len(b) - 3, 4):
        v = struct.unpack_from('<I', b, o)[0]
        if v in addr: ptrs[v].append(s['va'] + o)
pickle.dump(dict(strs=strs, refs=dict(refs), ptrs=dict(ptrs), allimm=dict(allimm)), open('build/agent_subsys/strings.pkl', 'wb'))
with open('build/map/strings.csv', 'w', newline='', encoding='utf-8') as f:
    w = csv.writer(f); w.writerow(['va', 'encoding', 'text', 'referencing_funcs'])
    for va, enc, t in strs:
        w.writerow([f'0x{va:08x}', enc, t, ' '.join(f'0x{v:08x}' for v in sorted(refs.get(va, ())))])
print('with refs', sum(1 for va,_,_ in strs if refs.get(va)), 'ptr-referenced', len(ptrs))

# ---- second pass: strings reachable through pointer tables ----
codeRef = collections.defaultdict(set)
for r in csv.DictReader(open('build/map/datarefs.csv')):
    codeRef[int(r['target_va'], 16)].add(int(r['func_va'], 16))
for v, fs in allimm.items(): codeRef[v] |= fs
def isptr(a):
    try: v = struct.unpack('<I', x.read_va(a, 4))[0]
    except Exception: return False
    return 0x36B7C0 <= v < 0x3B2360 + 0x6844c
tbl = collections.defaultdict(set)
for sva, locs in ptrs.items():
    if refs.get(sva): continue
    for p in locs:
        a = p; steps = 0
        while steps < 512:
            hit = {f for f in codeRef.get(a, ()) if 0x11000 <= f < 0x1CF05E or True}
            if hit:
                tbl[sva] |= {(f, a) for f in hit}; break
            # allow struct records: step back 4 bytes regardless of whether previous dword is a pointer, but stop at 2 consecutive zero dwords
            a -= 4; steps += 1
            try:
                if x.read_va(a, 8) == b'\0' * 8: break
            except Exception: break
print('table-reached strings', len(tbl))
with open('build/map/strings.csv', 'w', newline='', encoding='utf-8') as f:
    w = csv.writer(f); w.writerow(['va', 'encoding', 'text', 'referencing_funcs'])
    for va, enc, t in strs:
        items = [f'0x{v:08x}' for v in sorted(refs.get(va, ()))]
        items += [f'0x{fv:08x}@tbl0x{ta:08x}' for fv, ta in sorted(tbl.get(va, ()))]
        w.writerow([f'0x{va:08x}', enc, t, ' '.join(items)])
pickle.dump(dict(tbl=dict(tbl)), open('build/agent_subsys/tbl.pkl', 'wb'))

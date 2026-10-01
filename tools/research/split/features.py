# Build per-function features for the TU split. Output: build/agent_split/features.pkl
import sys, pickle, struct
sys.path.insert(0, 'C:/Users/user/Projects/burnout3recomp/build/agent_split')
sys.path.insert(0, 'C:/Users/user/Projects/burnout3recomp/tools')
from common import *
from segown import *
from xbe import Xbe

X = Xbe(ROOT + 'orig/default.xbe')
F = Funcs()
N = len(F.starts)
st_index = {v: i for i, v in enumerate(F.starts)}

# code bytes without trailing int3 padding
text = X.read_va(GAME_LO, GAME_HI - GAME_LO)
code_end = []
for i in range(N):
    s, e = F.starts[i], F.ends[i]
    j = e
    while j > s and text[j - 1 - GAME_LO] == 0xCC:
        j -= 1
    code_end.append(j)

R = load_relocs()
calls = collections.defaultdict(set)      # caller idx -> callee idx
callers = collections.defaultdict(set)    # callee idx -> caller idx
fptr = collections.defaultdict(set)       # function idx -> function idx referenced as pointer (DIR32 in code)
drefs = collections.defaultdict(set)      # func idx -> data addresses (.rdata/.data/.bss)
data_users = collections.defaultdict(set) # data addr -> func idx
for s, t, tg, k in R:
    if not (GAME_LO <= s < GAME_HI):
        continue
    i = F.idx(s)
    if GAME_LO <= tg < GAME_HI:
        j = st_index.get(tg)
        if j is None or j == i:
            continue
        if t == 'REL32':
            calls[i].add(j); callers[j].add(i)
        else:
            fptr[i].add(j)
    elif 0x36B7C0 <= tg < 0x76B940:
        drefs[i].add(tg); data_users[tg].add(i)

# vtables
VT = list(csv.DictReader(open(ROOT + 'config/vtables.csv')))
slots = collections.defaultdict(list)
for r in csv.DictReader(open(ROOT + 'config/vtable_slots.csv')):
    slots[H(r['vtable_va'])].append(H(r['func_va']))
# trivial functions: <= 10 bytes of code
def trivial(j):
    return code_end[j] - F.starts[j] <= 10
vt_info = {}
for r in VT:
    v = H(r['vtable_va'])
    fs = [st_index[f] for f in slots[v] if f in st_index]
    ctors = [H(c) for c in r['ctor_vas'].split(';') if c.strip()] if r['ctor_vas'] else []
    vt_info[v] = dict(id=r['class_id'], name=r['placeholder_name'], slots=fs,
                      nontriv=[j for j in fs if not trivial(j)], ctors=ctors, n=int(r['n_slots']), notes=r['notes'])
# vtable install sites: code refs to vtable addresses
vt_install = collections.defaultdict(set)
for i, ds in drefs.items():
    for d in ds:
        if d in vt_info:
            vt_install[d].add(i)

# segments
D = seg_dests()
K = len(D)
seg_bss = []
for k, ds in enumerate(D):
    b = [x for x in ds if x >= BSS0]
    seg_bss.append((min(b), max(b) + 4) if b else None)
# ownership intervals: bss hulls (contiguous), plus .data dest clusters
own = []
for k, h in enumerate(seg_bss):
    if h:
        own.append((h[0], h[1], k, 'bss'))
    for c in clusters([x for x in D[k] if x < BSS0], 0x40):
        own.append((c[0], c[1] + 4, k, 'data'))
own.sort()
# seg 0: g_raceObj 0x4A71A0 .. 0x4D53C0
own.append((0x4A71A0, 0x4D53C0, 0, 'bss'))
own.sort()
# fix: bss region from seg 0 .. seg 1 is contiguous
ctor_seg = {0: 0x15790, 93: 0x4D990, 109: 0x603A0, 113: 0x63B80, 115: 0x64230, 337: 0xFC3D0, 370: 0x134F80, 498: 0x1A9930}

segrows = load_segs()
# strings
strings = {}
for r in csv.DictReader(open(ROOT + 'build/map/strings.csv')):
    strings[H(r['va'])] = r['text']

subs = [(H(r['start_va']), H(r['end_va']), r['subsystem'], r['confidence']) for r in csv.DictReader(open(ROOT + 'config/subsystems/subsystem_ranges.csv'))]

pickle.dump(dict(starts=F.starts, ends=F.ends, code_end=code_end, calls=dict(calls), callers=dict(callers),
                 fptr=dict(fptr), drefs=dict(drefs), data_users=dict(data_users), vt_info=vt_info,
                 vt_install=dict(vt_install), seg_dests=D, seg_bss=seg_bss, own=own, ctor_seg=ctor_seg,
                 segrows=segrows, strings=strings, subs=subs),
            open(ROOT + 'build/agent_split/features.pkl', 'wb'))
print('funcs', N, 'segs', K, 'own', len(own), 'calls', sum(len(v) for v in calls.values()))

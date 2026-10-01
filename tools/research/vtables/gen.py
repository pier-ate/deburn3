from interp import *
import csv as _csv
stores, calls, entry_c = pickle.load(open('interp.pkl','rb'))
objvt, objsrc = pickle.load(open('objs.pkl','rb'))
starts_d, drefs = pickle.load(open('starts.pkl','rb'))
fams = pickle.load(open('fams.pkl','rb'))
RET = pickle.load(open('retsig.pkl','rb'))
lower, upper = pickle.load(open('sizes.pkl','rb'))
stride = pickle.load(open('strides.pkl','rb'))
att = pickle.load(open('attrib.pkl','rb'))
edges = pickle.load(open('edges.pkl','rb'))
STRS = pickle.load(open('strs.pkl','rb'))
FNTABLES = {0x3a7adc, 0x3a7b18, 0x3a7b80, 0x3a7bcc}
CONT = {  # store function -> (container global, ctor, this-reg)
 0x15790: (0x4A71A0, 'g_raceObj'), 0x15900: (0x4A71A0, 'g_raceObj'),
 0x603a0: (0x54FF30, 'g_obj_54FF30'), 0x63b80: (0x559390, 'g_obj_559390'), 0x64230: (0x567170, 'g_obj_567170'),
 0xfc3d0: (0x572980, 'g_obj_572980'), 0x134f80: (0x40E120, 'g_obj_40E120'), 0x134fe0: (0x40E120, 'g_obj_40E120'),
 0x1a9930: (0x60EA00, 'g_obj_60EA00'), 0x1a99f0: (0x60EA00, 'g_obj_60EA00'),
}
# loop-built arrays (not resolvable by the linear interpreter): vt -> (container, offset of element 0, count, stride)
ARRAYS = {
 0x3aa0e0: (0x4A71A0, 0x28980, 2, 0xC50),
 0x3b1160: (0x60EA00, 0x3c910+0x1cb80, 2, 0x4ad0), 0x3b1240: (0x60EA00, 0x3c910+0x26120, 5, 0x1580),
 0x3b1138: (0x60EA00, 0x3c910+0x2cca0, 5, 0x1560), 0x3b11ec: (0x60EA00, 0x3c910+0x33780, 64, 0x2430),
 0x3b1120: (0x60EA00, 0x3c910+0xc4380, 32, 0x780), 0x3b1108: (0x60EA00, 0x3c910+0xd3380, 64, 0x4e0),
 0x3ac6e8: (0x572980, 0x9a60, 8, 0x4db0),
}
vts = sorted(v for v in VT if v not in FNTABLES)
cid = {v: f'V{i+1:03d}' for i,v in enumerate(vts)}
famid = {}
for k,(root, members) in enumerate(sorted(((r,m) for r,m in fams.items()), key=lambda x: min(x[1]))):
    pass
fam_of = {}
fi = 0
for root, members in sorted(fams.items(), key=lambda x: min(x[1])):
    members = [m for m in members if m in cid]
    if len(members) > 1:
        fi += 1
        for m in members: fam_of[m] = f'F{fi:02d}'
use = collections.defaultdict(set)
for v in vts:
    for s in VT[v]['slots']: use[s].add(v)
def famkey(v): return fam_of.get(v, v)
def trivial(f):
    b = D.get(f, []); return len(b) <= 3 and sum(x[1] for x in b) <= 10
# interface signature groups
sig_groups = collections.defaultdict(list)
for v in vts: sig_groups[tuple(map(str,RET[v]))].append(v)
iface = {}
ii = 0
for sig, members in sorted(sig_groups.items(), key=lambda x: min(x[1])):
    if len(members) > 1:
        ii += 1
        for m in members: iface[m] = f'I{ii:02d}'
ctor_sites = collections.defaultdict(list)
for f,a,ma,v,dst in stores:
    pm = parse_mem(dst)
    if ma and ma[0]=='a': where = f'{ma[1]}+{ma[2]:#x}'
    elif ma and ma[0]=='c': where = f'{pm[0]}+{pm[1]:#x}' if pm and pm[0] else f'[{ma[1]:#x}]'
    else: where = dst.replace('dword ptr ','')
    ctor_sites[v].append((f, a, where))
base_of = {}
for (b,d,f),n in edges.items(): base_of[d] = b
attcount = collections.Counter()
for f,a,n,vs,how in att:
    for v in vs: attcount[v] += 1
inst = collections.defaultdict(list)
for k,vs_ in objvt.items():
    for v in vs_: inst[v].append(k)
rows = []; slotrows = []
for v in vts:
    d = VT[v]; n = len(d['slots'])
    for i,s in enumerate(d['slots']): slotrows.append((f'{v:#010x}', i, f'{s:#010x}'))
    # ctor sites
    cs = ctor_sites.get(v, [])
    ctor_vas = ';'.join(sorted(set(f'{f:#x}' for f,a,w in cs)))
    # instances
    notes = []
    container = None
    is_container_root = False
    for f,a,w in cs:
        if f in CONT: container = CONT[f]
    if v in ARRAYS:
        cb, o, cnt, st = ARRAYS[v]
        notes.append(f'{cnt} instances at {cb:#x}+{o:#x} stride {st:#x}')
    elif inst.get(v):
        groups = collections.defaultdict(list)
        for x in sorted(inst[v]):
            srcf = None
            for t in objsrc.get(x, []):
                if t and t[0] != 'static-data': srcf = int(t[0], 16)
            groups[CONT.get(srcf) if srcf else None].append(x)
        for cont_, addrs in groups.items():
            if cont_:
                notes.append(f'{len(addrs)} instance(s) in {cont_[1]} ({cont_[0]:#x}) at +' + ',+'.join(f'{x-cont_[0]:#x}' for x in addrs[:6]) + ('...' if len(addrs)>6 else ''))
                if 0 in [x-cont_[0] for x in addrs]: is_container_root = True
            else:
                notes.append(f'{len(addrs)} static .data instance(s) at ' + ','.join(f'{x:#x}' for x in addrs[:6]) + ('...' if len(addrs)>6 else ''))
    elif cs:
        notes.append('stored at ' + ','.join(sorted(set(f'{f:#x}[{w}]' for f,a,w in cs)))[:200])
    if d['ref'] == 'data' and not inst.get(v): notes.append('referenced only from .data')
    # size
    lo = lower[v][0]; up = upper.get(v)
    st = None
    if v in ARRAYS: st = ARRAYS[v][3]
    elif stride.get(v): st = min(stride[v])
    if is_container_root:
        up = None; notes.append('this class IS the container global (vptr at +0); its other polymorphic members are nested inside it')
    if st: size = f'{st:#x}'
    elif up and up >= lo: size = f'{lo:#x}-{up:#x}' if lo else f'<={up:#x}'
    elif up and up < lo: size = f'>={lo:#x}'; notes.append(f'next member at +{up:#x} lies inside this object (nested member)')
    else: size = f'>={lo:#x}' if lo else ''
    # code range: own non-trivial slot functions
    fk = famkey(v)
    uniq = [s for s in set(d['slots']) if not trivial(s) and use[s]=={v} and GAME[0] <= s < GAME[1]]
    own = [s for s in set(d['slots']) if not trivial(s) and all(famkey(u)==fk for u in use[s]) and GAME[0] <= s < GAME[1]]
    rng = f'{min(uniq):#x}-{max(uniq):#x}' if uniq else (f'{min(own):#x}-{max(own):#x}' if own else '')
    if uniq and len(own) > len(uniq): notes.append(f'family-shared methods span {min(own):#x}-{max(own):#x}')
    if v in fam_of: notes.append(f'family {fam_of[v]} (shares non-trivial slot functions)')
    if v in iface: sigs = "/".join(map(str,RET[v][:10])) + ('/...' if len(RET[v])>10 else ''); notes.append(f'interface {iface[v]} (arg-bytes per slot: {sigs})')
    if attcount[v]: notes.append(f'{attcount[v]} attributed virtual call sites')
    sl = [k for k,_ in STRS.get(v, collections.Counter()).most_common(3)]
    if sl: notes.append('strings: ' + ' | '.join(s[:40] for s in sl))
    rows.append(dict(vtable_va=f'{v:#010x}', n_slots=n, class_id=cid[v], placeholder_name=f'C_vt_{v:08X}',
                     ctor_vas=ctor_vas, dtor_va='', base_class_id=cid.get(base_of.get(v),'') if v in base_of else '',
                     size_estimate=size, code_range=rng, notes='; '.join(notes)))
pickle.dump((rows, cid, fam_of, iface), open('gen.pkl','wb'))
print(len(rows), len(slotrows))
NAMES = {
 0x3a9fa4: ('CValueDB', 'NAME EVIDENCE (descriptive; original class name unknown): the tuning registry documented in docs/research/subsystems.md section 5 - slot1 Remove(entry), slot2 Apply(entry), slot3 IsFileEnabled(cfgPath) = CRC (0x1AF250) + binary search of the Data/vdb.xml file table at +0xE528/+0xE52C; all registrations pass "../Export/ValueDB/*.cfg" paths'),
 0x3a9b04: ('CPad', 'NAME EVIDENCE (descriptive): exactly 4 instances (one per controller port) at g_raceObj+0x7104 stride 0x120; slot2 0x1B5650 calls XPP/XInput code at 0x363CF9; methods sit in the input region 0x1B50C0-0x1B5880'),
 0x3ad130: ('CVehicleAudio', 'NAME EVIDENCE: methods reference ValueDB section "VehicleAudio" and "../Export/ValueDB/VehicleAudio/%s.cfg" plus engine/turbo tuning keys'),
 0x3ad15c: ('CVehicleAudioAI', 'NAME EVIDENCE: methods reference ValueDB section "VehicleAudioAI" and "../Export/ValueDB/VehicleAudioAI/%s.cfg"; 5 instances (AI cars)'),
}
HINTS = {
 0x3b1188: 'role hint: entity/vehicle base class; explicit base of V-derived 0x3b1138/0x3b1160/0x3b11ec/0x3b1240 (ctor 0x1a99f0 stores this vtable, constructs sub-arrays via vector-ctor 0x11000, then overwrites with derived vtable)',
 0x3b1160: 'role hint: 2 instances (one per split-screen player?) of the 0x3b1188 hierarchy, size 0x4ad0',
 0x3b11ec: 'role hint: 64 instances, size 0x2430 (traffic-sized pool)',
 0x3ac6f8: 'role hint: EA online lobby/session client (53 virtuals; methods reference protocol tags NAME/PASS/GTAG/KICK/LANG/FORCE etc.)',
 0x3ac7cc: 'role hint: companion of 0x3ac6f8 in the same container (online)',
 0x3ac6e8: 'role hint: network endpoint/socket helper (formats "%d.%d.%d.%d"); 8 instances',
 0x3ad174: 'role hint: DSP effects loader ("Sound/DSP/B3XboxFx.bin"); static .data instance at 0x40b310',
 0x3a9e7c: 'role hint: game-flow state that loads Data/Frontend.txd and Data/stagehed.bin (front-end state?)',
 0x3ac034: 'role hint: loads localised Data/Global??.bin + Data/Head??.bin (En/Sp/Du)',
 0x3a9aec: 'role hint: small reusable component (size 0x50, methods 0x1c8720-0x1c8850, end of game code), embedded in many containers',
 0x3aa0e0: 'role hint: per-player sub-object (2x at g_raceObj+0x28980, stride 0xC50); ctor 0x15900 (this=ecx) F03 state-machine owner: base slot0 0x1b4170 walks a table of 16-byte {u64 key, child offset,...} entries and sends message 0 to each child I01 state; also builds I04 5-slot members (methods 0x159750-0x160080)',
 0x3ac188: 'role hint: F03 state-machine owner (g_obj_567170 itself, ctor 0x64230 this=eax) holding 57 I01 state objects; states reference "Unlock All"/"Show All Race Awards" and car-class tags (front-end/debug menus)',
 0x3aae00: 'role hint: F03 state-machine owner, static .data object at 0x3f9a30 followed by its I01 state objects (0x3f9a48..0x3f9ae0)',
 0x3aae28: 'role hint: F03 state-machine owner, static .data object at 0x3f9ba0 followed by its I01 state objects (0x3f9bb8..0x3f9c28)',
 0x3a9048: 'role hint: member of 16-class "rules/mode" family in g_raceObj (+0x2d9a0..+0x2e0d0); slot 10 returns a per-class id',
}
for r in rows:
    v = int(r['vtable_va'],16)
    if v in NAMES:
        r['placeholder_name'] = NAMES[v][0]; r['notes'] = NAMES[v][1] + '; ' + r['notes']
    if v in HINTS: r['notes'] = HINTS[v] + '; ' + r['notes']
cols = ['vtable_va','n_slots','class_id','placeholder_name','ctor_vas','dtor_va','base_class_id','size_estimate','code_range','notes']
with open(r'C:\Users\user\Projects\burnout3recomp\config\vtables.csv','w',newline='') as fh:
    w = _csv.DictWriter(fh, cols); w.writeheader(); w.writerows(rows)
with open(r'C:\Users\user\Projects\burnout3recomp\build\map\vtable_slots.csv','w',newline='') as fh:
    w = _csv.writer(fh); w.writerow(['vtable_va','slot','func_va']); w.writerows(slotrows)

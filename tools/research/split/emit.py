# Emit config/tu_split.csv from split.pkl
import sys, pickle, re, bisect
sys.path.insert(0, 'C:/Users/user/Projects/burnout3recomp/build/agent_split')
from common import *

FE = pickle.load(open(ROOT + 'build/agent_split/features.pkl', 'rb'))
A = pickle.load(open(ROOT + 'build/agent_split/aff.pkl', 'rb'))
D = pickle.load(open(ROOT + 'build/agent_split/dp.pkl', 'rb'))
S = pickle.load(open(ROOT + 'build/agent_split/split.pkl', 'rb'))
st = FE['starts']; N = len(st); ce = FE['code_end']; cross = A['cross']; EV = D['EV']
pieces = S['pieces']; plab = S['plab']; cuts = S['cuts']; core = S['core']
segrows = FE['segrows']
K = 527

# ---- subsystem -> directory ----
SUBDIR = [
    ('core/math', 'core'), ('app tasks', 'app'), ('game-mode classes: shared', 'game'), ('startup + game object', 'game'),
    ('game-state object', 'game'), ('save game', 'game'), ('player profiles', 'profile'), ('rumble', 'input'),
    ('disc error', 'app'), ('profiles + lock', 'profile'), ('game-mode rule', 'gamemodes'), ('track game-data', 'track'),
    ('rendering', 'render'), ('in-game HUD', 'hud'), ('event records', 'game'), ('frontend framework', 'frontend'),
    ('frontend menu-flow', 'frontend/flow'), ('frontend screens (offline', 'frontend/screens'),
    ('frontend screens (online', 'frontend/online'), ('online stats', 'online'), ('frontend widgets', 'frontend/widgets'),
    ('frontend 3D', 'frontend/render'), ('online game session', 'net'), ('world entities', 'vehicle'),
    ('traffic vehicles', 'traffic'), ('physics / collision world', 'physics'), ('vehicle physics tuning', 'physics'),
    ('audio (sound', 'audio'), ('asset lists', 'assets'), ('players + camera', 'camera'), ('camera tuning', 'camera'),
    ('race management', 'race'), ('AI drivers', 'ai'), ('boost bar', 'score'), ('in-game visual', 'fx'),
    ('collision response', 'physics'), ('world environment', 'world'), ('vehicle models', 'vehicle'),
    ('scoring', 'score'), ('track bloom', 'world'), ('world streaming', 'world'), ('traffic / world population', 'traffic'),
    ('entity factory', 'world'), ('debug / tweak', 'debug'), ('ValueDB', 'cg1/valuedb'), ('math library 2', 'cg1/math'),
    ('string / unicode', 'cg1/string'), ('file system', 'cg1/fs'), ('input (XInput', 'cg1/input'), ('timer', 'cg1/timer'),
    ('online: Xbox Live', 'cg1/online'), ('2D / UI', 'cg1/render2d'), ('movie playback', 'cg1/movie'),
    ('audio engine core', 'cg1/audio'), ('streamed audio', 'cg1/audio'),
]
subs = FE['subs']
sub_lo = [s[0] for s in subs]
def subsystem_of(va_lo, va_hi):
    # majority by bytes
    acc = collections.Counter()
    for lo, hi, name, conf in subs:
        o = min(hi, va_hi) - max(lo, va_lo)
        if o > 0: acc[name] += o
    if not acc:
        j = bisect.bisect_right(sub_lo, va_lo) - 1
        return subs[j][2]
    return acc.most_common(1)[0][0]
def subdir(name):
    for key, d in SUBDIR:
        if name.startswith(key):
            return d
    for key, d in SUBDIR:
        if key in name:
            return d
    return 'misc'

# ---- known names (function va inside the TU -> file stem). Evidence in docs/research/*.md ----
NAMES = {
    0x11000: 'vecctor_iter', 0x11610: 'vec4', 0x11240: 'resload', 0x12790: 'boottask', 0x14860: 'feloadtask',
    0x14FB0: 'movietask', 0x15790: 'gameobj', 0x172D0: 'raceobj', 0x18510: 'savegame', 0x18BB0: 'locks',
    0x1A590: 'worldtime', 0x1F7C0: 'rumbletuning', 0x214B0: 'discerror', 0x21C20: 'profiles',
    0x2D5B0: 'gamedata', 0x2DE40: 'eatrax', 0x2EBE0: 'radialblur', 0x2EF90: 'font', 0x2F260: 'glass',
    0x3B240: 'skids', 0x3C8A0: 'graphicsmgr', 0x40820: 'water', 0x43350: 'shadow', 0x44BF0: 'sparks',
    0x4DD00: 'hudsigns', 0x54D90: 'strikeout', 0x5A010: 'awards', 0x5F4A0: 'eventrecords', 0x603A0: 'widgetmgr',
    0x62BD0: 'loadscreen', 0x63B80: 'screenmgr', 0x64230: 'menuflow', 0x769F0: 'cheats', 0x7ADF0: 'awarddebug',
    0x71000: 'moviegains', 0x90BC0: 'eatos', 0x962C0: 'xblserver', 0x991F0: 'password', 0xB4B10: 'statkeys',
    0xC0080: 'carstats', 0xF31E0: 'fe3d', 0xFC3D0: 'netsession', 0x10C5F0: 'crashprops', 0x115130: 'surfaces',
    0x117870: 'playercarphysics', 0x11D460: 'trafficcars', 0x132D10: 'vehiclephysics', 0x134F80: 'vehicleaudiomgr',
    0x135040: 'soundmgr', 0x1357E0: 'vehicleaudioai', 0x135F40: 'vehicleaudio', 0x157300: 'vehiclelist',
    0x1574F0: 'tracklist', 0x15BFF0: 'players', 0x160790: 'cameratuning', 0x161DE0: 'replaykeys',
    0x16AFD0: 'aituning', 0x17A0F0: 'boostbar', 0x17EE00: 'corona', 0x183EF0: 'collisionresponse',
    0x1888F0: 'environment', 0x18B250: 'pickups', 0x18D0E0: 'vehiclemodel', 0x190430: 'score',
    0x19AE10: 'trackbloom', 0x19D870: 'worldstream', 0x1A4260: 'trafficmodels', 0x1A9930: 'entitymgr',
    0x1AA100: 'ghostcar', 0x1AEDB0: 'valuedb', 0x1AF280: 'geometry', 0x1B2C60: 'unicode', 0x1B3630: 'filedevice',
    0x1B3D60: 'asyncio', 0x1B47F0: 'savedevice', 0x1B4170: 'statemachine', 0x1B5180: 'pad', 0x1B5650: 'pad',
    0x1B5880: 'timer', 0x1C8A60: 'movieplayer', 0x1C92C0: 'moviectl', 0x1C9600: 'audioengine',
    0x1CE3B0: 'audiostream', 0x1CECE0: 'wmastream', 0x1C8720: 'render2d/childgroup',
}
for k in list(NAMES):
    if k not in st:
        # name refers to a function start; map interior addresses to their function
        i = bisect.bisect_right(st, k) - 1
        NAMES[st[i]] = NAMES.pop(k)

# ---- vtables ----
vt_by_inst = collections.defaultdict(set)
for v, users in FE['vt_install'].items():
    for i in users: vt_by_inst[i].add(v)
vt_meth = {}
for v, info in FE['vt_info'].items():
    nt = info['nontriv']
    if nt:
        vt_meth[v] = collections.Counter(nt).most_common(1)[0][0]  # representative
vt_methfuncs = {v: set(info['nontriv']) for v, info in FE['vt_info'].items()}

# ---- data ownership estimate: addresses referenced only from inside one TU ----
piece_lo = [p[0] for p in pieces]
def piece_of(i): return bisect.bisect_right(piece_lo, i) - 1
local_data = collections.Counter()
for a, U in FE['data_users'].items():
    if a < 0x3B2360: continue   # .rdata literals are pooled; count .data/.bss only
    ps = {piece_of(i) for i in U}
    if len(ps) == 1: local_data[ps.pop()] += 1

# strings referenced (for name hints)
def string_hints(ilo, ihi):
    out = []
    for i in range(ilo, ihi):
        for a in FE['drefs'].get(i, ()):
            t = FE['strings'].get(a)
            if t and re.search(r'\.(cfg|bin|txd|xmv|awd|rws|bgd|dat|kfs|bgv|btv|xwb|bum|xml)\b', t, re.I):
                out.append(t)
    return sorted(set(out))

def bconf(g, kind):
    if g in (0, N): return 'edge'
    r = cuts.get(g)
    c = cross[g]
    if r and r[0] == 'anchor':
        return 'high' if c <= 0.3 else ('medium' if c <= 2 else 'low')
    if c <= 0.05: return 'high'
    if c <= 0.3: return 'medium'
    return 'low'

rows = []
for pi, (a, b) in enumerate(pieces):
    lab = plab[pi]
    if isinstance(lab, int):
        seg, how = lab, 'anchored'
    elif lab is None:
        seg, how = None, 'nonxcu'
    else:
        how, seg = lab[0], lab[1]
    rows.append(dict(kind='code', pi=pi, a=a, b=b, seg=seg, how=how, zone=None if isinstance(lab, int) or lab is None else lab[2]))
# code-less segments
for t in S['codeless']:
    after = t['after']
    pos = pieces[after][1] if after >= 0 else 0
    rows.append(dict(kind='codeless', pi=None, a=pos, b=pos, seg=t['seg'], how='codeless', zone=t['zone']))
rows.sort(key=lambda r: (r['a'], 0 if r['kind'] == 'codeless' else 1, r['seg'] if r['seg'] is not None else -1))

# names
used = collections.Counter()
dircount = collections.Counter()
out = []
for idx, r in enumerate(rows):
    a, b = r['a'], r['b']
    va_lo = st[a] if a < N else GAME_HI
    va_hi = st[b] if b < N else GAME_HI
    if r['kind'] == 'codeless':
        # place code-less TUs in the directory of the preceding code
        j = max(0, a - 1)
        sub = subsystem_of(st[j], st[j] + 1)
    else:
        sub = subsystem_of(va_lo, va_hi)
    d = subdir(sub)
    stem = None
    for i in range(a, b):
        if st[i] in NAMES:
            stem = NAMES[st[i]]; break
    seg = r['seg']
    # vtables
    inst = set(); meth = set()
    for i in range(a, b):
        inst |= vt_by_inst.get(i, set())
    for v, fs in vt_methfuncs.items():
        if fs and sum(1 for i in fs if a <= i < b) * 2 > len(fs):
            meth.add(v)
    # globals
    nx = 0; hdr = ''
    if seg is not None:
        row = segrows[seg]
        nx = int(row['n_entries']); hdr = row['header_blocks']
    loc = local_data.get(r['pi'], 0) if r['pi'] is not None else 0
    nf = b - a
    cb = sum(ce[i] - st[i] for i in range(a, b))
    # confidence
    sb = bconf(a, 'start'); eb = bconf(b, 'end')
    if r['how'] == 'anchored':
        w = sum(EV.get(i, {}).get(seg, 0) for i in range(a, b))
        strong = w >= 2.0
        conf = 'high' if strong and 'low' not in (sb, eb) else 'medium'
    elif r['how'] == 'interp':
        ka, kb = r['zone']
        conf = 'medium' if (kb - ka - 1) <= 2 and 'low' not in (sb, eb) else 'low'
    else:
        conf = 'low'
    nsub = sum(1 for lo_, hi_, n_, c_ in subs if va_lo < lo_ < va_hi and c_ in ('high', 'medium'))
    if r['kind'] == 'code' and cb > 0x6000 and nsub >= 1:
        if conf == 'high': conf = 'medium'
    ev = []
    if r['kind'] == 'code' and nsub >= 1:
        ev.append('spans %d subsystem-range start(s): may hold several TUs' % nsub)
    if r['how'] == 'anchored':
        addrs = []
        for i in range(a, b):
            for x in D['EVADDR'].get((i, seg), []):
                addrs.append(x if x == 'ctor' else '%x' % x)
        cw = round(sum(EV.get(i, {}).get(seg, 0) for i in range(a, b)), 2)
        ev.append('anchor seg %d (weight %s; refs %s)' % (seg, cw, ' '.join(sorted(set(addrs))[:6])))
    elif r['how'] == 'interp':
        ka, kb = r['zone']
        ev.append('seg interpolated between anchored seg %s and %s' % (ka if ka >= 0 else 'start', kb if kb < K else 'end'))
    elif r['how'] == 'nonxcu':
        ka, kb = r['zone'] if r['zone'] else (None, None)
        ev.append('no XCU segment (inferred TU; zone %s-%s)' % (ka, kb))
    else:
        ev.append('XCU segment with no code of its own found (data-only or fully inlined); zone %s-%s' % r['zone'])
    if r['kind'] == 'code':
        ev.append('start %s (cross %.2f)' % (sb, cross[a] if 0 < a < N else 0))
        ev.append('end %s (cross %.2f)' % (eb, cross[b] if 0 < b < N else 0))
    if hdr: ev.append('hdr ' + hdr)
    if nx or loc: ev.append('globals: %d xcu + %d tu-local refd' % (nx, loc))
    if r['kind'] == 'code':
        sh = string_hints(a, b)
        if sh: ev.append('strings: ' + '; '.join(sh[:3]))
    vts = ['i:%x' % v for v in sorted(inst)] + ['m:%x' % v for v in sorted(meth - inst)]
    if stem is None and r['kind'] == 'code':
        for t in string_hints(a, b):
            m_ = re.search(r'([A-Za-z0-9_]+)\.(cfg|bin|txd|kfs|bgv|btv|dat)$', t.replace('%s', 'X'))
            if m_ and m_.group(1).lower() not in ('x',) and not m_.group(1).lower().startswith('global'):
                stem = m_.group(1).lower(); break
    if stem is None and len(meth) == 1 and not inst:
        stem = FE['vt_info'][next(iter(meth))]['name']
    if stem is None:
        dircount[d] += 1
        stem = '%s_%03d' % (d.split('/')[-1], dircount[d])
    used[(d, stem)] += 1
    if used[(d, stem)] > 1:
        stem = '%s_%d' % (stem, used[(d, stem)])
    out.append(dict(tu_index=idx, provisional_path='src/%s/%s.cpp' % (d, stem), start_va='0x%06X' % va_lo,
                    end_va='0x%06X' % (va_hi if r['kind'] == 'code' else va_lo), n_funcs=nf, code_bytes=cb,
                    xcu_segment='' if seg is None else seg, vtables=' '.join(vts[:12]) + (' +%d' % (len(vts) - 12) if len(vts) > 12 else ''),
                    subsystem=sub, confidence=conf, evidence='; '.join(ev)))

with open(ROOT + 'config/tu_split.csv', 'w', newline='') as f:
    w = csv.DictWriter(f, fieldnames=list(out[0].keys()))
    w.writeheader()
    for r in out: w.writerow(r)
pickle.dump(out, open(ROOT + 'build/agent_split/tus.pkl', 'wb'))
print('rows', len(out))
c = collections.Counter((r['confidence'], 'code' if r['n_funcs'] else 'nocode') for r in out)
print(c)

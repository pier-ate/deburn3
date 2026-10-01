"""Produce xcu_segments.csv / xcu_blocks.csv from the decoded table (entries2.pkl, final_segs.pkl)."""
import pickle, csv, statistics, struct, sys
from collections import Counter, defaultdict
sys.path.insert(0,'tools')
from xbe import Xbe
x=Xbe('orig/default.xbe')
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
S = pickle.load(open('build/agent_xcu/final_segs.pkl','rb'))
N=len(E)
def fval(a): return struct.unpack('<f', x.read_va(a,4))[0]
BL={'H1':[5],'H2':[6,7],'H3':[8],'H4':[10,11],'H5':[1,2,3,4,0,12,14,0,15,13,16],
    'H6':[1,2,22,19,3,4,21,9,9,24,25,26,27,23,28,29,30,31,20,17,32,33,34,35,18,36],'H7':[37,38]}
order=sorted(BL.items(), key=lambda t:-len(t[1]))
def tile(s):
    out=[]; i=0
    while i<len(s):
        for name,b in order:
            if s[i:i+len(b)]==b: out.append((name,i,len(b),'')); i+=len(b); break
        else:
            # fuzzy: block with a few dropped members (first elem must match)
            best=None
            for name,b in order:
                if len(b)<4 or s[i]!=b[0]: continue
                j=i; m=0
                for c in b:
                    if j<len(s) and s[j]==c: j+=1; m+=1
                if m>=0.6*len(b) and (best is None or m>best[2]): best=(name,i,m,'partial %d/%d'%(m,len(b)))
            if best: out.append(best); i+=best[2]
            else: out.append((None,i,1,'')); i+=1
    return out
cnt=Counter(e['cid'] for e in E)
def kind(e):
    if e['va']==0: return 'null'
    t=[l.split(': ',1)[1] for l in e['text']]
    if any(l.startswith('call') for l in t) or (t[-1].startswith('jmp') and any(l.startswith('mov e') for l in t)): return 'ctor'
    if len(e['dests'])>1: return 'multi'
    if len(e['dests'])==0: return 'other'
    fp=e['fp']
    if len(fp)==3 and fp[0].startswith('movss xmm0,[') and fp[1]=='movss [D],xmm0': return 'const'
    return 'expr'
for e in E: e['k']=kind(e)
# datarefs -> referencing functions per segment (hull of dests, main cluster)
def clusters(ds, gap=0x1000):
    ds=sorted(ds); cl=[[ds[0]]]
    for d in ds[1:]:
        if d-cl[-1][-1]>gap: cl.append([d])
        else: cl[-1].append(d)
    return cl
seginfo=[]
hulls=[]
for si,(a,b) in enumerate(S):
    ds=[d for k in range(a,b+1) for d in E[k]['dests']]
    cl=clusters(ds) if ds else []
    hulls.append([(c[0],c[-1]+4) for c in cl])
# index refs
import bisect
iv=[]
for si,h in enumerate(hulls):
    for lo,hi in h: iv.append((lo,hi,si))
iv.sort(); los=[t[0] for t in iv]
refs=defaultdict(set); exact=defaultdict(set)
owner={}
for si,(a,b) in enumerate(S):
    for k in range(a,b+1):
        for d in E[k]['dests']: owner[d]=si
for r in csv.DictReader(open('build/map/datarefs.csv')):
    t=int(r['target_va'],16); f=int(r['func_va'],16)
    if 0x257580<=f<0x2CC200: continue
    if t in owner: exact[owner[t]].add(f)
    j=bisect.bisect_right(los,t)-1
    if j>=0 and iv[j][0]<=t<iv[j][1]: refs[iv[j][2]].add(f)
def anchor(fs):
    if not fs: return None
    fs=sorted(fs); cl=[[fs[0]]]
    for f in fs[1:]:
        if f-cl[-1][-1]>0x3000: cl.append([f])
        else: cl[-1].append(f)
    m=max(cl,key=len)
    return m[0], m[-1], len(m), len(fs)
import bisect as _b
_pts=[(si,anchor(refs[si])) for si in range(len(S)) if refs.get(si)]
_seq=[a[0] for _,a in _pts]
_tails=[];_tid=[];_prev=[-1]*len(_seq)
for _i,_v in enumerate(_seq):
    _j=_b.bisect_left(_tails,_v)
    if _j==len(_tails): _tails.append(_v); _tid.append(_i)
    else: _tails[_j]=_v; _tid[_j]=_i
    _prev[_i]=_tid[_j-1] if _j>0 else -1
_k=_tid[-1]; LISSEG=set()
while _k>=0: LISSEG.add(_pts[_k][0]); _k=_prev[_k]
print('LIS', len(LISSEG), 'of', len(_pts))
rows=[]; blockocc=Counter(); blockpartial=Counter()
segblocks=[]
for si,(a,b) in enumerate(S):
    s=[E[k]['cid'] for k in range(a,b+1)]
    t=tile(s)
    names=[]; nloc=0
    for name,i,l,note in t:
        if name: names.append(name+('~' if note else '')); blockocc[name]+=1; blockpartial[name]+= bool(note)
        else: nloc+=1
    segblocks.append(names)
    ks=Counter(E[k]['k'] for k in range(a,b+1))
    ds=[d for k in range(a,b+1) for d in E[k]['dests']]
    notes=[]
    if nloc: notes.append('%d TU-local'%nloc)
    for kk in ('expr','multi','ctor','other','null'):
        pass
    if ks['multi']: notes.append('%d multi-store'%ks['multi'])
    if ks['ctor']:
        for k in range(a,b+1):
            if E[k]['k']=='ctor':
                tx=[l.split(': ',1)[1] for l in E[k]['text']]
                calls=[l.split()[1] for l in tx if l.startswith('call') or l.startswith('jmp')]
                obj=[l.split(', ')[1] for l in tx if l.startswith('mov e') and ', 0x' in l]
                notes.append('ctor #%d %s obj=%s calls=%s'%(k, hex(E[k]['va']), '/'.join(obj) or '?', '/'.join(calls)))
    if ks['null']: notes.append('null terminator')
    h=hulls[si]
    if len(h)>1: notes.append('dest clusters: '+' '.join('%x-%x'%(lo,hi) for lo,hi in h))
    an=anchor(refs.get(si))
    if an: notes.append('code refs %d fns, main cluster %x-%x (%d)%s'%(an[3],an[0],an[1],an[2], '' if si in LISSEG else ' [out of link order: shared global?]'))
    if all(E[k]['cid']==5 for k in range(a,a+1)) and b-a+1<=3 and len(names)==1 and 13930<a<13958:
        notes.append('tail run of bare-H1 singletons with sequential dests: may be fewer TUs')
    rows.append(dict(segment_index=si, first_entry_index=a, last_entry_index=b, first_va='0x%06x'%E[a]['va'],
        n_entries=b-a+1, header_blocks=' '.join(names), dest_min='0x%06x'%min(ds) if ds else '', dest_max='0x%06x'%max(ds) if ds else '',
        notes='; '.join(notes)))
with open('build/map/xcu_segments.csv','w',newline='') as f:
    w=csv.DictWriter(f, fieldnames=list(rows[0].keys())); w.writeheader(); w.writerows(rows)
# blocks csv
meaning={'H1':'1/2^32 (uint32 -> [0,1) random scale)','H2':'two speed-like constants 98.4985, 123.7237',
 'H3':'22.352 (= 50 mph in m/s)','H4':'5.0, 0.001 (generic tolerance)',
 'H5':'screen layout: 640x480, safe-area 610x458, 36/27 margins, 480*1/8, 480*7/8',
 'H6':'HUD/tile grid: own 640x480 copy, 320x240 centre, 16px tiles, 64/32 sizes','H7':'0.35, 0.2333 (7/30)'}
def summ(b):
    out=[]
    for c in b[:8]:
        e=next(e for e in E if e['cid']==c)
        fp=e['fp']
        if e['k']=='const':
            a=int(fp[0][12:-1],16); out.append('%g'%fval(a) if a<0x3b2360 else 'copy')
        else:
            out.append('expr')
    return ' '.join(out)+(' ...' if len(b)>8 else '')
with open('build/map/xcu_blocks.csv','w',newline='') as f:
    w=csv.writer(f); w.writerow(['block_id','length','occurrences','partial_occurrences','cids','fingerprint_summary','pool_constants','meaning'])
    for name,b in BL.items():
        pools=[]
        for c in b:
            e=next(e for e in E if e['cid']==c)
            pools.append(','.join('0x%x'%a for a in e['srcs'] if a<0x3b2360))
        w.writerow([name,len(b),blockocc[name],blockpartial[name],' '.join(map(str,b)),summ(b),' '.join(p or '-' for p in pools),meaning[name]])
# minor recurring local runs
print('segments', len(rows))
print(blockocc, blockpartial)
pickle.dump((rows,segblocks,refs,exact,hulls), open('build/agent_xcu/produced.pkl','wb'))

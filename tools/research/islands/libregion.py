from common import *
import pickle, collections
PRI=['xapilib.lib','xvoice.lib','xonlines.lib','libcmt.lib','libcpmt.lib','dsound.lib','xgraphics.lib','d3d8.lib','xmv.lib','libc.lib','libcp.lib','xonline.lib','xonlinels.lib','xnets.lib','xnet.lib','d3dx8.lib','uix.lib','dmusic.lib','xacteng.lib','xperf.lib']
H=load_hits()
best={}
for h in H:
    if h['va']>=0x2cc200: continue
    k=h['va']
    if k not in best or PRI.index(h['lib'])<PRI.index(best[k]['lib']): best[k]=h
cov={}  # byte -> hit
for k,h in sorted(best.items(), key=lambda kv: -PRI.index(kv[1]['lib'])):
    for b in range(h['va'],h['va']+h['size']): cov[b]=h
pickle.dump((best,cov),open('best.pkl','wb'))
OI=pickle.load(open('objinfo.pkl','rb'))
ALN={}
for (lib,m),ss in OI.items():
    for x in ss: ALN.setdefault((lib,m,x['sym']),(x['align'],x['comdat']))

F=load_funcs()
def art(f): n=f['name']; return 'caseD' in n or n.startswith('__break') or n.startswith('switchD')
calls=load_calls()
fstarts=sorted(f['va'] for f in F if not art(f))
import bisect
def owner(va):
    i=bisect.bisect_right(fstarts,va)-1; return fstarts[i]
def region(va):
    if va<0x11000: return '?'
    if va<0x1cf05e: return 'G'
    if va<0x1d7030: return 'X'
    if va<0x20f9ae: return 'R'
    if va<0x257580: return 'L'
    if va<0x2cc200: return 'I'
    return 'S'
callers=collections.defaultdict(list); callees=collections.defaultdict(list)
for a,b,s in calls:
    callers[b].append(a); callees[a].append(b)
lo,hi=int(sys.argv[1],16),int(sys.argv[2],16)
prev_end=None
for f in F:
    if not(lo<=f['va']<hi) or art(f): continue
    va=f['va']
    gap = '' if prev_end is None else (va-prev_end)
    gb = rd(prev_end, va-prev_end) if prev_end and va>prev_end else b''
    gk = ''.join(sorted(set('C' if x==0xcc else 'N' if x==0x90 else 'Z' if x==0 else 'o' for x in gb)))
    h=cov.get(va)
    hs=f"{ALN.get((h['lib'],h['member'],h['sym']),('?',''))[0]}|{h['lib'][:-4]}:{h['member'].split(chr(92))[-1]}:{h['sym'][:40]}" + ('' if h['va']==va else f"@+{va-h['va']}") if h else '-'
    cr=collections.Counter(region(c) for c in callers[va]); ce=collections.Counter(region(c) for c in callees[va])
    print(f"{va:06x} {f['size']:5} {'A' if va%16==0 else '.'} gap={gap}{gk} {f['name'][:30]:30} {hs:70} in={dict(cr)} out={dict(ce)}{' T' if f['thunk'] else ''}")
    prev_end=va+f['size']

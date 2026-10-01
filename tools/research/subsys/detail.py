import pickle,collections,sys
F=pickle.load(open('build/agent_subsys/feat.pkl','rb'))['feat']
L=pickle.load(open('build/agent_subsys/lab.pkl','rb'))['seed']
T=pickle.load(open('build/agent_subsys/thisconst.pkl','rb'))['users']
R=pickle.load(open('build/agent_subsys/vdbreaders.pkl','rb'))['readers']
V=pickle.load(open('build/agent_subsys/vtables.pkl','rb'))
vtm=collections.defaultdict(set)
for va,m,r in V:
    for x in m: vtm[x].add(va)
fthis=collections.defaultdict(set)
for v,us in T.items():
    for u in us: fthis[u].add(v)
lo,hi=int(sys.argv[1],16),int(sys.argv[2],16)
for v in sorted(F):
    if not lo<=v<hi: continue
    f=F[v]; parts=[]
    if v in L: parts.append('['+L[v]+']')
    if vtm[v]: parts.append('vt'+','.join(hex(a) for a in sorted(vtm[v])[:2]))
    if fthis[v]: parts.append('this'+','.join(hex(a) for a in sorted(fthis[v])[:3]))
    if R.get(v): parts.append('vdb:'+','.join(R[v]))
    if f['strs']: parts.append('"'+'|'.join(s[:22] for s in f['strs'][:3])+'"')
    print(f"{v:#07x} {f['size']:5} c{f['ncallers']:<3}", ' '.join(parts))

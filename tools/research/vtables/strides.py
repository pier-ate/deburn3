from interp import *
stores, calls, entry_c = pickle.load(open('interp.pkl','rb'))
stride = collections.defaultdict(set)
for f,a,ma,v,dst in stores:
    ins = D[f]; i = [j for j,x in enumerate(ins) if x[0]==a][0]
    pm = parse_mem(dst)
    if not pm or pm[0] is None: continue
    R, disp = pm
    for x in ins[i+1:i+5]:
        if x[2]=='add' and x[3].startswith(R+', '):
            try: stride[v].add(int(x[3].split(', ')[1],0))
            except: pass
            break
        if x[3].split(',')[0].strip()==R: break
# repeated same-vt stores at regular spacing in one function
byfv = collections.defaultdict(list)
for f,a,ma,v,dst in stores:
    if ma and ma[0] in ('a','c'): byfv[(f,v,ma[0], ma[1] if ma[0]=='a' else '')].append(ma[2] if ma[0]=='a' else ma[1])
for (f,v,_,_),offs in byfv.items():
    offs = sorted(set(offs))
    if len(offs) >= 3:
        diffs = set(b-a for a,b in zip(offs, offs[1:]))
        if len(diffs)==1: stride[v].add(diffs.pop())
# vector-ctor iterator 0x11000(ptr, size, count, ctor)
for f,a,o,args,sargs in calls:
    if o == '0x11000' and sargs[1] and sargs[1][0]=='c' and sargs[3] and sargs[3][0]=='c':
        stride[('vecctor', sargs[3][1])].add(sargs[1][1])
for k,s in stride.items(): print(hex(k) if isinstance(k,int) else (k[0],hex(k[1])), [hex(x) for x in s])
pickle.dump(dict(stride), open('strides.pkl','wb'))

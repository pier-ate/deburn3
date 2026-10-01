from interp import *
res, _ = pickle.load(open('vcalls.pkl','rb'))
RET = pickle.load(open('retsig.pkl','rb'))
def npush(f, a):
    ins = D[f]; i = [j for j,x in enumerate(ins) if x[0]==a][0]
    n = 0
    for x in reversed(ins[:i]):
        if x[2] in ('call',) or x[2].startswith('ret') or x[2].startswith('j'): break
        if x[2]=='push': n += 1
        if x[2]=='pop': n -= 1
        if x[2]=='sub' and x[3].startswith('esp,'): n += int(x[3].split(',')[1],0)//4
    return n
out = collections.Counter(); cand = collections.Counter()
rows = []
for x in res:
    if not x['shaped']: continue
    slot = x['n']//4; nb = 4*npush(x['f'], x['a'])
    vs = [v for v in VT if slot < len(VT[v]['slots']) and RET[v][slot] == nb]
    fams = set()
    rows.append((x['f'], x['a'], slot, nb, len(vs)))
    out[(slot, nb)] += 1
    if vs: cand[(slot,nb,len(vs))] += 1
print('calls whose (slot, arg-bytes) match >=1 vtable', sum(1 for r in rows if r[4]), 'of', len(rows), '; match none', sum(1 for r in rows if not r[4]))
print('top (slot,argbytes):', out.most_common(15))
pickle.dump(rows, open('compat.pkl','wb'))

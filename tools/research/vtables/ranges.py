from interp import *
rows, cid, fam_of, iface = pickle.load(open('gen.pkl','rb'))
R = []
for r in rows:
    if r['code_range']:
        a,b = [int(x,16) for x in r['code_range'].split('-')]
        R.append((a,b,r['vtable_va'],r['n_slots'], r['notes'][:60]))
R.sort()
# overlaps
ov = 0
for i in range(1,len(R)):
    if R[i][0] < max(x[1] for x in R[:i]): ov += 1
print('classes with ranges', len(R), 'overlapping previous', ov)
for x in R: print(hex(x[0]), hex(x[1]), x[2], x[3], x[4])

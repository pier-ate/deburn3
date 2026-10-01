import csv, collections, bisect, pickle, re
G0, G1 = 0x11000, 0x1CF05E
funcs = sorted((int(r['va'],16), int(r['size']), r['name']) for r in csv.DictReader(open('build/map/functions.csv')))
name = {v: n for v, _, n in funcs}
for r in csv.DictReader(open('build/map/libhits.csv')):
    name[int(r['address'],16)] = r['symbol'] + '@' + r['lib']
def region(v):
    if G0 <= v < G1: return 'game'
    if v < 0x1D702A: return 'xapi'
    if v < 0x20F9AE: return 'rw'
    if v < 0x2574CD: return 'mixedlib'
    if v < 0x2CC200: return 'dyninit'
    for lo, hi, n in [(0x2cc200,0x2f3f40,'XMV'),(0x2f3f40,0x300d00,'DSOUND'),(0x300d00,0x31aa80,'WMADEC'),(0x31aa80,0x3391e0,'XONLINE'),(0x3391e0,0x34c2e0,'XNET'),(0x34c2e0,0x360a60,'D3D'),(0x360a60,0x362ae0,'XGRPH'),(0x362ae0,0x36b7c0,'XPP')]:
        if lo <= v < hi: return n
    return 'other'
callees = collections.defaultdict(list); callers = collections.defaultdict(list)
for r in csv.DictReader(open('build/map/calls.csv')):
    a, b = int(r['caller_va'],16), int(r['callee_va'],16)
    callees[a].append(b); callers[b].append(a)
strs = collections.defaultdict(list)
for r in csv.DictReader(open('build/map/strings.csv', encoding='utf-8')):
    for f in r['referencing_funcs'].split(): strs[int(f,16)].append(r['text'])
drefs = collections.defaultdict(collections.Counter)
for r in csv.DictReader(open('build/map/datarefs.csv')):
    drefs[int(r['func_va'],16)][int(r['target_va'],16)] += 1
game = [(v, s) for v, s, n in funcs if G0 <= v < G1]
feat = {}
for v, s in game:
    lc = collections.Counter(); ln = collections.Counter()
    for c in callees[v]:
        rg = region(c)
        if rg != 'game':
            lc[rg] += 1
            nm = name.get(c, '')
            if not nm.startswith('FUN_'): ln[nm] += 1
    feat[v] = dict(size=s, strs=strs.get(v, []), libregions=lc, libnames=ln,
                   ncallers=len(callers[v]), callees=[c for c in callees[v] if region(c)=='game'],
                   callers=[c for c in callers[v]], drefs=drefs[v])
pickle.dump(dict(feat=feat, name=name), open('build/agent_subsys/feat.pkl','wb'))
# library callee names summary
allln = collections.Counter()
for v in feat: allln.update(feat[v]['libnames'])
print(len(feat)); print(allln.most_common(80))
rc = collections.Counter()
for v in feat: rc.update(feat[v]['libregions'].keys())
print(rc)

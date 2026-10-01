import pickle, collections, csv, re
d = pickle.load(open('build/agent_subsys/feat.pkl','rb')); feat = d['feat']
tags = pickle.load(open('build/agent_subsys/tags.pkl','rb'))
# include table-reached strings as weaker evidence
import sys; sys.path.insert(0,'build/agent_subsys'); from tag import RULES
for r in csv.DictReader(open('build/map/strings.csv', encoding='utf-8')):
    for it in r['referencing_funcs'].split():
        if '@tbl' in it:
            f = int(it.split('@')[0], 16)
            if f in feat:
                for tg, rx in RULES:
                    if re.search(rx, r['text']): tags[f][tg] += 0.5; break
lab = {}
for v, t in tags.items():
    t2 = {k: c for k, c in t.items() if k != 'rw-user'}
    if t2: lab[v] = max(t2, key=t2.get)
    elif t.get('rw-user'): lab[v] = 'render(rw)'
seed = dict(lab)
for it in range(4):
    new = {}
    for v in feat:
        if v in lab: continue
        sc = collections.Counter()
        for n in feat[v]['callees'] + feat[v]['callers']:
            if n in lab: sc[lab[n]] += 1
        if sc: new[v] = sc.most_common(1)[0][0]
    lab.update(new)
pickle.dump(dict(seed=seed, lab=lab), open('build/agent_subsys/lab.pkl','wb'))
print(len(seed), len(lab), len(feat))
# bucket view
B = 0x2000
for b in range(0x10000, 0x1D0000, B):
    fs = [v for v in sorted(feat) if b <= v < b + B]
    if not fs: continue
    sc = collections.Counter(lab.get(v, '?') for v in fs)
    ss = collections.Counter(seed.get(v) for v in fs if v in seed)
    print(f"{b:#08x} n={len(fs):3} seed[{','.join(f'{k}:{c}' for k,c in ss.most_common(3))}] prop[{','.join(f'{k}:{c}' for k,c in sc.most_common(3))}]")

"""List the vtables (config/vtables.csv) and slots that hold each given function address.

usage: python tools/vtref.py 0x15590 0x249B0 ...
"""
import sys, csv, struct, os
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
from xbe import Xbe
from xbedata import read
x = Xbe(repo_paths.orig('default.xbe'))
targets = [int(a,16) for a in sys.argv[1:]]
vts = list(csv.DictReader(open(os.path.join(ROOT, 'config', 'vtables.csv'))))
res = {t: [] for t in targets}
for v in vts:
    va = int(v['vtable_va'],16); n = int(v['n_slots'])
    data,_ = read(x, va, 4*n)
    for i in range(n):
        p = struct.unpack_from('<I', data, 4*i)[0]
        if p in res: res[p].append(f"{v['placeholder_name']}[{i}]")
for t in targets:
    print(hex(t), len(res[t]), ' '.join(res[t][:12]), '...' if len(res[t])>12 else '')

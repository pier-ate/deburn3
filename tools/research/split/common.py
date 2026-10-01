import csv, bisect, collections
ROOT='C:/Users/user/Projects/burnout3recomp/'
GAME_LO, GAME_HI = 0x11000, 0x1CF05E
def H(x): return int(x,16)
def load_starts():
    s=[H(l) for l in open(ROOT+'config/function_starts_vtable_agent.csv').read().split()[1:]]
    return sorted(x for x in s if GAME_LO<=x<GAME_HI)
def load_relocs():
    return [(H(r['site_va']),r['type'],H(r['target_va']),r['kind']) for r in csv.DictReader(open(ROOT+'build/map/relocs.csv'))]
def load_segs():
    return list(csv.DictReader(open(ROOT+'config/xcu/xcu_segments.csv')))
class Funcs:
    def __init__(self):
        self.starts=load_starts()
        self.ends=self.starts[1:]+[GAME_HI]
    def idx(self,va):
        i=bisect.bisect_right(self.starts,va)-1
        if i<0 or va>=GAME_HI: return None
        return i

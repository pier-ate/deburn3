import sys, csv, struct, bisect
sys.path.insert(0, r'C:\Users\user\Projects\burnout3recomp\tools')
from xbe import Xbe
X = Xbe(r'C:\Users\user\Projects\burnout3recomp\orig\default.xbe')
SECS = X.sections
def off(va):
    for s in SECS:
        if s['va'] <= va < s['va'] + s['rsize']:
            return va - s['va'] + s['raw']
    return None
def u32(va):
    o = off(va)
    return None if o is None else struct.unpack_from('<I', X.d, o)[0]
def rd(va, n):
    o = off(va); return X.d[o:o+n]
FUNCS = {}
for r in csv.DictReader(open(r'C:\Users\user\Projects\burnout3recomp\build\map\functions.csv')):
    FUNCS[int(r['va'], 16)] = r
FSTARTS = sorted(FUNCS)
def func_of(va):
    i = bisect.bisect_right(FSTARTS, va) - 1
    if i < 0: return None
    f = FSTARTS[i]
    return f if va < f + int(FUNCS[f]['size']) else None
GAME = (0x11000, 0x1CF05E); RW = (0x1D7030, 0x20F9AE)
def is_code_ptr(v):
    return v in FUNCS and (GAME[0] <= v < GAME[1] or RW[0] <= v < RW[1])
def region(va):
    if GAME[0] <= va < GAME[1]: return 'game'
    if RW[0] <= va < RW[1]: return 'rw'
    if 0x1CF05E <= va < 0x1D7030: return 'xapi'
    if 0x20F9AE <= va < 0x257580: return 'lib'
    if 0x257580 <= va < 0x2CC200: return 'dyninit'
    return 'other'
import pickle as _p, os as _os
_ms = r'C:\Users\user\Projects\burnout3recomp\build\agent_vtables\mystarts.pkl'
MYSTARTS = _p.load(open(_ms,'rb')) if _os.path.exists(_ms) else set()
CODESTARTS = set(MYSTARTS) | set(f for f in FUNCS if not (0x11000<=f<0x1CF05E or 0x1D7030<=f<0x20F9AE or 0x257580<=f<0x2CC200))
def is_code_ptr(v):
    return v in CODESTARTS and (GAME[0] <= v < GAME[1] or RW[0] <= v < RW[1])

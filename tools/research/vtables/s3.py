from common import *
import pickle, collections
runs, refs = pickle.load(open('runs.pkl','rb'))
# what code pointers in .rdata are NOT game/rw starts but are adjacent to runs
c = collections.Counter()
RS, RE = 0x36B7C0, 0x3B2354
for va in range(RS, RE, 4):
    v = u32(va)
    if v in FUNCS and not is_code_ptr(v):
        c[(hex(v), region(v))] += 1
print(c.most_common(20))

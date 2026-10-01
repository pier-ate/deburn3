import struct, csv, json, collections
b=open('build/agent_subsys/vdb.bin','rb').read()
nv=struct.unpack_from('<I',b,4)[0]; nf=struct.unpack_from('<I',b,12)[0]; fo=struct.unpack_from('<I',b,16)[0]
vals={}
for i in range(nv):
    v,h=struct.unpack_from('<II',b,0x14+8*i); vals[h]=v
files={struct.unpack_from('<II',b,fo+8*i)[1]:struct.unpack_from('<II',b,fo+8*i)[0] for i in range(nf)}
t=[]
for i in range(256):
    c=i
    for _ in range(8): c=(c>>1)^0xEDB88320 if c&1 else c>>1
    t.append(c)
def crc(s):
    h=-1
    for ch in s.encode('latin1'):
        ch = ch-256 if ch>127 else ch
        h=((h>>8)^t[((h&0xff)^ch)&0xff]) & 0xffffffff
        if h>=0x80000000: h-=0x100000000
    return h&0xffffffff
d=json.load(open('build/agent_subsys/vdb.json'))
ok=bad=skip=0; diff=[]; same=0; nomatch=[]
for r in d:
    if not r.get('cfg'): skip+=1; continue
    g=r['group']; k=r['name']+g+('' if g.endswith('/') else '/')+r['cfg']
    h=crc(k)
    if h in vals:
        ok+=1; v=vals[h]
        if r.get('count') in (None,0,1) and r.get('default_raw') is not None:
            if v!=r['default_raw']: diff.append((r['name'],hex(v),hex(r['default_raw'])))
            else: same+=1
    else: bad+=1; nomatch.append(k)
print('match',ok,'nomatch',bad,'skip(no static cfg)',skip,'same default',same,'differs',len(diff)); print(diff[:8]); print(nomatch[:5])
print('cfg files known:', {c:(crc(c) in files) for c in sorted({r['cfg'] for r in d if r.get('cfg')})})
for p in ['../Export/ValueDB/VehiclePhysics/HEVYCAR1.cfg','../Export/ValueDB/Camera/Camera.cfg','./Export/ValueDB/Camera/Camera.cfg','../export/ValueDB/TrackBloom/static.cfg','../export/ValueDB/VehicleMaterial/default.cfg']:
    print(p, crc(p) in files)

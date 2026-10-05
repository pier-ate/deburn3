import itertools, subprocess, re, shutil
P={'node':'unsigned short *node','seg':'CRoadSeg *seg','link':'int link'}
A1={'node':'&n','seg':'this','link':'1'}; A2={'node':'&node','seg':'seg','link':'1'}
files=['src/ai/ai_016.cpp','include/ai/airoad.h','harness/ai/ai_016.drv.cpp']
bak={f:open(f,encoding='utf-8').read() for f in files}
cur=('node','seg','link')
def sub(s,order):
    s=s.replace('RoadNextOnLink(unsigned short *node, CRoadSeg *seg, int link)','RoadNextOnLink(%s)'%', '.join(P[k] for k in order))
    s=s.replace('RoadNextOnLink(&n, this, 1)','RoadNextOnLink(%s)'%', '.join(A1[k] for k in order))
    s=s.replace('RoadNextOnLink(&node, seg, 1)','RoadNextOnLink(%s)'%', '.join(A2[k] for k in order))
    return s
try:
  for order in itertools.permutations(['node','seg','link']):
    for f in files: open(f,'w',encoding='utf-8').write(sub(bak[f],order))
    out=subprocess.run(['python','tools/tryfn.py','0x174FE0','--quiet'],capture_output=True,text=True).stdout
    st=[l for l in out.splitlines() if '0x00174fe0' in l]
    print(order, st)
finally:
  for f in files: open(f,'w',encoding='utf-8').write(bak[f])

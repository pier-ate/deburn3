from common import *
import pickle
PRI=['xapilib.lib','xvoice.lib','xonlines.lib','libcmt.lib','libcpmt.lib','dsound.lib','xgraphics.lib','d3d8.lib','xmv.lib','libc.lib','libcp.lib','xonline.lib','xonlinels.lib','xnets.lib','xnet.lib','d3dx8.lib','uix.lib','dmusic.lib','xacteng.lib','xperf.lib']
H=load_hits()+load_hits(ROOT+'/build/agent_islands/hits2.csv')
best={}
for h in H:
    if h['va']>=0x2cc200: continue
    k=h['va']
    if k not in best or PRI.index(h['lib'])<PRI.index(best[k]['lib']) or (h['lib']==best[k]['lib'] and h['size']>best[k]['size']): best[k]=h
cov={}
for k,h in sorted(best.items(), key=lambda kv: (-PRI.index(kv[1]['lib']), kv[1]['size'])):
    for b in range(h['va'],h['va']+h['size']): cov[b]=h
pickle.dump((best,cov),open('best.pkl','wb'))

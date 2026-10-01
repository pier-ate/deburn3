from common import *
H=load_hits()
A=lambda lib:{h['va']:h for h in H if h['lib']==lib}
for x,y in [('libc.lib','libcmt.lib'),('libcmt.lib','libc.lib'),('libcp.lib','libcpmt.lib'),('libcpmt.lib','libcp.lib'),('xonline.lib','xonlines.lib'),('xonlinels.lib','xonlines.lib'),('xnets.lib','xonlines.lib'),('xnet.lib','xonlines.lib')]:
    a,b=A(x),A(y)
    only=[h for v,h in a.items() if v not in b and v<0x2cc200]
    print(x,'not',y,len(only),[(hex(h['va']),h['sym'][:30],os.path.basename(h['member'].replace(chr(92),'/'))) for h in only][:14])

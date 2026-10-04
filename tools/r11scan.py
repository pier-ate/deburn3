"""List harness drivers whose HarnessEntry writes aligned locals (CVec2/CVec4/__m128/CMatrix), which by rule R11
(ltcg-conventions.md, esc19) limits every callee to two scratch-register parameters, a harness artifact when the
game's real caller has none. Prints the driver list with the NONMATCHING count of its TU."""
import glob,re,os
hits=[]
for f in glob.glob('harness/**/*.drv.cpp',recursive=True):
    s=open(f,encoding='utf-8',errors='replace').read()
    m=re.search(r'HarnessEntry\s*\([^)]*\)\s*\{',s)
    if not m: continue
    i=m.end(); d=1; k=i
    while d and k<len(s):
        if s[k]=='{': d+=1
        elif s[k]=='}': d-=1
        k+=1
    body=s[i:k]
    if re.search(r'\b(CVec2|CVec4|CVec2f|__m128|CMatrix|CQuat)\s+\w+\s*[;=(\[]',body):
        tu='src/'+f[len('harness/'):-len('.drv.cpp')].replace(os.sep,'/')+'.cpp'
        nm=0
        if os.path.exists(tu):
            nm=len(re.findall(r'// FUNCTION:[^\n]*NONMATCHING',open(tu,encoding='utf-8',errors='replace').read()))
        hits.append((nm,f.replace(os.sep,'/')))
hits.sort(reverse=True)
print(len(hits),'drivers with aligned locals in HarnessEntry; NONMATCHING in those TUs:',sum(h[0] for h in hits))
for h in hits[:25]: print(h)

"""List harness drivers whose HarnessEntry writes aligned locals (CVec2/CVec4/__m128/CMatrix), which by rule R11
(ltcg-conventions.md, esc19) limits every callee to two scratch-register parameters, a harness artifact when the
game's real caller has none. Prints the driver list with the NONMATCHING count of its TU.

Result of the first pass (r11a/r11b, 2026-10-05): moving the locals out gained nothing in any of 20 drivers, and lost
matches in two (C_vt_003B1188, math/intersection), where the aligned locals reproduce the game caller's alignment on purpose.
Use this as a lead for a single function, not as a bulk fix."""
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

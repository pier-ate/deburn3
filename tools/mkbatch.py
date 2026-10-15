"""python tools/mkbatch.py <name> <subsystem-prefix> [n=12]: writes build/batch_<name>.json, build/ctxpack_<name>.md (tools/ctxpack.py) and build/task_<name>.txt for the next batch of unattempted functions (under $MAXSIZE, default 0x100; smallest first, at most 3 TUs) from started TUs with drivers; NEW=1 also takes unstarted TUs, at most 2 per batch)."""
import csv,os,sys,subprocess,collections,json,time
name,pre=sys.argv[1],sys.argv[2]
# mid-size batches cost calls x context, and both grow with batch size (p25_hud: 9 fns, 143 calls, 6.4M re-read per
# match), so the default batch shrinks as MAXSIZE grows: 12 for small functions, 6 above 0x100
n=int(sys.argv[3]) if len(sys.argv)>3 else (12 if int(os.environ.get('MAXSIZE','0x100'),16)<=0x100 else 6)
subprocess.run([sys.executable,'tools/workqueue.py','--max-size',('0x10000' if os.environ.get('VAS') else os.environ.get('MAXSIZE','0x100')),'--filter',pre,'--csv',f'build/q_{name}.csv'],capture_output=True)
taken=set()
for f in os.listdir('build'):
    # RETRY=1: a function an older, integrated batch was assigned but left unattempted (no annotation) is free again
    # (2026-10-11: 135 non-frontend functions, some tiny, were stuck behind old batch files)
    # (integrated: a docs/research/batches/<b>.md; the earliest batches never got one, so older than a day also counts)
    if f.startswith('batch_') and f.endswith('.json') and not (os.environ.get('RETRY') and (
            os.path.exists(f'docs/research/batches/{f[6:-5]}.md') or time.time()-os.path.getmtime('build/'+f) > 86400)):
        taken|={r['va'] for r in json.load(open('build/'+f))}
# TUs held by in-flight batches (cut, but not yet integrated: no docs/research/batches/<name>.md) are off limits, so
# two concurrent agents never edit one TU (p48/p49 both drew C_vt_003AC150); BUSY=tu,tu adds TUs held by escalations
busy={t.strip() for t in os.environ.get('BUSY','').split(',') if t.strip()}
for f in os.listdir('build'):
    b=f[len('batch_'):-len('.json')] if f.startswith('batch_') and f.endswith('.json') else None
    # (cut in the last 12 hours: a few old batches never got a report file)
    if b and b!=name and not os.path.exists(f'docs/research/batches/{b}.md')             and time.time()-os.path.getmtime('build/'+f) < 12*3600:
        busy|={r['tu'] for r in json.load(open('build/'+f))}
# any TU with uncommitted edits is busy too: a finished batch's report is filed (so the rule above releases its TUs)
# before its files are committed, and p209_fe was cut onto esc26's uncommitted C_vt_003AB4D0.cpp in that window
busy|={l[3:].strip().replace('\\','/') for l in subprocess.run(['git','status','--porcelain','--','src'],capture_output=True,text=True).stdout.splitlines()}
# skip addresses tools/falsestarts.py suspects (inside another function; agents waste tries on them)
r_fs=subprocess.run([sys.executable,'tools/falsestarts.py'],capture_output=True,text=True).stdout
suspect={'0x%08X'%int(l.split()[0],16) for l in r_fs.splitlines() if l.startswith('0x')}
taken|=suspect
# config/not_functions.txt: starts batch agents showed are not functions but that falsestarts.py can't flag (e.g.
# something points at them), one 0x<va> per line, '#' comments
if os.path.exists('config/not_functions.txt'):
    taken|={'0x%08X'%int(l.split()[0],16) for l in open('config/not_functions.txt') if l.strip() and not l.startswith('#')}
rows=[r for r in csv.DictReader(open(f'build/q_{name}.csv')) if r['va'] not in taken and r['tu'] not in busy and ((int(r['size'])<0x18) if os.environ.get('TINY') else (int(r['size'])>=0x18)) and r['tu'].startswith('src/')
      and (os.environ.get('NEW') or (os.path.exists(r['tu']) and os.path.exists('harness/'+r['tu'][4:-4]+'.drv.cpp')))]
# VAS=0x..,0x..: an explicit target list (e.g. the hot callees from docs/research/ltcgfull-gap.md), any size
if os.environ.get('VAS'):
    want={int(v,16) for v in os.environ['VAS'].split(',')}
    rows=[r for r in csv.DictReader(open(f'build/q_{name}.csv')) if int(r['va'],16) in want and r['tu'].startswith('src/')
          and r['va'] not in taken and r['tu'] not in busy]  # VAS lists overlap between cuts: still skip functions another batch holds
    os.environ['MAXTUS']='9'
by=collections.defaultdict(list)
for r in rows: by[r['tu']].append(r)
# smallest functions first across TUs, at most 3 TUs per batch (cost per match grows with size)
# NEW=1: functions in TUs nobody has started come first. Leftovers in started TUs are mostly what
# earlier agents skipped as hard (measured: 11/12 matched on fresh TUs vs 1/5 on online leftovers).
fresh=lambda r: 0 if (os.environ.get('NEW') and not os.path.exists(r['tu'])) else 1
# a batch too small to pay for an agent's fixed cost (p20_fe: 5 functions at 1.6M re-read tokens per match) gets
# more TUs: start at MAXTUS (default 2 with NEW, else 3) and widen to 4 until it holds at least 60% of n
maxtus=int(os.environ.get('MAXTUS', 2 if os.environ.get('NEW') else 3))
while True:
    batch=[]; tus=set()
    for r in sorted(rows,key=lambda r:(fresh(r),int(r['size']))):
        if r['tu'] not in tus and len(tus)>=maxtus: continue
        batch.append(r); tus.add(r['tu'])
        if len(batch)>=n: break
    if len(batch)>=0.6*n or maxtus>=4 or 'MAXTUS' in os.environ: break
    maxtus+=1
def worker_rules():
    """docs/RULES.md without what a matching worker never needs: the MVP-promotion section and the one-line MVP-loop
    (xemu) and final-link findings. The full sheet grew to 114 KB (~28k tokens, over the Read tool's limit with the
    pack under it), and every later call of the agent re-reads its context."""
    import re
    out,skip=[],False
    for l in open('docs/RULES.md',encoding='utf-8').read().splitlines():
        if l.startswith('## '): skip=l.startswith('## Promoting MVP drafts')
        if skip or re.match(r'- (MVP\b|Final link|\(esc5[5-7]\b)',l): continue
        out.append(l)
    return '\n'.join(out)+'\n\n(Left out of this copy: MVP-loop and final-link notes; the full sheet is docs/RULES.md.)\n'
json.dump(batch,open(f'build/batch_{name}.json','w'),indent=1)
# context pack (tools/ctxpack.py): replaces the agent's orientation phase (docs/research/inference-cost.md)
pack=subprocess.run([sys.executable,'tools/ctxpack.py',name],capture_output=True,text=True)
if pack.returncode: print('ctxpack failed:',pack.stderr[-2000:],file=sys.stderr)
else:
    # one read instead of several: put the task and RULES.md at the top of the pack (agents read the
    # pack with the Read tool in one call, which takes up to 2000 lines)
    pp=f'build/ctxpack_{name}.md'
    body=open(pp,encoding='utf-8').read()
    open(pp,'w',encoding='utf-8').write(worker_rules()+'\n\n---\n\n'+body)
lst='\n'.join(f"- {r['va']} ({int(r['size']):#x} bytes) in {r['tu']} {r['name']}" for r in batch)
# TINY=1: only functions under 0x18 bytes (vtable stubs: set a field, return a constant, tail jump), which the
# default cut skips; they are cheap in bulk (n=15).
# D3D=1: the targets call d3d8ltcg/xgraphics (build/d3dcallers.py); point the agent at the real-library recipe
d3dnote=("All of these call d3d8ltcg/xgraphics code. Follow docs/RULES.md items 17 and 19: call the real XDK API (d3d8.h / xgmath.h) with the names in config/cil/d3dnames.csv, and link the real libraries with `// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED` in the driver. Working examples: src/render/shadow.cpp + harness/render/shadow.drv.cpp, src/cg1/render2d/render2d_005.cpp, src/cg1/movie/movie_003.cpp. If the real lib makes an existing match in the TU regress, fall back to stand-ins (skids.cpp did).\n\n" if os.environ.get('D3D') else '')
open(f'build/task_{name}.txt','w').write(f"Batch {name}. Decompile these unattempted functions; (TUs without a src file or driver yet: create them; ranges in config/tu_split.csv):\n{lst}\n\n{d3dnote}Your context pack is build/ctxpack_{name}.md: it starts with the matching rules (docs/RULES.md without its MVP-loop and final-link notes; don't read RULES.md separately). Read the whole pack with ONE Read tool call (not cat/sed in pieces). Search the repo only for what it doesn't answer.\nBatch budget: about 70 tool calls in total. At 70, stop, annotate whatever is unfinished as NONMATCHING with what differs, and write the report (the permuter takes near-misses for free). Retry budget: 8 compile-and-compare runs per function, strictly. EACH variant inside a variants.py run counts as one; don't brute-force orderings, because the permuter (tools/permuter.py) does that for free afterwards. After 8, annotate NONMATCHING with what differs and move on. Iterate with `python tools/tryfn.py 0x<va>` (one function's diff). Before spending retries on register homes or reloads, run `python tools/standinaudit.py --tu <tu-name>` once: a flagged plain-C stand-in of an asm original (make it opaque with ASM_OPAQUE()) or an escaped never-written global (drop it from the escape array) changes register allocation (R6c/R6d). Scratch: build/agent_{name}/. You own no headers outright; only ADD declarations in include/. Before creating any header, check that the path doesn't exist (`ls`); another module may own that name. If you change a function's return type or parameters, grep src/, include/ and harness/ for its other prototypes and stand-ins and update them. If you add code with new externals to a src file, grep harness/ for files that #include that src file (they compile it as a callee) and give them stand-ins too. Never use __asm or __declspec(naked) to force a match (only for originals that are clearly hand-written assembly; RULES.md); if a declaration blocks C from matching, fix the declaration and its stand-ins. When you replace padding with fields, the following offsets must not move: re-add up the bytes, and add `typedef char CheckSize_X[sizeof(X) == 0x.. ? 1 : -1];` or an offset check (p149 shifted a struct by 4 and two neighbours drifted). Never move a function into a different or new src file: each function lives in the file whose config/tu_split.csv range holds its address (the final link's order follows the original object files); if its harness fights you, annotate NONMATCHING and say why. Never rewrite or replace an existing file, and never change an existing declaration's signature without updating every stand-in that defines it (`grep -rn 'Class::Method(' harness`).\nRun tools/progress.py only with a TU-name filter (e.g. `progress.py audioengine`), in the foreground; never a whole subsystem and never in the background (a full run takes 10+ minutes and contends with other jobs).\nREPORT: write your full report (table, rules, split corrections, merge items, symbols.csv rows) as plain text to build/reports/{name}.txt; this overrides any instruction against writing report files. Final message: at most 5 lines.\n")
print(name,len(batch),sum(int(r['size']) for r in batch),sorted({r['tu'] for r in batch}))

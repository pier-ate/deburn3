"""Validate the WGSL the port emits (port/xd3d/shadergen_wgsl.cpp) with Dawn's Tint, the compiler Chrome uses.

usage: python tools/wgslcheck.py <dir> [--pipelines] [--limit N] [--stats] [--pairs]

<dir> is a $B3_WGSL_DUMP folder: <hash>.<vs|ps>.wgsl next to <hash>.<vs|ps>.hlsl (the native build writes both for
every shader the game generates; pc-port-web.md "Shaders: WGSL"). Every .wgsl goes through createShaderModule +
getCompilationInfo; --pipelines also builds a render pipeline for each against the WebGPU binding contract
(bind group 0: 0 VSC, 1 PSC, 2..5 textures, 6..9 samplers) with a generic partner stage. --stats adds the corpus
breakdown (kinds); --pairs compares each HLSL with its WGSL structurally (instruction list, constant / texture /
combiner-constant indices in order, samples, discards, output writes). Exit 0 only if every shader is valid.

Runner: tools/wgslcheck.mjs under Node with the `webgpu` npm package (Dawn bindings). Install once, outside the repo:
    mkdir D:/Tools/wgslcheck && cd D:/Tools/wgslcheck && npm init -y && npm i webgpu
($WGSLCHECK_WEBGPU = path of node_modules/webgpu/index.js if it lives elsewhere; $NODE = the node executable.)
Report: build/reports/wgslcheck.tsv (file, kind, ok, phase, first error).
"""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


CHUNK = 800   # Dawn's node binding crashes after a few thousand live shader modules: one process per chunk


def run(dir_, pipelines, limit):
    node = os.environ.get("NODE", "node")
    total = len([f for f in os.listdir(dir_) if f.endswith(".wgsl")])
    if limit:
        total = min(total, limit)
    rows = []
    for off in range(0, total, CHUNK):
        cmd = [node, os.path.join(ROOT, "tools", "wgslcheck.mjs"), dir_, "--offset", str(off),
               "--limit", str(min(CHUNK, total - off))]
        if pipelines:
            cmd.append("--pipelines")
        p = subprocess.run(cmd, capture_output=True, text=True, timeout=1200)
        got, summary = [], None
        for line in p.stdout.splitlines():
            try:
                j = json.loads(line)
            except ValueError:
                continue
            if j.get("summary"):
                summary = j
            else:
                got.append(j)
        if summary is None:
            print(f"checker died in chunk at {off} (exit {p.returncode}): {p.stderr[-500:]}")
            sys.exit(2)
        rows += got
    n_ok = sum(1 for r in rows if r["ok"])
    return rows, {"total": len(rows), "pass": n_ok, "fail": len(rows) - n_ok, "pipelines": pipelines}


def stats(dir_):
    kinds = {}
    for f in os.listdir(dir_):
        if f.endswith(".wgsl"):
            k = "vs" if ".vs." in f else "ps"
            text = open(os.path.join(dir_, f), encoding="utf8").read()
            sub = ("vertex-program" if "// 0: mac" in text or "var a0: i32" in text else "ff-vertex") if k == "vs" else \
                  ("combiner" if "var w_zero" in text or "var r1 = zero" in text else "ff-pixel")
            kinds[sub] = kinds.get(sub, 0) + 1
    n_hlsl = len([f for f in os.listdir(dir_) if f.endswith(".hlsl")])
    n_wgsl = len([f for f in os.listdir(dir_) if f.endswith(".wgsl")])
    print(f"corpus: {n_wgsl} wgsl / {n_hlsl} hlsl; " + ", ".join(f"{k} {v}" for k, v in sorted(kinds.items())))


def pairs(dir_):
    """Structural cross-check of every <hash>.<vs|ps>.hlsl against its .wgsl: the same instruction / stage comments,
    the same constant-register and texture-scale indices in the same order, the same number of samples and discards,
    the same number of statements per kind. Returns the mismatch list."""
    bad = []
    n = 0
    pats = {
        "inst": (r"// (\d+): mac (\d+) ilu (\d+) \(([0-9A-F ]+)\)", r"// (\d+): mac (\d+) ilu (\d+) \(([0-9A-F ]+)\)"),
        "c[]": (r"\bc\[(\d+|clamp\(a0 \+ \d+, 0, 191\))\]", r"vsc\.c\[(\d+|clamp\(a0 \+ \d+, 0, 191\))\]"),
        "xd[]": (r"\bxd\[(\d+)\]", r"vsc\.xd\[(\d+)\]"),
        "r[]": (r"\br\[(\d+)\]", r"\br\[(\d+)\]"),
        "pc[]": (r"\bpc([01])\[(\d+)\]", r"psc\.pc([01])\[(\d+)\]"),
        "texScale": (r"texScale\[(\d)\]", r"psc\.texScale\[(\d)\]"),
        "bump": (r"bump(?:Env|Lum)\[(\d)\]", r"psc\.bump(?:Env|Lum)\[(\d)\]"),
        "sample": (r"tex(\d)\.Sample\(smp(\d)", r"textureSample\(tex(\d), smp(\d)"),
        "stage": (r"// stage (\d+) (rgb|alpha)", r"// stage (\d+) (rgb|alpha)"),
        "discard": (r"\bdiscard\b", r"\bdiscard\b"),
        "fog": (r"FogFactor\(", r"FogFactor\("),
        "outwrite": (r"\b(o(?:D0|D1|Fog|Pts|B0|B1|T[0-3]))\.([xyzw]+) = ", r"\b(o(?:D0|D1|Fog|Pts|B0|B1|T[0-3]))\.([xyzw]) = "),
    }
    for f in sorted(os.listdir(dir_)):
        if not f.endswith(".hlsl"):
            continue
        w = f[:-5] + ".wgsl"
        if not os.path.exists(os.path.join(dir_, w)):
            bad.append((f, "no .wgsl"))
            continue
        n += 1
        h = open(os.path.join(dir_, f), encoding="utf8").read()
        g = open(os.path.join(dir_, w), encoding="utf8").read()
        h = re.sub(r"float4 \w+\[\d+\]", "", h)   # array declarations (cbuffer members, r[13])
        for name, (ph, pg) in pats.items():
            a = re.findall(ph, h)
            b = re.findall(pg, g)
            if name == "outwrite":   # HLSL writes a mask in one statement, WGSL one component each
                a = [(o, c) for o, m in a for c in m]
            if name == "r[]":        # a masked store is several per-component statements in WGSL: collapse repeats
                a = [x for i, x in enumerate(a) if i == 0 or x != a[i - 1]]
                b = [x for i, x in enumerate(b) if i == 0 or x != b[i - 1]]
            if a != b:
                bad.append((f, f"{name}: hlsl {len(a)} vs wgsl {len(b)}"))
    print(f"pairs: {n} hlsl/wgsl pairs compared, {len(bad)} structural mismatches")
    for b in bad[:20]:
        print("  MISMATCH", *b)
    return bad


def main():
    a = sys.argv[1:]
    if not a or a[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    limit = int(a[a.index("--limit") + 1]) if "--limit" in a else 0
    dir_ = next(x for x in a if not x.startswith("--") and not x.isdigit())
    rows, summary = run(dir_, "--pipelines" in a, limit)
    if "--stats" in a:
        stats(dir_)
    if "--pairs" in a:
        pairs(dir_)
    os.makedirs(os.path.join(ROOT, "build", "reports"), exist_ok=True)
    with open(os.path.join(ROOT, "build", "reports", "wgslcheck.tsv"), "w", encoding="utf8") as o:
        o.write("file\tkind\tok\tphase\tfirst_error\n")
        for r in rows:
            kind = "vs" if ".vs." in r["file"] else "ps"
            o.write(f"{r['file']}\t{kind}\t{int(r['ok'])}\t{r['phase']}\t{(r['errors'] or [''])[0]}\n")
    bad = [r for r in rows if not r["ok"]]
    for r in bad[:40]:
        print(f"FAIL {r['file']} ({r['phase']}): {r['errors'][0] if r['errors'] else '?'}")
    print(f"wgslcheck: {summary['pass']} / {summary['total']} valid"
          f"{' (with pipelines)' if summary.get('pipelines') else ''}")
    return 0 if summary["fail"] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())

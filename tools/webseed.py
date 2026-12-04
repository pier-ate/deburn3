"""(wb9) Merge WebGPU pipeline lists into the site's seed (docs/research/pc-port-web.md "Frame pacing and hitches (wb9)").

    python tools/webseed.py <list.bin> [<list.bin> ..] --out build/web_wb9/webgpu_seed.bin [--check]

A list is what the browser build writes to saves/_cache/webgpu_pipelines.bin (port/gfx/webgpu/wgpu_exec.cpp SaveWarm):
"B3WP", version, sizeof(PipelineState), shader count, pipeline count; per shader: hash (u64), stage (u32), length (u32),
WGSL; per pipeline: vs hash, fs hash (u64 each), colour / depth format (u32 each), strip (u8), the PipelineState bytes.
The lists are merged (shaders by hash, pipelines by all their fields), in the order given, and written to --out;
tools/webbuild.py --site copies <web out>/webgpu_seed.bin beside index.html, and the page creates every listed pipeline
at start-up (a browser's first session starts warm). --check only reads and counts. Python stdlib only.
"""
import argparse
import struct
import sys


def read_list(path):
    with open(path, "rb") as f:
        b = f.read()
    if b[:4] != b"B3WP":
        sys.exit(f"webseed: {path}: not a pipeline list")
    ver, psz, ns, np_ = struct.unpack_from("<IIII", b, 4)
    at = 20
    shaders, pipes = [], []
    for _ in range(ns):
        h, stage, n = struct.unpack_from("<QII", b, at)
        at += 16
        shaders.append((h, stage, b[at:at + n]))
        at += n
    for _ in range(np_):
        vs, fs, cf, df = struct.unpack_from("<QQII", b, at)
        at += 24
        strip = b[at]
        at += 1
        state = b[at:at + psz]
        at += psz
        pipes.append((vs, fs, cf, df, strip, state))
    if at != len(b):
        sys.exit(f"webseed: {path}: {len(b) - at} bytes left over (a damaged list?)")
    return ver, psz, shaders, pipes


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("lists", nargs="+")
    ap.add_argument("--out")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    ver = psz = None
    shaders, pipes, seen_s, seen_p = [], [], set(), set()
    for p in a.lists:
        v, z, ss, pp = read_list(p)
        if ver is None:
            ver, psz = v, z
        elif (v, z) != (ver, psz):
            sys.exit(f"webseed: {p}: version {v} / state size {z}, the first list has {ver} / {psz}")
        for s in ss:
            if s[0] not in seen_s:
                seen_s.add(s[0])
                shaders.append(s)
        for q in pp:
            if q not in seen_p:
                seen_p.add(q)
                pipes.append(q)
        print(f"{p}: {len(ss)} shaders, {len(pp)} pipelines")
    have = {s[0] for s in shaders}
    pipes = [q for q in pipes if q[0] in have and q[1] in have]
    print(f"merged: {len(shaders)} shaders, {len(pipes)} pipelines (version {ver}, state {psz} bytes)")
    if a.check or not a.out:
        return
    out = bytearray(b"B3WP" + struct.pack("<IIII", ver, psz, len(shaders), len(pipes)))
    for h, stage, text in shaders:
        out += struct.pack("<QII", h, stage, len(text)) + text
    for vs, fs, cf, df, strip, state in pipes:
        out += struct.pack("<QQII", vs, fs, cf, df) + bytes([strip]) + state
    with open(a.out, "wb") as f:
        f.write(out)
    print(f"wrote {a.out} ({len(out) // 1024} KB)")


if __name__ == "__main__":
    main()

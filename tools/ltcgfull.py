"""Whole-program LTCG build of all decompiled game source, diffed against the original.

usage: python tools/ltcgfull.py [--show-diffs] [--jobs N]

Compiles every src/**/*.cpp with the game flags (no harness drivers, no stand-ins), links them all
into one image with /LTCG, and compares every `// FUNCTION:` annotated function with the original,
using the same comparison as tools/harness.py.

This is the early-warning view of the Phase 5 final link. A function that matches in its harness but
not here was matched against a synthetic context: its real callers or callees, which are already
decompiled, give it a different convention or inlining. Functions whose callers aren't decompiled yet
are expected to differ here (with no visible callers LTCG keeps standard conventions), so the match
count rises with coverage. Neither this nor the harness proves byte-identity; only the final full
link's SHA-1 does.

Unresolved references (undecompiled code) are allowed with /FORCE:UNRESOLVED, and duplicate
definitions (per-TU header-inline copies, temporary duplicates) with /FORCE:MULTIPLE.
"""
import argparse
import concurrent.futures
import glob
import json
import os
import shlex
import sys

sys.path.insert(0, os.path.dirname(__file__))
import harness  # noqa: E402
import xdk  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = xdk.ROOT
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
OUT = os.path.join(ROOT, "build", "ltcgfull")


def compile_one(src):
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    obj = os.path.join(OUT, "obj", os.path.splitext(rel)[0].replace(os.sep, "__").replace("/", "__") + ".obj")
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    r = xdk.run("cl", ["/nologo", "/c", *shlex.split(FLAGS), "/D_XBOX", "/DNDEBUG",
                       f"/I{os.path.join(ROOT, 'include')}", src, f"/Fo{obj}"], capture_output=True, text=True)
    return src, obj, (r.stdout + r.stderr) if r.returncode else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--show-diffs", action="store_true")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    a = ap.parse_args()
    srcs = sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True))
    objs, failed = [], []
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for src, obj, err in ex.map(compile_one, srcs):
            if err:
                failed.append((src, err.strip().splitlines()[-1]))
            else:
                objs.append((src, obj))
    for src, err in failed:
        print(f"  compile error, skipped: {os.path.relpath(src, ROOT)}: {err}")

    # Minimal CRT stubs (as in tools/harness.py), in a .lib so real definitions win.
    support = os.path.join(OUT, "support.lib")
    stub_c = os.path.join(OUT, "stubs.c")
    open(stub_c, "w").write("int _fltused = 0x9875;\nint __cdecl _purecall(void) { return 0; }\n"
                            "long __cdecl _ftol2(void) { return 0; }\nvoid __cdecl _chkstk(void) { }\n")
    stub_obj = os.path.join(OUT, "stubs.obj")
    xdk.run("cl", ["/nologo", "/c", "/O1", stub_c, f"/Fo{stub_obj}"], capture_output=True, text=True)
    xdk.run("lib", ["/nologo", f"/OUT:{support}", stub_obj], capture_output=True, text=True)

    dll, mapf = os.path.join(OUT, "game.dll"), os.path.join(OUT, "game.map")
    rsp = os.path.join(OUT, "link.rsp")
    open(rsp, "w").write("\n".join(f'"{o}"' for _, o in objs) + f'\n"{support}"\n')
    r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:NOREF", "/LTCG",
                         "/FORCE:UNRESOLVED", "/FORCE:MULTIPLE", f"/MAP:{mapf}", f"/OUT:{dll}", f"@{rsp}"],
                capture_output=True, text=True)
    if not os.path.exists(dll):
        sys.exit("link failed:\n" + (r.stdout + r.stderr)[-3000:])

    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    orig = Xbe(os.path.join(ROOT, "orig", "default.xbe"))
    orig_starts = harness.original_function_starts()
    new_starts = sorted(set(syms.values()))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    new_img = (base, base + 0x1000000)

    per_file, total, matched = {}, 0, 0
    for src, _ in objs:
        rel = os.path.relpath(src, ROOT).replace(os.sep, "/")
        res = {}
        for va_s, name in harness.find_targets([src]):
            va = int(va_s, 16)
            cand = [s for s in syms if name in s]
            if len(cand) != 1:
                res[va_s] = "not emitted" if not cand else "ambiguous"
                continue
            sva = syms[cand[0]]
            o_end = next((f for f in orig_starts if f > va), None)
            n_end = next((v for v in new_starts if v > sva), None)
            o = harness.func_insns(orig.read_va(va, 4096), va, o_end)
            n = harness.func_insns(text[sva - tva:], sva, n_end)
            ok = harness.compare(o, n, orig_img, new_img, a.show_diffs) if a.show_diffs else \
                _quiet_compare(o, n, orig_img, new_img)
            res[va_s] = "MATCH" if ok else "differs"
        if res:
            per_file[rel] = res
            m = sum(v == "MATCH" for v in res.values())
            total += len(res)
            matched += m
            print(f"{rel:60} {m:4}/{len(res):<4} match in whole-program link")
    print(f"\nltcg-full: {matched}/{total} annotated functions match in the whole-program link "
          f"({len(failed)} files failed to compile)")
    json.dump(dict(files=per_file, matched=matched, total=total), open(os.path.join(OUT, "ltcgfull.json"), "w"),
              indent=1)


def _quiet_compare(o, n, orig_img, new_img):
    import contextlib
    import io
    with contextlib.redirect_stdout(io.StringIO()):
        return harness.compare(o, n, orig_img, new_img, False)


if __name__ == "__main__":
    main()

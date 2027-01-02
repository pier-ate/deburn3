"""The PC port as a 64-bit Windows program: every unit of src/ and port/ converted, compiled and linked (port/x64/README.md).

usage: python port/x64/build.py [--jobs 18] [--compile-only] [filter ..]      -> build/port64/deburn3_x64.exe

Needs build/port/data and deps of a 32-bit build (tools/portbuild.py --link --data), this tree's or the main checkout's. The compiler comes
from toolchain.py, the 64-bit helper DLLs from deps64.py; both are fetched or built on the first run. A unit is compiled again
when its preprocessed text or one of the tools here has changed.

Units: all of src/ and most of port/ go through convert.py and ir32.py with base 0: the exe is based at 0x10000 without address
randomisation, so that Windows gives out addresses from the bottom and all the game's memory lies in the low 4 GB. HOST units talk
to the system or a graphics card only and stay ordinary 64-bit code; port/x64/link64.py joins the two.
"""
import collections
import concurrent.futures
import glob
import hashlib
import inspect
import os
import re
import subprocess
import sys

import convert
import fixes
import ir32
import symbols

elf = None
if convert.LINUX:
    sys.path.insert(0, os.path.join(os.path.dirname(convert.HERE), "linux"))
    import elf

ROOT, OUT = convert.ROOT, convert.OUT
OBJ = os.path.join(OUT, "obj")
# port/ units that stay as they are (relative to port/)
HOST = ("gfx/", "online/nat.cpp", "platform/window.cpp", "platform/disc.cpp", "platform/gamefolder.cpp", "platform/contiguous.cpp",
        "platform/crash.cpp")
# not built: x86 diagnostics and fault handlers, and what port/x64 has its own version of
LEFT_OUT = {"xbeleaves/leafcheck.cpp": "runs the XBE's own x86 code", "platform/sseemu.cpp": "x86 fault handler for misaligned SSE operands"}
CODE_FLAGS = ["-O2", "-mavx", "-fms-runtime-lib=static"]
TOOLS = ["convert.py", "ir32.py", "vt32.h"]     # (fixes.py shows in the text)
_TOOL_HASH = None


def tool_hash():
    global _TOOL_HASH
    if _TOOL_HASH is None:
        h = hashlib.sha1()
        for t in TOOLS:
            with open(os.path.join(convert.HERE, t), "rb") as f:
                h.update(f.read())
        if elf:
            h.update(repr((elf.TRIPLE, elf.DEFINES, inspect.getsource(elf.fix))).encode())
        _TOOL_HASH = h.hexdigest()
    return _TOOL_HASH


def data_dir():
    own = os.path.join(ROOT, "build", "port", "data")
    return own if os.path.exists(os.path.join(own, "portcode.asm")) else os.path.join(convert.portbuild.repo_paths.INPUT_ROOT, "build", "port", "data")


def deps():
    own = os.path.join(ROOT, "build", "port", "deps")
    return own if os.path.exists(own) else os.path.join(convert.portbuild.repo_paths.INPUT_ROOT, "build", "port", "deps")


def dep_flags():
    d = deps()
    out = [x for p in ("vulkan-headers/include", "volk", "sdl3/include", "dxc/inc", "libjuice/include") for x in ("-I", os.path.join(d, p))]
    return elf.headers(d) + out + elf.DEFINES if elf else out


def units(filters):
    """[(kind, name below src/ or port/, source path or None)]"""
    out = [("src", rel, None) for rel in convert.portbuild.tus([])]
    for p, _ in convert.portbuild.port_sources():
        rel = os.path.relpath(p, os.path.join(ROOT, "port")).replace("\\", "/")
        if rel in LEFT_OUT or rel.startswith("x64/") or elf and rel.startswith(tuple(elf.LEFT_OUT)):
            continue
        out.append(("host" if rel.startswith(HOST) else "port", rel, p))
    for p in sorted(glob.glob(os.path.join(data_dir(), "standin_*.cpp")) + glob.glob(os.path.join(data_dir(), "portdata_relocs.cpp")) +
                    glob.glob(os.path.join(data_dir(), "portcode_alt.cpp"))):
        out.append(("port", "data/" + os.path.basename(p), p))
    for n in ("runtime.cc", "port_host.cc", "math64.cc"):       # (.cc: tools/portbuild.py takes every .cpp below port/ into the 32-bit build)
        out.append(("host", "x64/" + n, os.path.join(convert.HERE, n)))
    return [u for u in out if not filters or any(f in u[0] + ":" + u[1] for f in filters)]


def obj_path(kind, rel):
    return os.path.join(OBJ, kind + "__" + rel.replace("/", "__") + ".obj")


def compile_unit(u):
    """(unit, [errors], was it compiled)"""
    kind, rel, src = u
    obj = obj_path(kind, rel)
    try:
        env, clang = convert.setup()
        extra = dep_flags() if kind != "src" else []
        if kind != "src":           # (std::find's vector code takes the size of the value searched for, 8 bytes for a pointer, as the elements')
            extra = [*extra, "-D_CRT_SECURE_NO_WARNINGS", "-D_USE_STD_VECTOR_ALGORITHMS=0"]
        text, err = convert.preprocess(rel, src, extra=extra, port=kind != "src")
        if not text.strip() or "fatal error" in err or "error:" in err:
            return u, ["preprocessor: " + "\n".join(x for x in err.splitlines() if "error" in x)[:600]], True
        name = rel if kind == "src" else "port/" + rel
        if kind != "host" or name in fixes.UNITS:
            text = fixes.apply(text, name)
        digest = hashlib.sha1((tool_hash() + kind + " ".join(CODE_FLAGS)).encode() + text.encode("latin-1")).hexdigest()
        stamp = obj + ".sha1"
        if os.path.exists(obj) and os.path.exists(stamp) and open(stamp).read() == digest:
            return u, [], False
        new = os.path.join(OUT, "p" if kind != "src" else "x64", rel)
        os.makedirs(os.path.dirname(new), exist_ok=True)
        with open(new, "w", encoding="latin-1", newline="\n") as f:
            f.write(text if kind == "host" else convert.Unit(text, rel, port=kind == "port").convert())
        if kind == "host" and not elf:
            r = subprocess.run(convert.compile_cmd(new, rel, *CODE_FLAGS, "-c", "-o", obj, port=True), env=env, capture_output=True, timeout=300)
        else:
            r = subprocess.run(convert.compile_cmd(new, rel, *CODE_FLAGS, "-Xclang", "-disable-llvm-passes", "-S", "-emit-llvm", "-o", new + ".ll",
                                                   port=kind != "src"), env=env, capture_output=True, timeout=300)
            if not r.returncode:
                with open(new + ".ll", encoding="utf-8", errors="surrogateescape") as f:
                    ll = f.read()
                if kind != "host":
                    ll, _ = ir32.convert(ll, 0, symbols.address_list())
                if elf:
                    ll = elf.fix(ll)
                with open(new + ".ll", "w", encoding="utf-8", errors="surrogateescape", newline="\n") as f:
                    f.write(ll)
                target = "--target=" + elf.TRIPLE if elf else convert.TARGET
                r = subprocess.run([clang, target, "-Wno-everything", "-O2", "-ffunction-sections", "-c", new + ".ll", "-o", obj],
                                   env=env, capture_output=True, timeout=300)
        text = r.stderr.decode("latin-1")
        errs = [f"{m[0]}:{m[1]}: {m[3]}" for m in convert.ERR_RE.findall(text)]
        if r.returncode:
            if os.path.exists(obj):
                os.remove(obj)
            return u, errs or [text[-400:]], True
        with open(stamp, "w") as f:
            f.write(digest)
        return u, [], True
    except Exception as e:      # noqa: BLE001  (reported with the unit)
        import traceback
        return u, [f"{e!r} {traceback.format_exc()[-500:]}"], True


def main():
    args = sys.argv[1:]
    jobs, only = 18, "--compile-only" in args
    if only:
        args.remove("--compile-only")
    if "--jobs" in args:
        i = args.index("--jobs")
        jobs = int(args[i + 1])
        del args[i:i + 2]
    os.makedirs(OBJ, exist_ok=True)
    convert.setup()
    convert.portnoasm.write_headers()
    us = units(args)
    with concurrent.futures.ProcessPoolExecutor(jobs) as ex:
        res = list(ex.map(compile_unit, us))
    bad = [(u, e) for u, e, _ in res if e]
    kinds = collections.Counter(u[0] for u, e, _ in res if not e)
    print(f"{len(res) - len(bad)} of {len(res)} units ({dict(kinds)}), {sum(1 for r in res if r[2])} compiled now")
    for u, e in sorted(bad, key=lambda x: len(x[1])):
        print(f"{u[0]}:{u[1]}: {len(e)} errors")
        for x in e[:4]:
            print("    " + x.replace(ROOT + os.sep, "")[:260])
    if bad or only:
        sys.exit(1 if bad else 0)
    import deps64
    import link64
    if not deps64.build(deps()):
        sys.exit("the 64-bit b3wma.dll, b3xmv.dll or juice.dll was not built")
    sys.exit(0 if link64.link([obj_path(k, r) for k, r, _ in us]) else 1)


if __name__ == "__main__":
    main()

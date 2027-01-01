"""64-bit versions of the port's own DLLs: b3wma (songs), b3xmv (movies), juice (online play across routers), from the sources and with the
functions of tools/portdeps.py, which build them as 32-bit.

usage: python port/x64/deps64.py        -> build/port64/deps/{b3wma,b3xmv,juice}/*.{dll,lib}   (skipped when unchanged)
"""
import concurrent.futures
import glob
import os
import sys
import types

import convert

sys.path.insert(0, os.path.join(convert.ROOT, "tools"))
import portdeps  # noqa: E402

OUT = os.path.join(convert.OUT, "deps")
NAMES = ("b3wma", "b3xmv", "juice")


def run64(cmd, **kw):
    """the same command for a 64-bit machine"""
    return _run(["/MACHINE:X64" if c == "/MACHINE:X86" else c for c in cmd if c != "/arch:SSE2"], **kw)


_run = portdeps.subprocess.run


def build(source):
    """True when all three are there. `source`: the folder with the unpacked sources (build/port/deps)"""
    import link64
    env, _ = convert.setup()
    msvc = next(os.path.dirname(p) for p in env["INCLUDE"].split(";") if os.path.exists(os.path.join(os.path.dirname(p), "bin", "Hostx64", "x64", "cl.exe")))
    cl = os.path.join(msvc, "bin", "Hostx64", "x64", "cl.exe")
    env = dict(env, LIB=";".join(link64.libraries(env)), PATH=os.path.dirname(cl) + ";" + env["PATH"])
    portdeps.subprocess = types.SimpleNamespace(run=run64)
    jobs = [(portdeps.build_wma, "ffmpeg", "b3wma"), (portdeps.build_xmv, "ffmpeg", "b3xmv"), (portdeps.build_juice, "libjuice", "juice")]
    with concurrent.futures.ThreadPoolExecutor(3) as ex:
        return all(ex.map(lambda j: j[0](env, cl, src=os.path.join(source, j[1]), out=os.path.join(OUT, j[2])), jobs))


def libs():
    return [p for n in NAMES for p in glob.glob(os.path.join(OUT, n, n + ".lib"))]


def dlls():
    return [p for n in NAMES for p in glob.glob(os.path.join(OUT, n, n + ".dll"))]


if __name__ == "__main__":
    import build as b
    sys.exit(0 if build(b.deps()) else 1)

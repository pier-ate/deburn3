"""Build deburn3-lobby, the lobby server for deburn3's online play (on2, 2026-11-29).

    python port/lobbyserver/build.py            # -> build/lobbyserver/deburn3-lobby(.exe)
    python port/lobbyserver/build.py --test     # also builds and runs the codec unit tests
    python port/lobbyserver/build.py --out DIR  # another output folder

Windows: Visual Studio 2022's x64 cl.exe, found through vswhere (the same install tools/portbuild.py uses), linked
against ws2_32.lib. Elsewhere: $CXX, else c++ / g++ / clang++, -std=c++17. The server is a separate program from
deburn3.exe; tools/portbuild.py leaves port/lobbyserver/ out of the game's build.

on6: the STUN / TURN side (NAT traversal) is libjuice's juice_server, compiled in from the sources tools/portdeps.py
pins (build/port/deps/libjuice/, fetched if missing; MPL 2.0, linked statically: the libjuice files are unchanged and
their source is the pinned release). --no-juice builds without it.
"""
import argparse
import glob
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SOURCES = ["lobbyserver.cpp"]
TESTS = ["codec_test.cpp"]


def find_msvc():
    vswhere = r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
    path = subprocess.run([vswhere, "-latest", "-property", "installationPath"], capture_output=True,
                          text=True, timeout=60).stdout.strip()
    if not path:
        sys.exit("Visual Studio not found (vswhere)")
    msvc = sorted(glob.glob(os.path.join(path, "VC", "Tools", "MSVC", "*")))[-1]
    kits = r"C:\Program Files (x86)\Windows Kits\10"
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools"))
    import winsdk
    kver = winsdk.sdk_version()
    env = dict(os.environ)
    env["INCLUDE"] = ";".join([os.path.join(msvc, "include")] +
                              [os.path.join(kits, "Include", kver, d) for d in ("ucrt", "um", "shared")])
    env["LIB"] = ";".join([os.path.join(msvc, "lib", "x64")] +
                          [os.path.join(kits, "Lib", kver, d, "x64") for d in ("ucrt", "um")])
    env["PATH"] = os.path.join(msvc, "bin", "Hostx64", "x64") + ";" + env.get("PATH", "")
    return env, os.path.join(msvc, "bin", "Hostx64", "x64", "cl.exe")


def juice_sources():
    """on6: the libjuice sources (STUN / TURN server, MPL 2.0) from tools/portdeps.py's pin, fetched into
    build/port/deps/libjuice/ if missing; None when they cannot be had (the server then builds without STUN)."""
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    try:
        import portdeps
        if not portdeps.ensure(names=["libjuice"], quiet=True):
            return None
        src = os.path.join(portdeps.DEPS, "libjuice")
        return src, [os.path.join(src, s) for s in portdeps.JUICE_SOURCES], portdeps.JUICE_DEFINES
    except Exception as e:      # no network, no tools/: build without libjuice
        print("libjuice not available (%s): building without STUN / TURN" % e)
        return None


def build_msvc(name, sources, out, objdir, juice=None):
    env, cl = find_msvc()
    exe = os.path.join(out, name + ".exe")
    extra, libs = [], []
    if juice:
        src, files, defines = juice
        jflags = ["/DJUICE_STATIC", *["/D" + d for d in defines], "/I" + os.path.join(src, "include", "juice"),
                  "/I" + os.path.join(src, "include")]
        r = subprocess.run([cl, "/nologo", "/c", "/TC", "/O2", "/W0", "/MT", *jflags, "/Fo" + objdir + "\\"] + files,
                           env=env, capture_output=True, text=True, timeout=300)
        if r.returncode != 0:
            sys.stdout.write(r.stdout + r.stderr)
            sys.exit("build of libjuice failed")
        extra = [os.path.join(objdir, os.path.basename(f)[:-2] + ".obj") for f in files]
        extra += ["/DDEBURN_LOBBY_JUICE", "/DJUICE_STATIC", "/I" + os.path.join(src, "include")]
        libs = ["bcrypt.lib", "advapi32.lib"]
    cmd = [cl, "/nologo", "/std:c++17", "/O2", "/W4", "/EHsc", "/MT", "/DNDEBUG", "/Fo" + objdir + "\\",
           "/Fe" + exe] + [os.path.join(HERE, s) for s in sources] + extra + ["/link", "ws2_32.lib"] + libs
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        sys.stdout.write(r.stdout + r.stderr)
        sys.exit("build of %s failed" % name)
    warnings = [line for line in r.stdout.splitlines() if "warning" in line]
    for line in warnings:
        print(line)
    return exe


def build_posix(name, sources, out, objdir, juice=None):
    cxx = os.environ.get("CXX") or shutil.which("c++") or shutil.which("g++") or shutil.which("clang++")
    if not cxx:
        sys.exit("no C++ compiler found (set CXX)")
    exe = os.path.join(out, name)
    extra = []
    if juice:
        cc = os.environ.get("CC") or shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        if not cc:
            sys.exit("no C compiler found for libjuice (set CC)")
        src, files, defines = juice
        for f in files:
            o = os.path.join(objdir, os.path.basename(f)[:-2] + ".o")
            r = subprocess.run([cc, "-c", "-O2", "-std=gnu11", "-DJUICE_STATIC", *["-D" + d for d in defines],
                                "-I" + os.path.join(src, "include", "juice"), "-I" + os.path.join(src, "include"),
                                "-o", o, f], capture_output=True, text=True, timeout=300)
            if r.returncode != 0:
                sys.stdout.write(r.stdout + r.stderr)
                sys.exit("build of libjuice failed")
            extra.append(o)
        extra = ["-DDEBURN_LOBBY_JUICE", "-DJUICE_STATIC", "-I" + os.path.join(src, "include")] + extra + ["-pthread"]
    cmd = [cxx, "-std=c++17", "-O2", "-Wall", "-Wextra", "-o", exe] + [os.path.join(HERE, s) for s in sources] + extra
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        sys.stdout.write(r.stdout + r.stderr)
        sys.exit("build of %s failed" % name)
    sys.stdout.write(r.stderr)
    return exe


def build(name, sources, out, juice=None):
    objdir = os.path.join(out, "obj_" + name)
    os.makedirs(objdir, exist_ok=True)
    if os.name == "nt":
        return build_msvc(name, sources, out, objdir, juice)
    return build_posix(name, sources, out, objdir, juice)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "lobbyserver"))
    ap.add_argument("--test", action="store_true", help="build and run the codec unit tests too")
    ap.add_argument("--no-juice", action="store_true", help="build without libjuice (no STUN / TURN server)")
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    exe = build("deburn3-lobby", SOURCES, args.out, None if args.no_juice else juice_sources())
    print("built", os.path.relpath(exe, ROOT))
    if args.test:
        test = build("codec_test", TESTS, args.out)
        r = subprocess.run([test], capture_output=True, text=True, timeout=60)
        sys.stdout.write(r.stdout)
        if r.returncode != 0:
            sys.exit("codec tests failed")


if __name__ == "__main__":
    main()

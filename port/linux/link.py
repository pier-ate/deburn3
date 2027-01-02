"""The Linux half of the Linux build (make.py starts it in WSL; a Linux machine needs only this step and what it gets as input).

usage: python3 port/linux/link.py OUT DEPS [--cache FOLDER]
    OUT     build/linux64: holds objects.tar (pack.py), gets the program and its libraries in OUT/deburn3-linux
    DEPS    build/port/deps: the sources of FFmpeg and libjuice (tools/portdeps.py)
    FOLDER  for what is kept between two runs, on a Linux file system (default: ~/.cache/deburn3-build)

Needs gcc, g++, cmake, python3 and apt-get; no root. SDL's build wants the headers of every desktop and sound system: they are fetched as
Ubuntu's packages and unpacked in FOLDER, not installed.
"""
import concurrent.futures
import glob
import hashlib
import os
import shutil
import subprocess
import sys
import tarfile
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "tools"))

# name -> (address, sha256)
PINS = {
    "sdl3": ("https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20.tar.gz",
             "f3bb06f55bed9557227a700af2ea62e49497ebdf58037732a731a5fb3ef8581f"),
    "dxc": ("https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2609/linux_dxc_2026_09_28.x86_x64.tar.gz",
            "96faadc7f5c282d2ffda49804beb4c3ee38127bc252b723234e3c5cdf7aa39a1"),
}
# what SDL loads at run time when it is there; its build reads their headers and the libraries' names
PACKAGES = """libx11-dev libx11-6 libxext-dev libxext6 libxcursor-dev libxcursor1 libxi-dev libxi6 libxfixes-dev libxfixes3 libxrandr-dev
    libxrandr2 libxrender-dev libxrender1 libxss-dev libxss1 libxtst-dev libxtst6 libxkbcommon-dev libxkbcommon0 x11proto-dev libxcb1-dev libxcb1
    libxau-dev libxau6 libxdmcp-dev libxdmcp6 libwayland-dev libwayland-bin libwayland-client0 libwayland-cursor0 libwayland-egl1 libwayland-server0
    libffi-dev libdecor-0-dev libdecor-0-0 libpulse-dev libpulse0 libasound2-dev libpipewire-0.3-dev libspa-0.2-dev libudev-dev libudev1
    libdbus-1-dev libdbus-1-3 libegl-dev libegl1 libgl-dev libgles-dev libdrm-dev libdrm2 libgbm-dev libgbm1""".split()
PACKAGES_EITHER = [("libasound2t64", "libasound2"), ("libpipewire-0.3-0t64", "libpipewire-0.3-0")]      # Ubuntu 24.04's name, 22.04's

# the address of the program: above the Xbox' data (memory.c). Not relocatable, as the game keeps addresses of its data in 4 bytes
BASE = 0x800000
CFLAGS = ["-O2", "-g1", "-std=gnu17", "-Wall", "-Wno-attributes", "-fno-strict-aliasing", "-fno-pie", "-fno-builtin", "-mno-red-zone"]


def run(cmd, timeout=600, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout, **kw)
    if r.returncode:
        raise SystemExit(f"{' '.join(cmd[:12])} ..: exit {r.returncode}\n{(r.stdout + r.stderr)[-6000:]}")
    return r.stdout + r.stderr


def stamp(path, *what):
    """True when `path` was made from the same; call again with the same after making it"""
    h = hashlib.sha256(repr(what).encode()).hexdigest()
    f = path + ".from"
    if os.path.exists(path) and os.path.exists(f) and open(f).read() == h:
        return True, lambda: None
    return False, lambda: open(f, "w").write(h)


def digest(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest() if hasattr(hashlib, "file_digest") else hashlib.sha256(f.read()).hexdigest()


def fetch(name, cache):
    """the unpacked release"""
    url, sha = PINS[name]
    archive, to = os.path.join(cache, url.rsplit("/", 1)[1]), os.path.join(cache, name + "-" + sha[:8])
    if os.path.exists(to):
        return to
    if not os.path.exists(archive) or digest(archive) != sha:
        print("fetching", url, flush=True)
        with urllib.request.urlopen(url, timeout=120) as r, open(archive, "wb") as f:
            shutil.copyfileobj(r, f)
        if digest(archive) != sha:
            raise SystemExit(f"{archive}: not the pinned file")
    shutil.rmtree(to + ".tmp", ignore_errors=True)
    with tarfile.open(archive) as t:
        t.extractall(to + ".tmp", filter="data")
    os.rename(to + ".tmp", to)
    return to


def sysroot(cache):
    """the headers and libraries of PACKAGES, unpacked"""
    to, debs = os.path.join(cache, "sysroot"), os.path.join(cache, "debs")
    names = list(PACKAGES)
    for pair in PACKAGES_EITHER:
        names += [next((p for p in pair if subprocess.run(["apt-cache", "show", p], capture_output=True, timeout=60).stdout), pair[0])]
    good, made = stamp(to, names)
    if good:
        return to
    shutil.rmtree(to, ignore_errors=True)
    shutil.rmtree(debs, ignore_errors=True)
    os.makedirs(debs)
    print(f"fetching {len(names)} packages for SDL's build", flush=True)
    run(["apt-get", "download", *names], cwd=debs, timeout=900)
    for d in glob.glob(os.path.join(debs, "*.deb")):
        run(["dpkg", "-x", d, to])
    made()
    return to


def sdl(cache):
    source = glob.glob(os.path.join(fetch("sdl3", cache), "SDL3-*"))[0]
    out = os.path.join(cache, "sdl-build")
    lib = os.path.join(out, "libSDL3.so.0")
    args = ["-DCMAKE_BUILD_TYPE=Release", "-DSDL_TESTS=OFF", "-DSDL_EXAMPLES=OFF", "-DSDL_TEST_LIBRARY=OFF", "-DSDL_STATIC=OFF", "-DSDL_SHARED=ON",
            "-DSDL_RPATH=OFF", "-DSDL_JACK=OFF", "-DSDL_SNDIO=OFF"]
    good, made = stamp(lib, PINS["sdl3"], args, PACKAGES)
    if not good:
        root = sysroot(cache)
        arch = os.path.join(root, "usr", "lib", "x86_64-linux-gnu")
        env = dict(os.environ, PKG_CONFIG_SYSROOT_DIR=root, PATH=os.path.join(root, "usr", "bin") + ":" + os.environ["PATH"],
                   PKG_CONFIG_LIBDIR=f"{arch}/pkgconfig:{root}/usr/share/pkgconfig", LD_LIBRARY_PATH=arch)
        flags = f"-isystem {root}/usr/include -isystem {root}/usr/include/x86_64-linux-gnu"
        shutil.rmtree(out, ignore_errors=True)
        print("building SDL3", flush=True)
        run(["cmake", "-S", source, "-B", out, *args, f"-DCMAKE_PREFIX_PATH={root}/usr", f"-DCMAKE_LIBRARY_PATH={arch}",
                    f"-DCMAKE_INCLUDE_PATH={root}/usr/include", f"-DCMAKE_C_FLAGS={flags}", f"-DWAYLAND_SCANNER={root}/usr/bin/wayland-scanner"],
                   env=env)
        have = "".join(open(p).read() for p in glob.glob(os.path.join(out, "**", "SDL_build_config.h"), recursive=True))
        lost = [w for w in ("SDL_VIDEO_DRIVER_X11", "SDL_VIDEO_DRIVER_WAYLAND", "SDL_AUDIO_DRIVER_ALSA", "SDL_AUDIO_DRIVER_PULSEAUDIO",
                            "SDL_AUDIO_DRIVER_PIPEWIRE", "SDL_VIDEO_VULKAN", "HAVE_LIBUDEV_H", "HAVE_DBUS_DBUS_H") if f"#define {w} 1" not in have]
        if lost:
            raise SystemExit("SDL3 would be built without " + ", ".join(lost))
        run(["cmake", "--build", out, "-j", str(os.cpu_count())], env=env, timeout=1800)
        made()
    return source, lib


def library(name, sources, flags, cache, out, libs=()):
    """a shared library from C sources: [(file, more flags)]"""
    lib = os.path.join(out, f"lib{name}.so")
    good, made = stamp(lib, [(s, f, digest(s)) for s, f in sources], flags, libs)
    if good:
        return lib
    print(f"building {name}", flush=True)
    obj = os.path.join(cache, name)
    shutil.rmtree(obj, ignore_errors=True)
    os.makedirs(obj)

    def one(job):
        i, (s, more) = job
        o = os.path.join(obj, f"{i}_{os.path.basename(s)}.o")
        run(["gcc", "-c", "-O2", "-fPIC", "-w", "-fvisibility=hidden", *flags, *more, s, "-o", o])
        return o
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as ex:
        objs = list(ex.map(one, enumerate(sources)))
    run(["gcc", "-shared", "-Wl,-z,defs", f"-Wl,-soname,lib{name}.so", "-Wl,-Bsymbolic", *objs, *libs, "-o", lib])
    made()
    return lib


def libraries(deps, cache, out):
    """the decoders and libjuice, from the sources that the Windows build takes, with its lists of files"""
    import portdeps
    glue, source, juice = os.path.join(ROOT, "port", "audio", "ffmpeg"), os.path.join(deps, "ffmpeg"), os.path.join(deps, "libjuice")
    version = open(os.path.join(source, "VERSION")).read().strip()
    common = ["-std=gnu11", "-fno-math-errno", "-ffp-contract=off", "-DHAVE_AV_CONFIG_H"]
    wma = [(os.path.join(glue, "b3wma.c"), [])] + [(os.path.join(source, s), []) for s in portdeps.WMA_SOURCES]
    xmv = [(os.path.join(glue, "b3xmv.c"), [])] + [(os.path.join(source, s), ["-I" + os.path.join(source, "libavcodec")] if s.count("/") > 1 else [])
                                                 for s in portdeps.XMV_SOURCES + ["libavutil/file_open.c"] if os.path.exists(os.path.join(source, s))]
    return [
        library("b3wma", wma, common + [f"-I{glue}", f"-I{source}", f'-DB3WMA_FFMPEG_VERSION="{version}"'], cache, out, ["-lm"]),
        library("b3xmv", xmv, common + [f"-I{glue}/video", f"-I{glue}", f"-I{source}", f'-DB3XMV_FFMPEG_VERSION="{version}"'],
                cache, out, ["-lm", "-lpthread"]),
        library("juice", [(os.path.join(juice, s), []) for s in portdeps.JUICE_SOURCES],
                ["-std=gnu11", "-DUSE_NETTLE=0", "-DRELEASE=1", "-DJUICE_EXPORTS", f"-I{juice}/include/juice", f"-I{juice}/include"], cache, out,
                ["-lpthread"])]


def runtime(obj, sdl_source, dxc):
    """this folder's own sources"""
    objs = []
    for s in sorted(glob.glob(os.path.join(HERE, "*.c")) + glob.glob(os.path.join(HERE, "*.cc"))):
        o = os.path.join(obj, os.path.basename(s) + ".o")
        cc = ["g++", "-std=c++17", "-O2", "-g1", "-fno-pie", "-w", "-fms-extensions"] if s.endswith(".cc") else ["gcc", *CFLAGS]
        text = run([*cc, "-c", s, "-o", o, "-I" + os.path.join(sdl_source, "include"), "-I" + os.path.join(dxc, "include"),
                    "-I" + os.path.join(ROOT, "port", "audio", "ffmpeg")])
        if "warning" in text:
            print(text)
        objs.append(o)
    return objs


def traps(names):
    """functions for what nothing provides: they say their name and stop (port/x64/port_host.cc Port64Missing, Windows' convention). Variables
    among them read as 0"""
    text = [".text"]
    for i, n in enumerate(names):
        text += [f'.globl "{n}"', f'"{n}":', f"\tmovabs $t{i}, %rcx", "\tsub $40, %rsp", "\tcall w32_Port64Missing"]
    text.append('.section .rodata,"a"')
    for i, n in enumerate(names):
        text.append(f't{i}:\t.asciz "{n}"')
    return "\n".join(text + ['.section .note.GNU-stack,"",@progbits', ""])


def main():
    args = sys.argv[1:]
    cache = os.path.expanduser("~/.cache/deburn3-build")
    if "--cache" in args:
        i = args.index("--cache")
        cache = args[i + 1]
        del args[i:i + 2]
    out, deps = args
    bin_ = os.path.join(cache, "deburn3-linux")
    obj = os.path.join(cache, "obj")
    for d in (bin_, obj):
        os.makedirs(d, exist_ok=True)
    game = os.path.join(cache, "game")
    tar = os.path.join(out, "objects.tar")
    good, made = stamp(game, os.path.getmtime(tar), os.path.getsize(tar))
    if not good:
        shutil.rmtree(game, ignore_errors=True)
        with tarfile.open(tar) as t:
            t.extractall(game, filter="data")
            order = [m.name for m in t.getmembers() if m.name.endswith(".obj")]
        with open(os.path.join(game, "order.txt"), "w") as f:
            f.write("\n".join(order))
        made()
    order = open(os.path.join(game, "order.txt")).read().split("\n")
    sdl_source, sdl_lib = sdl(cache)
    dxc = fetch("dxc", cache)
    libs = libraries(deps, cache, bin_)
    shutil.copy2(os.path.realpath(sdl_lib), os.path.join(bin_, "libSDL3.so.0"))
    shutil.copy2(glob.glob(os.path.join(dxc, "lib", "libdxcompiler.so"))[0], bin_)
    objs = runtime(obj, sdl_source, dxc)
    exe = os.path.join(bin_, "deburn3")
    missing = os.path.join(obj, "missing.s")
    rsp = os.path.join(obj, "link.rsp")
    # the order of the objects is that of the start-up code in them
    with open(rsp, "w") as f:
        f.write("\n".join([os.path.join(game, o) for o in order] + objs + [missing, os.path.join(bin_, "libSDL3.so.0"), *libs]))
    cmd = ["g++", "-no-pie", "@" + rsp, "-o", exe, f"-Wl,-Ttext-segment={BASE:#x}", "-Wl,-z,noexecstack", "-Wl,-z,now", "-Wl,-rpath,$ORIGIN",
           f"-Wl,-Map,{exe}.map", "-Wl,--unresolved-symbols=report-all", "-Wl,--no-demangle",
           "-ldl", "-lm", "-lpthread"]
    with open(missing, "w") as f:
        f.write(traps([]))
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=900)
    names = sorted({line.rsplit("undefined reference to `", 1)[1].rstrip("'") for line in r.stderr.splitlines() if "undefined reference to `" in line})
    if names:
        with open(missing, "w") as f:
            f.write(traps(names))
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=900)
    log = os.path.join(out, "link.log")
    with open(log, "w") as f:
        f.write("\n".join(names) + "\n\n" + r.stdout + r.stderr)
    print(f"link: exit {r.returncode}; {len(names)} traps ({log})")
    print("C functions among them:", " ".join(n for n in names if not n.startswith("?")) or "none")
    if r.returncode:
        print((r.stdout + r.stderr)[-3000:])
        sys.exit(1)
    to = os.path.join(out, "deburn3-linux")
    os.makedirs(to, exist_ok=True)
    for p in glob.glob(os.path.join(bin_, "*")):
        if not p.endswith(".from"):
            shutil.copy2(p, to)
    print("->", to)


if __name__ == "__main__":
    main()

"""PC-port third-party dependencies: download pinned releases into build/port/deps/ (never committed).

usage: python tools/portdeps.py [--update] [--check]
       (no flag)  fetch whatever is missing, verify every archive against tools/portdeps.lock
       --update   record the SHA-256 of archives the lock does not pin yet (or whose url changed)
       --check    exit 1 unless every dependency is extracted and matches the lock (no downloads)

Each dependency comes from its project's official GitHub release (or tag archive), is verified against the SHA-256
in tools/portdeps.lock (name, version, url, sha256; tab-separated, committed) and extracted to
build/port/deps/<name>/. Nothing about the user or the project is sent: a plain GET with a generic User-Agent.

- vulkan-headers: KhronosGroup/Vulkan-Headers (include/vulkan, include/vk_video)
- volk: zeux/volk (volk.c / volk.h: loads vulkan-1.dll at run time, so the port needs no import library)
- dxc: microsoft/DirectXShaderCompiler (bin/x64/dxc.exe + dxcompiler.dll + dxil.dll, run out of process)
- sdl3: libsdl-org/SDL 3.x VC devel zip (include/SDL3, lib/x86/SDL3.lib + SDL3.dll)
- ffmpeg: the FFmpeg source release tarball from ffmpeg.org; build_wma() compiles its WMA v2 decoder (19 files) with
  port/audio/ffmpeg/ into build/port/deps/b3wma/b3wma.dll + b3wma.lib (LGPL 2.1+, its own DLL); build_xmv()
  compiles its WMV2 video decoder and the libavcodec core (~120 files) with port/audio/ffmpeg/video/ and the XMV
  reader port/audio/ffmpeg/b3xmv.c into build/port/deps/b3xmv/b3xmv.dll + b3xmv.lib (LGPL 2.1+, its own DLL)
- libjuice: paullouisageneau/libjuice tag archive (on6: ICE / STUN / TURN, MPL 2.0); build_juice() compiles it into
  build/port/deps/juice/juice.dll + juice.lib (its own DLL, delay-loaded); port/lobbyserver/build.py compiles the
  same sources into the lobby server's STUN / TURN side

tools/portbuild.py calls ensure() before compiling port/ and uses paths() for include paths, libraries and the
DLLs it copies next to build/port/deburn3.exe.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEPS = os.path.join(ROOT, "build", "port", "deps")
LOCK = os.path.join(ROOT, "tools", "portdeps.lock")

# name -> (version, url); the lock pins the sha256 of each url
PINS = {
    "vulkan-headers": ("vulkan-sdk-1.4.363.0",
                       "https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/vulkan-sdk-1.4.363.0.zip"),
    "volk": ("vulkan-sdk-1.4.363.0", "https://github.com/zeux/volk/archive/refs/tags/vulkan-sdk-1.4.363.0.zip"),
    "dxc": ("v1.9.2609",
            "https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2609/dxc_2026_09_29.zip"),
    "sdl3": ("3.4.20",
             "https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-devel-3.4.20-VC.zip"),
    # source release; only the WMA v2 and WMV2 decoders are compiled from it (build_wma -> b3wma.dll,
    # build_xmv -> b3xmv.dll)
    "ffmpeg": ("8.1.3", "https://ffmpeg.org/releases/ffmpeg-8.1.3.tar.xz"),
    # on6: ICE / STUN / TURN for online play across NATs (build_juice -> juice.dll, LGPL 2.1: its own DLL; the
    # lobby server compiles the same sources for its STUN / TURN side, port/lobbyserver/build.py)
    "libjuice": ("v1.7.5", "https://github.com/paullouisageneau/libjuice/archive/refs/tags/v1.7.5.zip"),
}


def read_lock():
    out = {}
    if os.path.exists(LOCK):
        for line in open(LOCK, encoding="utf-8"):
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            name, version, url, sha = line.split("\t")
            out[name] = (version, url, sha)
    return out


def write_lock(lock):
    lines = ["# tools/portdeps.py: pinned PC-port dependencies (name, version, url, sha256 of the archive)"]
    for name in sorted(lock):
        lines.append("\t".join((name,) + tuple(lock[name])))
    with open(LOCK, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def download(url, path):
    req = urllib.request.Request(url, headers={"User-Agent": "portdeps/1.0"})
    tmp = path + ".part"
    with urllib.request.urlopen(req, timeout=120) as r, open(tmp, "wb") as f:
        shutil.copyfileobj(r, f)
    os.replace(tmp, path)


def extract_tar(archive, dest):
    """Extract a .tar.xz / .tar.gz into dest, stripping its single top-level folder (FFmpeg's release tarball);
    regular files and folders only."""
    with tarfile.open(archive) as t:
        members = [m for m in t.getmembers() if m.isfile()]
        tops = {m.name.split("/", 1)[0] for m in members}
        strip = len(tops) == 1 and all("/" in m.name for m in members)
        for m in members:
            name = m.name.split("/", 1)[1] if strip else m.name
            target = os.path.normpath(os.path.join(dest, name))
            if not target.startswith(os.path.normpath(dest) + os.sep):
                raise RuntimeError(f"{archive}: unsafe path {m.name}")
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with t.extractfile(m) as src, open(target, "wb") as out:
                shutil.copyfileobj(src, out)


def extract(archive, dest):
    """Extract a zip into dest; a single top-level folder (GitHub tag archives, SDL's devel zip) is stripped."""
    if os.path.isdir(dest):
        shutil.rmtree(dest)
    if archive.endswith((".tar.xz", ".tar.gz", ".tgz")):
        return extract_tar(archive, dest)
    with zipfile.ZipFile(archive) as z:
        names = [n for n in z.namelist() if n and not n.endswith("/")]
        tops = {n.split("/", 1)[0] for n in z.namelist()}
        strip = len(tops) == 1 and all("/" in n for n in names)
        for info in z.infolist():
            name = info.filename
            if strip:
                name = name.split("/", 1)[1] if "/" in name else ""
            if not name or name.endswith("/"):
                continue
            target = os.path.normpath(os.path.join(dest, name))
            if not target.startswith(os.path.normpath(dest) + os.sep):
                raise RuntimeError(f"{archive}: unsafe path {info.filename}")
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with z.open(info) as src, open(target, "wb") as out:
                shutil.copyfileobj(src, out)


def ensure(update=False, check_only=False, quiet=False, names=None):
    """Fetch, verify and extract every pinned dependency (or only `names`). Returns True if all are ready."""
    lock = read_lock()
    os.makedirs(DEPS, exist_ok=True)
    ok = True
    changed = False
    for name, (version, url) in PINS.items():
        if names and name not in names:
            continue
        archive = os.path.join(DEPS, name + "-" + os.path.basename(url))
        dest = os.path.join(DEPS, name)
        stamp = os.path.join(dest, ".portdeps")
        pinned = lock.get(name)
        if pinned and pinned[1] != url:
            pinned = None                       # the url changed: needs --update
        if check_only:
            good = pinned and os.path.exists(stamp) and open(stamp).read().strip() == pinned[2]
            if not good:
                print(f"portdeps: {name} {version} not ready")
                ok = False
            continue
        if pinned and os.path.exists(stamp) and open(stamp).read().strip() == pinned[2]:
            continue
        if not os.path.exists(archive):
            if not quiet:
                print(f"portdeps: downloading {name} {version}")
            download(url, archive)
        digest = sha256(archive)
        if pinned is None:
            if not update:
                print(f"portdeps: {name}: not in tools/portdeps.lock (run with --update to pin {digest})")
                ok = False
                continue
            lock[name] = (version, url, digest)
            changed = True
        elif pinned[2] != digest:
            print(f"portdeps: {name}: SHA-256 mismatch ({digest}, lock {pinned[2]}); archive left at {archive}")
            ok = False
            continue
        extract(archive, dest)
        with open(stamp, "w") as f:
            f.write(digest + "\n")
        if not quiet:
            print(f"portdeps: {name} {version} ready")
    if changed:
        write_lock(lock)
    return ok


# b3wma.dll: FFmpeg's WMA v2 decoder, compiled straight from the pinned release's sources with the hand-written
# configuration in port/audio/ffmpeg/ (config.h, config_components.h, libavutil/avconfig.h) and the glue
# port/audio/ffmpeg/b3wma.c (API: b3wma.h). No configure / make / assembler; portable C only. LGPL 2.1+: kept in
# its own DLL so it can be rebuilt or replaced on its own (docs/research/pc-port.md "Audio").
WMA_GLUE = os.path.join(ROOT, "port", "audio", "ffmpeg")
WMA_SOURCES = [
    "libavcodec/wmadec.c", "libavcodec/wma.c", "libavcodec/wma_common.c", "libavcodec/wma_freqs.c",
    "libavcodec/aactab.c", "libavcodec/sinewin.c", "libavcodec/vlc.c",
    "libavutil/tx.c", "libavutil/tx_float.c", "libavutil/tx_double.c", "libavutil/tx_int32.c",
    "libavutil/float_dsp.c", "libavutil/float_scalarproduct.c", "libavutil/mem.c", "libavutil/log2_tab.c",
    "libavutil/reverse.c", "libavutil/mathematics.c", "libavutil/rational.c", "libavutil/bprint.c",
]
WMA_CFLAGS = ["/nologo", "/c", "/TC", "/std:c11", "/experimental:c11atomics", "/O2", "/W0", "/MT", "/arch:SSE2",
              "/fp:precise", "/GS-", "/DHAVE_AV_CONFIG_H", "/D_USE_MATH_DEFINES", "/D_CRT_SECURE_NO_WARNINGS",
              "/D_CRT_NONSTDC_NO_DEPRECATE", "/diagnostics:classic", "/errorReport:none"]


def build_wma(env, cl, src=None, out=None, quiet=False):
    """Compile b3wma.dll (+ import library) from the FFmpeg sources in `src` (default: the extracted pin) into
    `out` (default build/port/deps/b3wma/). Skipped when the stamp (archive hash + glue + file list + flags) is
    unchanged. Returns True on success."""
    src = src or os.path.join(DEPS, "ffmpeg")
    out = out or os.path.join(DEPS, "b3wma")
    version = open(os.path.join(src, "VERSION")).read().strip() if os.path.exists(os.path.join(src, "VERSION")) \
        else "?"
    h = hashlib.sha256()
    h.update(("\n".join(WMA_SOURCES + WMA_CFLAGS) + version).encode())
    for root, _dirs, files in os.walk(WMA_GLUE):
        for name in sorted(files):
            with open(os.path.join(root, name), "rb") as f:
                h.update(name.encode() + f.read())
    stamp = os.path.join(out, ".b3wma")
    dll = os.path.join(out, "b3wma.dll")
    if os.path.exists(stamp) and os.path.exists(dll) and open(stamp).read().strip() == h.hexdigest():
        return True
    obj = os.path.join(out, "obj")
    os.makedirs(obj, exist_ok=True)
    flags = WMA_CFLAGS + [f"/I{WMA_GLUE}", f"/I{src}", f'/DB3WMA_FFMPEG_VERSION="{version}"']
    files = [os.path.join(WMA_GLUE, "b3wma.c")] + [os.path.join(src, s) for s in WMA_SOURCES]
    objs = []
    ok = True
    env = dict(env)    # the system headers only: not the port's Xbox shims or the game's include/
    env["INCLUDE"] = ";".join(p for p in env.get("INCLUDE", "").split(";")
                              if p and not os.path.normcase(p).startswith(os.path.normcase(ROOT)))
    for f in files:
        rel = os.path.relpath(f, src) if f.startswith(src) else os.path.basename(f)
        o = os.path.join(obj, rel.replace("\\", "_").replace("/", "_")[:-2] + ".obj")
        r = subprocess.run([cl, *flags, f, f"/Fo{o}"], env=env, capture_output=True, text=True, timeout=300,
                           cwd=obj)
        if r.returncode != 0:
            ok = False
            print(f"b3wma: {rel}: compile failed")
            print("\n".join(l for l in (r.stdout + r.stderr).splitlines() if "error" in l)[:3000])
        objs.append(o)
    if not ok:
        return False
    linker = os.path.join(os.path.dirname(cl), "link.exe")
    env = dict(env)
    if "LIB" not in env:   # tools/portbuild.py find_vs() sets INCLUDE / PATH only
        msvc = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(cl))))
        kits = r"C:\Program Files (x86)\Windows Kits\10"
        kver = sorted(os.listdir(os.path.join(kits, "Lib")))[-1]
        env["LIB"] = ";".join([os.path.join(msvc, "lib", "x86"), os.path.join(kits, "Lib", kver, "ucrt", "x86"),
                               os.path.join(kits, "Lib", kver, "um", "x86")])
    r = subprocess.run([linker, "/nologo", "/DLL", "/MACHINE:X86", "/OPT:REF", "/OPT:ICF", f"/OUT:{dll}",
                        f"/IMPLIB:{os.path.join(out, 'b3wma.lib')}", *objs], env=env, capture_output=True,
                       text=True, timeout=300)
    if r.returncode != 0:
        print("b3wma: link failed\n" + (r.stdout + r.stderr)[-4000:])
        return False
    with open(stamp, "w") as f:
        f.write(h.hexdigest() + "\n")
    if not quiet:
        print(f"portdeps: b3wma.dll (FFmpeg {version} wmav2) built")
    return True


# b3xmv.dll: the XMV movie decoder (port/platform/xmv.cpp): FFmpeg's WMV2 video decoder (wmv2dec + msmpeg4 / h263 /
# mpegvideo / intrax8 and the libavcodec core it runs on), compiled the same way as b3wma.dll from the pinned release
# with the hand-written configuration in port/audio/ffmpeg/video/ (config_components.h, the codec / bsf lists)
# over port/audio/ffmpeg/ (config.h), plus the glue port/audio/ffmpeg/b3xmv.c (the XMV container and the API in
# b3xmv.h). LGPL 2.1+: its own DLL.
XMV_GLUE = os.path.join(WMA_GLUE, "video")
XMV_SOURCES = [f"libavcodec/{n}.c" for n in (
    # the decoder
    "wmv2dec", "wmv2data", "wmv2dsp", "msmpeg4dec", "msmpeg4", "msmpeg4data", "msmpeg4_vc1_data", "intrax8",
    "intrax8dsp", "h263dec", "h263", "ituh263dec", "h263data", "h263dsp", "mpeg4video", "mpeg4videodec",
    "mpegvideo", "rl", "mpegvideo_motion", "mpegvideo_unquantize", "mpegvideodata", "mpegpicture", "to_upper4",
    "mpegvideo_dec", "mpegutils", "error_resilience", "mpeg_er", "me_cmp", "blockdsp", "hpeldsp", "idctdsp",
    "simple_idct", "jrevdct", "videodsp", "qpeldsp", "h264chroma", "xvididct", "mpeg4audio_sample_rates",
    # the libavcodec core
    "allcodecs", "avcodec", "decode", "options", "codec_desc", "codec_par", "utils", "packet", "get_buffer",
    "bsf", "bitstream_filters", "bsf/null", "threadprogress", "vlc", "bitstream", "mathtables", "profiles",
    "version", "imgconvert", "encode", "exif", "tiff_common")] + [f"libavutil/{n}.c" for n in (
    "buffer", "frame", "mem", "log", "log2_tab", "imgutils", "pixdesc", "samplefmt", "channel_layout", "dict",
    "opt", "eval", "parseutils", "avstring", "bprint", "error", "rational", "mathematics", "time", "hwcontext",
    "refstruct", "intmath", "reverse", "fifo", "container_fifo", "side_data", "stereo3d", "display", "random_seed",
    "crc", "sha", "md5", "timecode", "spherical", "mastering_display_metadata", "film_grain_params",
    "ambient_viewing_environment", "video_enc_params", "hdr_dynamic_metadata", "hdr_dynamic_vivid_metadata",
    "dovi_meta", "downmix_info", "replaygain", "motion_vector", "encryption_info", "iamf", "detection_bbox",
    "lfg", "imgutils", "cpu", "utils", "avsscanf", "timestamp", "tdrdi", "timecode_internal")]
XMV_SOURCES = list(dict.fromkeys(XMV_SOURCES))   # once each


def build_xmv(env, cl, src=None, out=None, quiet=False, jobs=8):
    """Compile b3xmv.dll (+ import library) like build_wma. Returns True on success."""
    import concurrent.futures
    src = src or os.path.join(DEPS, "ffmpeg")
    out = out or os.path.join(DEPS, "b3xmv")
    version = open(os.path.join(src, "VERSION")).read().strip() if os.path.exists(os.path.join(src, "VERSION")) \
        else "?"
    sources = [s for s in XMV_SOURCES if os.path.exists(os.path.join(src, s))]
    h = hashlib.sha256()
    h.update(("\n".join(sources + WMA_CFLAGS) + version).encode())
    for root, _dirs, files in sorted(os.walk(WMA_GLUE)):
        for name in sorted(files):
            with open(os.path.join(root, name), "rb") as f:
                h.update(name.encode() + f.read())
    stamp = os.path.join(out, ".b3xmv")
    dll = os.path.join(out, "b3xmv.dll")
    if os.path.exists(stamp) and os.path.exists(dll) and open(stamp).read().strip() == h.hexdigest():
        return True
    obj = os.path.join(out, "obj")
    os.makedirs(obj, exist_ok=True)
    flags = WMA_CFLAGS + [f"/I{XMV_GLUE}", f"/I{WMA_GLUE}", f"/I{src}", f'/DB3XMV_FFMPEG_VERSION="{version}"']
    flags_sub = flags + [f"/I{os.path.join(src, 'libavcodec')}"]   # libavcodec/bsf/*.c include "bsf_internal.h"
    files = [os.path.join(WMA_GLUE, "b3xmv.c")] + [os.path.join(src, s) for s in sources]
    env = dict(env)
    env["INCLUDE"] = ";".join(p for p in env.get("INCLUDE", "").split(";")
                              if p and not os.path.normcase(p).startswith(os.path.normcase(ROOT)))

    def one(f):
        rel = os.path.relpath(f, src) if f.startswith(src) else os.path.basename(f)
        o = os.path.join(obj, rel.replace("\\", "_").replace("/", "_")[:-2] + ".obj")
        if os.path.exists(o) and os.path.getmtime(o) > os.path.getmtime(f) and os.path.getmtime(o) > max(
                os.path.getmtime(os.path.join(d, n)) for d, _s, ns in os.walk(WMA_GLUE) for n in ns):
            return o, None
        fl = flags_sub if rel.replace("\\", "/").count("/") > 1 else flags
        r = subprocess.run([cl, *fl, f, f"/Fo{o}"], env=env, capture_output=True, text=True, timeout=300,
                           cwd=obj)
        if r.returncode != 0:
            return o, f"b3xmv: {rel}: compile failed\n" + "\n".join(
                l for l in (r.stdout + r.stderr).splitlines() if "error" in l)[:3000]
        return o, None

    objs, ok = [], True
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for o, err in ex.map(one, files):
            objs.append(o)
            if err:
                ok = False
                print(err)
    if not ok:
        return False
    linker = os.path.join(os.path.dirname(cl), "link.exe")
    if "LIB" not in env:
        msvc = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(cl))))
        kits = r"C:\Program Files (x86)\Windows Kits\10"
        kver = sorted(os.listdir(os.path.join(kits, "Lib")))[-1]
        env["LIB"] = ";".join([os.path.join(msvc, "lib", "x86"), os.path.join(kits, "Lib", kver, "ucrt", "x86"),
                               os.path.join(kits, "Lib", kver, "um", "x86")])
    r = subprocess.run([linker, "/nologo", "/DLL", "/MACHINE:X86", "/OPT:REF", "/OPT:ICF", f"/OUT:{dll}",
                        f"/IMPLIB:{os.path.join(out, 'b3xmv.lib')}", *objs, "advapi32.lib", "bcrypt.lib"], env=env,
                       capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        print("b3xmv: link failed\n" + (r.stdout + r.stderr)[-6000:])
        return False
    with open(stamp, "w") as f:
        f.write(h.hexdigest() + "\n")
    if not quiet:
        print(f"portdeps: b3xmv.dll (FFmpeg {version} wmv2) built")
    return True


# juice.dll (on6): libjuice, ICE / STUN / TURN for online play across NATs (port/online/nat.cpp;
# docs/research/pc-port-online.md "NAT traversal (on6)"). Its own sources, compiled with the port's x86 cl into a
# DLL (MPL 2.0: the files stay as published; a DLL keeps them replaceable), no Nettle (its built-in SHA / HMAC).
# port/lobbyserver/build.py compiles the same file list into deburn3-lobby for its STUN / TURN side.
JUICE_SOURCES = [f"src/{n}.c" for n in (
    "addr", "agent", "crc32", "const_time", "conn", "conn_poll", "conn_thread", "conn_mux", "base64", "hash", "hmac",
    "ice", "juice", "log", "random", "server", "stun", "timestamp", "tcp", "turn", "udp")]
JUICE_DEFINES = ["WIN32_LEAN_AND_MEAN", "NOMINMAX", "_CRT_SECURE_NO_WARNINGS", "USE_NETTLE=0", "RELEASE=1"]


def build_juice(env, cl, src=None, out=None, quiet=False):
    """Compile juice.dll (+ import library) from the libjuice sources in `src` (default: the extracted pin) into
    `out` (default build/port/deps/juice/). Skipped when the stamp is unchanged. Returns True on success."""
    src = src or os.path.join(DEPS, "libjuice")
    out = out or os.path.join(DEPS, "juice")
    flags = ["/nologo", "/c", "/TC", "/O2", "/W0", "/MT", "/GS-", "/diagnostics:classic", "/errorReport:none",
             "/DJUICE_EXPORTS", *[f"/D{d}" for d in JUICE_DEFINES],
             f"/I{os.path.join(src, 'include', 'juice')}", f"/I{os.path.join(src, 'include')}"]
    h = hashlib.sha256()
    h.update(("\n".join(JUICE_SOURCES + flags)).encode())
    stamp_src = os.path.join(src, ".portdeps")
    if os.path.exists(stamp_src):
        h.update(open(stamp_src, "rb").read())
    stamp = os.path.join(out, ".juice")
    dll = os.path.join(out, "juice.dll")
    if os.path.exists(stamp) and os.path.exists(dll) and open(stamp).read().strip() == h.hexdigest():
        return True
    obj = os.path.join(out, "obj")
    os.makedirs(obj, exist_ok=True)
    env = dict(env)    # the system headers only
    env["INCLUDE"] = ";".join(p for p in env.get("INCLUDE", "").split(";")
                              if p and not os.path.normcase(p).startswith(os.path.normcase(ROOT)))
    objs, ok = [], True
    for s in JUICE_SOURCES:
        o = os.path.join(obj, os.path.basename(s)[:-2] + ".obj")
        r = subprocess.run([cl, *flags, os.path.join(src, s), f"/Fo{o}"], env=env, capture_output=True, text=True,
                           timeout=300, cwd=obj)
        if r.returncode != 0:
            ok = False
            print(f"juice: {s}: compile failed")
            print("\n".join(l for l in (r.stdout + r.stderr).splitlines() if "error" in l)[:3000])
        objs.append(o)
    if not ok:
        return False
    linker = os.path.join(os.path.dirname(cl), "link.exe")
    if "LIB" not in env:
        msvc = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(cl))))
        kits = r"C:\Program Files (x86)\Windows Kits\10"
        kver = sorted(os.listdir(os.path.join(kits, "Lib")))[-1]
        env["LIB"] = ";".join([os.path.join(msvc, "lib", "x86"), os.path.join(kits, "Lib", kver, "ucrt", "x86"),
                               os.path.join(kits, "Lib", kver, "um", "x86")])
    r = subprocess.run([linker, "/nologo", "/DLL", "/MACHINE:X86", "/OPT:REF", "/OPT:ICF", f"/OUT:{dll}",
                        f"/IMPLIB:{os.path.join(out, 'juice.lib')}", *objs, "ws2_32.lib", "bcrypt.lib"], env=env,
                       capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        print("juice: link failed\n" + (r.stdout + r.stderr)[-4000:])
        return False
    shutil.copy2(os.path.join(src, "LICENSE"), os.path.join(out, "LICENSE.libjuice.txt"))
    with open(stamp, "w") as f:
        f.write(h.hexdigest() + "\n")
    if not quiet:
        print("portdeps: juice.dll (libjuice %s) built" % PINS["libjuice"][0])
    return True


def paths():
    """Include dirs, libraries and run-time files (copied next to the exe) of the dependencies."""
    return {
        "include": [os.path.join(DEPS, "vulkan-headers", "include"), os.path.join(DEPS, "volk"),
                    os.path.join(DEPS, "sdl3", "include"), os.path.join(DEPS, "dxc", "inc"),
                    os.path.join(DEPS, "libjuice", "include")],
        "libs": [os.path.join(DEPS, "sdl3", "lib", "x86", "SDL3.lib"), os.path.join(DEPS, "b3wma", "b3wma.lib"),
                 os.path.join(DEPS, "b3xmv", "b3xmv.lib"), os.path.join(DEPS, "juice", "juice.lib")],
        "volk_c": os.path.join(DEPS, "volk", "volk.c"),
        "runtime": [os.path.join(DEPS, "sdl3", "lib", "x86", "SDL3.dll"), os.path.join(DEPS, "b3wma", "b3wma.dll"),
                    os.path.join(DEPS, "b3xmv", "b3xmv.dll"), os.path.join(DEPS, "juice", "juice.dll"),
                    # libjuice's MPL 2.0 text beside its DLL (pc-port.md "libjuice (on6, MPL 2.0)")
                    os.path.join(DEPS, "juice", "LICENSE.libjuice.txt")],
        "dxc": [os.path.join(DEPS, "dxc", "bin", "x64", n) for n in ("dxc.exe", "dxcompiler.dll", "dxil.dll")],
        # the 32-bit compiler the port loads in process (port/gfx/shadercache.cpp), copied to dxc32/ next to the exe
        "dxc32": [os.path.join(DEPS, "dxc", "bin", "x86", "dxcompiler.dll")],
    }


def main():
    update = "--update" in sys.argv
    check = "--check" in sys.argv
    ok = ensure(update=update, check_only=check)
    print("portdeps: all ready" if ok else "portdeps: NOT ready")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

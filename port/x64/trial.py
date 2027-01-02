"""64-bit trial of the PC port: builds port/x64/trial.cc with real source files of the game as 32-bit and as 64-bit code, runs
them on files of the disc, and compares what they write (port/x64/trial.cc says what that is).

usage: python port/x64/trial.py [-O0|-O1|-O2]        exit code 0 = no difference

  32      the game's source as it is (no-asm configuration), 32-bit code: the reference
  64low   converted (port/x64/convert.py, ir32.py), all memory in the low 4 GB, as Windows and Linux allow
  64high  the same with everything above 4 GB, as macOS demands

All by the same clang. The units refer to much of the game that is not linked: functions become traps that print their name,
variables become zeroed memory. Input: build/port64/data/ (tools/xdvdfs.py extract). Output: build/port64/trial/.
"""
import concurrent.futures
import glob
import os
import re
import subprocess
import sys

import convert
import ir32
import symbols

UNITS = ["world/eventdata.cpp", "camera/trackdata.cpp", "camera/cartables.cpp", "app/splitscreenstage.cpp",
         "hud/takedowns.cpp", "cg1/string/wstring.cpp", "cg1/string/unicode.cpp",
         "game/memorymanager.cpp", "hud/hudcomponent.cpp"]
HOST = ["trial_host.cc", "runtime.cc"]
DIR = os.path.join(convert.OUT, "trial")
DATA = os.path.join(convert.OUT, "data")
OPT = next((a for a in sys.argv[1:] if a.startswith("-O")), "-O1")
X86 = "--target=i686-pc-windows-msvc"
# name: target, base of the game's 4 GB, where the exe is linked
BUILDS = {"32": (X86, 0, 0x10000), "64low": (convert.TARGET, 0, 0x10000),"64high": (convert.TARGET, 1 << 32, 0x140000000)}
BLOCK = 0x200000            # for a variable that is not linked: larger than the largest object of the game


def run(cmd):
    r = subprocess.run(cmd, env=convert.setup()[0], capture_output=True, timeout=120)
    return r.returncode, (r.stdout + r.stderr).decode("latin-1")


def compile_unit(rel):
    """the objects of one unit for all builds: [(build, unit, exit code, messages, object)]"""
    src = os.path.join(convert.HERE, rel) if rel == "trial.cc" else None
    name = rel.replace("/", "__")
    flags = ["-fno-strict-aliasing", "-ffp-contract=off"]
    out = []
    path = os.path.join(DIR, "32", name)
    text, _ = convert.preprocess(rel, src, X86)
    with open(path, "w", encoding="latin-1", newline="\n") as f:
        f.write(text)
    at = symbols.address_list()
    code, text = run(convert.compile_cmd(path, rel, OPT, "-Xclang", "-disable-llvm-passes", "-S", "-emit-llvm", *flags, "-msse2", "-o", path + ".ll", target=X86))
    if code:
        return [("32", rel, code, text, "")]
    with open(path + ".ll", encoding="utf-8", errors="surrogateescape") as f:
        ll, placed = ir32.place(f.read(), 0, at)
    with open(path + ".32.ll", "w", encoding="utf-8", errors="surrogateescape", newline="\n") as f:
        f.write(ll)
    print(f"  {rel}: {placed} variables at their Xbox addresses")
    out.append(("32", rel, *run([convert.setup()[1], X86, "-Wno-everything", OPT, "-msse2", "-c", path + ".32.ll", "-o", path + ".obj"]), path + ".obj"))
    path =os.path.join(DIR, "64low", name)
    convert.convert_file(rel, src, path)
    code, text = run(convert.compile_cmd(path, rel, OPT, "-Xclang", "-disable-llvm-passes", "-S", "-emit-llvm", *flags, "-o", path + ".ll"))
    if code:
        return out + [("64low", rel, code, text, "")]
    with open(path + ".ll", encoding="utf-8", errors="surrogateescape") as f:
        ll = f.read()
    for b in ("64low", "64high"):
        path = os.path.join(DIR, b, name)
        new, _ = ir32.convert(ll, BUILDS[b][1], at)
        with open(path + ".32.ll", "w", encoding="utf-8", errors="surrogateescape", newline="\n") as f:
            f.write(new)
        out.append((b, rel, *run([convert.setup()[1], BUILDS[b][0], "-Wno-everything", OPT, "-c", path + ".32.ll", "-o", path + ".obj"]), path + ".obj"))
    return out


def compile_host(job):
    b, rel = job
    obj = os.path.join(DIR, b, rel + ".obj")
    cmd = [convert.setup()[1], BUILDS[b][0], "-D_CRT_SECURE_NO_WARNINGS", "-Wno-everything", "-O1", "-c", f"-DB3_BASE={BUILDS[b][1]}ull",
           os.path.join(convert.HERE, rel), "-o", obj]
    return [(b, rel, *run(cmd), obj)]


def link(b, objs):
    env, clang = convert.setup()
    target, _, place = BUILDS[b]
    d = os.path.join(DIR, b)
    exe = os.path.join(d, "trial.exe")
    machine = "x86" if b == "32" else "x64"
    libs = []                       # find_vs() sets the include path only; the libraries stand beside the headers
    for p in env["INCLUDE"].split(";"):
        m = re.match(r"(.*)[\\/]Include[\\/]([\d.]+)[\\/](ucrt|um)$", p, re.I)
        if m:
            libs.append(os.path.join(m.group(1), "Lib", m.group(2), m.group(3), machine))
        elif re.search(r"MSVC[\\/][\d.]+[\\/]include$", p, re.I):
            libs.append(os.path.join(os.path.dirname(p), "lib", machine))
    base = [os.path.join(convert.toolchain.BIN, "lld-link.exe"), "/nologo", "/subsystem:console", "/machine:" + machine,
            "/out:" + exe, "/demangle:no", "/errorlimit:0", "/fixed", "/dynamicbase:no", f"/base:{place:#x}", "/highentropyva:no", *(["/safeseh:no"] if b == "32" else []),
            "/largeaddressaware" + ("" if b == "64high" else ":no"), "/map:" + exe + ".map", *["/libpath:" + x for x in libs],
            "libcmt.lib", "kernel32.lib", "oldnames.lib", *objs]
    code, text = run(base)
    missing = sorted(set(re.findall(r"undefined symbol: (\S+)", text)))
    if missing:
        call = "_TrialMissing" if b == "32" else "TrialMissing"
        code_, data_, names = [], [], []
        for i, s in enumerate(missing):
            if re.search(r"@@[0-3]", s) and s.startswith("?"):
                data_.append(f'  .globl "{s}"\n  .p2align 6\n"{s}":\n  .zero {BLOCK}\n')
                continue
            names.append(f'n{i}: .asciz "{s}"\n')
            arg = f"  pushl $n{i}\n" if b == "32" else f"  leaq n{i}(%rip), %rcx\n  andq $-16, %rsp\n  subq $32, %rsp\n"
            code_.append(f'  .globl "{s}"\n"{s}":\n{arg}  call {call}\n')
        asm, stub = os.path.join(d, "missing.s"), os.path.join(d, "missing.c")
        with open(asm, "w", encoding="latin-1") as f:
            f.write(".text\n" + "".join(code_) + ".data\n" + "".join(names) + '.section .zero,"bw"\n' + "".join(data_))     # lld orders sections by name: this one behind .xbox
        with open(stub, "w", encoding="latin-1") as f:
            f.write('#include <stdio.h>\n#include <stdlib.h>\n'
                    'void TrialMissing(const char *n) { printf("called %s, which is not linked\\n", n); fflush(stdout); _exit(3); }\n')
        for src in (asm, stub):
            code, text = run([clang, target, "-c", src, "-o", src + ".obj"])
            if code:
                return exe, text, missing
            base.append(src + ".obj")
        code, text = run(base)
    return exe, text if code else "", missing


def side(b, results):
    bad = [(r[1], r[3]) for r in results if r[0] == b and r[2]]
    if bad:
        return "\n".join(f"{b} {rel}: {text[:1200]}" for rel, text in bad)
    exe, text, missing = link(b, [r[4] for r in results if r[0] == b])
    if text:
        return b + " link: " + text[:1500]
    log = os.path.join(DIR, b + ".txt")
    tracks = [t.replace("\\", "/") for t in sorted(glob.glob(os.path.join(DATA, "*.bgd")))]
    convert.setup()[0]["B3_XBE"] = os.path.join(convert.portbuild.repo_paths.INPUT_ROOT, "orig", "default.xbe")
    code, text = run([exe, log, os.path.join(DATA, "globalus.bin"), *tracks])
    print(f"{b}: exit {code:#x}, {len(missing)} names not linked; {text.strip()[:300]}")
    return f"{b}: exit code {code:#x}" if code else ""


def main():
    convert.setup()
    convert.portnoasm.write_headers()
    for b in BUILDS:
        os.makedirs(os.path.join(DIR, b), exist_ok=True)
        if os.path.exists(os.path.join(DIR, b + ".txt")):
            os.remove(os.path.join(DIR, b + ".txt"))
    with concurrent.futures.ProcessPoolExecutor(10) as ex:
        host = ex.map(compile_host, [(b, r) for b in BUILDS for r in HOST])
        results = [r for rs in [*ex.map(compile_unit, [*UNITS, "trial.cc"]), *host] for r in rs]
    with concurrent.futures.ThreadPoolExecutor(3) as ex:
        problems = [p for p in ex.map(lambda b: side(b, results), BUILDS) if p]
    if problems:
        print("\n".join(problems))
        sys.exit(1)
    logs = {b: open(os.path.join(DIR, b + ".txt"), encoding="latin-1").read().splitlines() for b in BUILDS}
    bad = 0
    for b in ("64low", "64high"):
        diff = [(x, y) for x, y in zip(logs["32"], logs[b]) if x != y]
        n = len(diff) + abs(len(logs["32"]) - len(logs[b]))
        bad += n
        print(f"{OPT} {b} against 32: {len(logs['32'])} lines, {n} differ")
        for x, y in diff[:5]:
            print("  32:", x[:260], "\n  64:", y[:260])
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()

"""PC-port build census: compile every src/ TU for Win32 x86 with a modern MSVC against port/include shims.

usage: python tools/portbuild.py [--jobs 8] [--cl clang|msvc] [--link] [filter-substr ..]
       --link: link every object into build/port/b3port.exe and tally the unresolved symbols by owner
       (game = a function not decompiled yet, xbox-api / renderware / ea-online = port layers to write)
       -> build/reports/portlink.tsv

- Compiler: Visual Studio 2022's x86 cl.exe (default) or clang-cl -m32, found through vswhere. Never the XDK's.
- Include order: port/include (Xbox shim headers: xtl.h, xgraphics.h, xgmath.h, d3dx8math.h, xmv.h, winsockx.h),
  include/, then the Windows SDK. sdk/ is never on the path: the port must build without the XDK.
- The port is a separate code path (user rule, 2026-11-23): src/ and include/ are compiled exactly as they are, with
  no port define to switch on. Port code lives under port/. A matched TU that cannot build for the PC unchanged gets
  a whole-file replacement at port/src/<same path>, which this tool compiles instead (status column says so).
- Objects go to build/port/obj/ (never src/); compile only, no link yet.

Writes build/reports/portbuild.tsv (tu, status, errors, first error) and portbuild_idents.tsv (undeclared /
unknown identifiers and missing headers by how many TUs hit them: the shim to-do list) and prints totals.
"""
import collections
import concurrent.futures
import csv
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OBJ = os.path.join(ROOT, "build", "port", "obj")
OUT = os.path.join(ROOT, "build", "reports")

FLAGS = ["/nologo", "/c", "/TP", "/std:c++14", "/permissive", "/Zc:forScope-", "/Zc:wchar_t-", "/W0", "/O1", "/arch:SSE2",
         "/EHs-c-", "/bigobj", "/diagnostics:classic", "/errorReport:none",
         "/DWIN32_LEAN_AND_MEAN", "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS",
         "/D_CRT_NONSTDC_NO_DEPRECATE"]

ERR_RE = re.compile(r"^(.*?)\((\d+)\)\s*:\s*(?:fatal )?error (C\d+):\s*(.*)$")
IDENT_RES = [
    (re.compile(r"'([^']+)': undeclared identifier"), "undeclared"),
    (re.compile(r"'([^']+)': identifier not found"), "undeclared"),
    (re.compile(r"'([^']+)': is not a member of"), "not-member"),
    (re.compile(r"Cannot open include file: '([^']+)'"), "header"),
    (re.compile(r"syntax error: identifier '([^']+)'"), "type"),
    (re.compile(r"'([^']+)': unknown override specifier"), "type"),
    (re.compile(r"missing type specifier"), "type?"),
]


def find_vs():
    vswhere = r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
    path = subprocess.run([vswhere, "-latest", "-property", "installationPath"], capture_output=True,
                          text=True).stdout.strip()
    msvc = sorted(glob.glob(os.path.join(path, "VC", "Tools", "MSVC", "*")))[-1]
    kits = r"C:\Program Files (x86)\Windows Kits\10"
    kver = sorted(os.listdir(os.path.join(kits, "Include")))[-1]
    env = dict(os.environ)
    env["INCLUDE"] = ";".join([os.path.join(ROOT, "port", "include"), os.path.join(ROOT, "include"),
                               os.path.join(msvc, "include")] +
                              [os.path.join(kits, "Include", kver, d) for d in ("ucrt", "um", "shared")])
    env["PATH"] = ";".join([os.path.join(msvc, "bin", "Hostx64", "x86"), os.path.join(msvc, "bin", "Hostx64", "x64"),
                            env.get("PATH", "")])
    cl = os.path.join(msvc, "bin", "Hostx64", "x86", "cl.exe")
    clang = os.path.join(path, "VC", "Tools", "Llvm", "bin", "clang-cl.exe")
    return env, cl, clang


def tus(filters):
    out = []
    for p in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(p, os.path.join(ROOT, "src")).replace("\\", "/")
        if os.path.basename(p).startswith("_variant_"):
            continue
        if filters and not any(f in rel for f in filters):
            continue
        out.append(rel)
    return out


EXTERN_INLINE_RE = re.compile(r"\bextern(\s+)inline\b")
XSRC = os.path.join(ROOT, "build", "port", "xsrc")


def transformed(src, rel):
    """Mechanical source transforms for constructs VC 7.1 accepted and VS 2022 does not. Applied to a copy under
    build/port/xsrc/ (src/ is never edited); `#line` keeps diagnostics on the original file. Returns the path to
    compile and extra flags.
    - `extern inline` (esc514's game-COMDAT idiom) -> a plain definition: VS 2022's front end ICEs (C1001) on it for
      member definitions, and plain `inline` would not emit the out-of-line copy other TUs call (VC 7.1's
      `extern inline` does). Only src/ .cpp files use it (one definition each), so plain is equivalent."""
    with open(src, encoding="utf-8", errors="replace") as f:
        text = f.read()
    new = EXTERN_INLINE_RE.sub(r"/*extern inline*/", text)
    if new == text:
        return src, []
    out = os.path.join(XSRC, rel)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8") as f:
        f.write('#line 1 "%s"\n' % src.replace("\\", "/"))
        f.write(new)
    return out, [f"/I{os.path.dirname(src)}"]


def compile_one(rel, env, compiler):
    src = os.path.join(ROOT, "port", "src", rel)
    override = os.path.exists(src)
    if not override:
        src = os.path.join(ROOT, "src", rel)
    src, extra = transformed(src, rel)
    obj = os.path.join(OBJ, rel[:-4].replace("/", "__") + ".obj")
    cmd = [compiler, *FLAGS, *extra, src, f"/Fo{obj}"]
    if compiler.endswith("clang-cl.exe"):
        cmd[1:1] = ["-m32", "-fms-compatibility", "-fms-extensions", "-Wno-everything", "-ferror-limit=200"]
    try:
        r = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=300, cwd=OBJ)
        text = r.stdout + r.stderr
        rc = r.returncode
    except subprocess.TimeoutExpired:
        return rel, "timeout", []
    errs = [m.groups() for m in (ERR_RE.match(l.strip()) for l in text.splitlines()) if m]
    st = "ok" if rc == 0 else "fail"
    return rel, st + ("(port/src)" if override else ""), errs


def main():
    args = sys.argv[1:]
    jobs = 8
    compiler_kind = "msvc"
    do_link = False
    filters = []
    i = 0
    while i < len(args):
        if args[i] == "--jobs":
            jobs = int(args[i + 1]); i += 2
        elif args[i] == "--cl":
            compiler_kind = args[i + 1]; i += 2
        elif args[i] == "--link":
            do_link = True; i += 1
        else:
            filters.append(args[i]); i += 1
    env, cl, clang = find_vs()
    compiler = clang if compiler_kind == "clang" else cl
    os.makedirs(OBJ, exist_ok=True)
    os.makedirs(OUT, exist_ok=True)
    units = tus(filters)
    results = []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for res in ex.map(lambda u: compile_one(u, env, compiler), units):
            results.append(res)

    idents = collections.defaultdict(lambda: [set(), 0])  # (kind, name) -> tus, hits
    codes = collections.Counter()
    with open(os.path.join(OUT, "portbuild.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["tu", "status", "errors", "first_error"])
        for rel, st, errs in results:
            first = ""
            if errs:
                fpath, line, code, msg = errs[0]
                first = f"{os.path.basename(fpath)}:{line} {code} {msg}"[:300]
            w.writerow([rel, st, len(errs), first])
            for fpath, line, code, msg in errs:
                codes[code] += 1
                for rx, kind in IDENT_RES:
                    m = rx.search(msg)
                    if m:
                        key = (kind, m.group(1) if m.groups() else msg[:60])
                        idents[key][0].add(rel)
                        idents[key][1] += 1
                        break
    with open(os.path.join(OUT, "portbuild_idents.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["kind", "name", "tus", "hits", "example_tu"])
        for (kind, name), (ts, hits) in sorted(idents.items(), key=lambda kv: (-len(kv[1][0]), -kv[1][1])):
            w.writerow([kind, name, len(ts), hits, sorted(ts)[0]])

    ok = sum(1 for _, st, _ in results if st.startswith("ok"))
    print(f"port build ({compiler_kind}): {ok} of {len(results)} TUs compile; "
          f"{sum(len(e) for _, _, e in results)} errors")
    by_dir = collections.defaultdict(lambda: [0, 0])
    for rel, st, _ in results:
        d = rel.split("/")[0]
        by_dir[d][1] += 1
        by_dir[d][0] += st.startswith("ok")
    print("  " + "  ".join(f"{d} {a}/{b}" for d, (a, b) in sorted(by_dir.items())))
    print("top error codes:", ", ".join(f"{c} {n}" for c, n in codes.most_common(8)))
    print("top identifiers (TUs):")
    for (kind, name), (ts, hits) in sorted(idents.items(), key=lambda kv: -len(kv[1][0]))[:25]:
        print(f"  {len(ts):4d} {kind:10s} {name}")
    if do_link:
        link(env, results)


LNK_RE = re.compile(r'error (LNK\d+): (?:unresolved external symbol|(.*?) already defined in) (?:"(.*?)" \((\S+)\)|(\S+))')


def classify(name, game_names):
    """Owner of an unresolved symbol: what the port has to provide."""
    bare = re.sub(r"^_+|@\d+$", "", name)
    if re.match(r"(D3D|XG|IDirectSound|DirectSound|Wma|XWma|XMV|XInput|XInit|XGet|XFind|XCreate|XCalc|XOpen|XLaunch|"
                r"XPhysical|XNet|XMem|XDEVICE|XAuto|XSet|XMount|XLoad|XFree|XQuery|XDash|XApp|XOnline|XVoice|XHV|"
                r"WSA|XSocket|IXACT|XACT|Xbox|Mm|Ke|Nt|Hal|Ex|Io|Rtl|Ob|Ps)", bare):
        return "xbox-api"
    if re.match(r"(Rw|Rp|Rt|_rw|RwXb|RwSound|RwStream|RwDsp|RwVoice|RwAudio)", bare):
        return "renderware"
    if re.match(r"(Lobby|Buddy|Rank|Voip|NetConn|Tag[A-Z]|Proto|Socket|DirtyMem|XlUser|Session)", bare):
        return "ea-online"
    if bare in game_names:
        return "game"
    return "other"


def link(env, results):
    """Link every object into one executable and tally the unresolved symbols (the port's to-do list)."""
    msvc_bin = os.path.dirname(find_vs()[1])
    linker = os.path.join(msvc_bin, "link.exe")
    kits = r"C:\Program Files (x86)\Windows Kits\10"
    kver = sorted(os.listdir(os.path.join(kits, "Lib")))[-1]
    msvc = os.path.dirname(os.path.dirname(os.path.dirname(msvc_bin)))
    env = dict(env)
    env["LIB"] = ";".join([os.path.join(msvc, "lib", "x86"), os.path.join(kits, "Lib", kver, "ucrt", "x86"),
                           os.path.join(kits, "Lib", kver, "um", "x86")])
    objs = [os.path.join(OBJ, rel[:-4].replace("/", "__") + ".obj") for rel, st, _ in results if st.startswith("ok")]
    rsp = os.path.join(ROOT, "build", "port", "link.rsp")
    with open(rsp, "w") as f:
        f.write("\n".join(f'"{o}"' for o in objs))
    out = os.path.join(ROOT, "build", "port", "b3port.exe")
    r = subprocess.run([linker, "/nologo", "/SUBSYSTEM:CONSOLE", "/MACHINE:X86", "/SAFESEH:NO", f"/OUT:{out}",
                        f"@{rsp}", "ws2_32.lib", "winmm.lib"], env=env, capture_output=True, text=True, timeout=600)
    text = r.stdout + r.stderr
    with open(os.path.join(ROOT, "build", "port", "link.log"), "w") as f:
        f.write(text)
    game_names = set()
    with open(os.path.join(ROOT, "config", "symbols.csv"), newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            game_names.add(row["name"].split("::")[-1])
            game_names.add(row["name"])
    unresolved = collections.Counter()
    pretty = {}
    dupes = collections.Counter()
    for line in text.splitlines():
        m = LNK_RE.search(line)
        if not m:
            continue
        code, _dup, demangled, mangled, plain = m.groups()
        sym = mangled or plain
        if code in ("LNK2019", "LNK2001"):
            unresolved[sym] += 1
            pretty[sym] = demangled or plain
        elif code == "LNK2005":
            dupes[sym] += 1
            pretty[sym] = demangled or plain
    by_owner = collections.defaultdict(list)
    for sym, n in unresolved.items():
        p = pretty[sym]
        # data: MSVC data manglings start ?name@@3 (C++) or are C names without @N; functions carry a signature
        # (a C symbol `_name` without @N can be either: counted as "c")
        if not sym.startswith("?"):
            kind = "func" if re.search(r"@\d+$", sym) or sym.startswith("@") else "c"
        else:
            kind = "data" if re.match(r"\?[^@]+(@[^@]+)*@@3", sym) else "func"
        name = re.sub(r"\(.*$", "", p)
        name = re.sub(r"^.*[ *&](?=[A-Za-z_][\w:]*$)", "", name.strip())
        owner = classify(name.split("::")[-1] if name not in game_names else name, game_names)
        by_owner[f"{owner} {kind}"].append((sym, p, n))
    with open(os.path.join(OUT, "portlink.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["owner", "symbol", "demangled", "references"])
        for owner, rows in sorted(by_owner.items()):
            for sym, p, n in sorted(rows, key=lambda t: -t[2]):
                w.writerow([owner, sym, p, n])
        for sym, n in dupes.most_common():
            w.writerow(["DUPLICATE", sym, pretty[sym], n])
    print(f"link: {len(unresolved)} unresolved symbols, {len(dupes)} duplicate definitions "
          f"(build/reports/portlink.tsv, build/port/link.log)")
    for owner, rows in sorted(by_owner.items(), key=lambda kv: -len(kv[1])):
        print(f"  {owner:11s} {len(rows):5d}  e.g. " + ", ".join(re.sub(r"\(.*", "", p)[-40:] for _, p, _ in rows[:4]))


if __name__ == "__main__":
    sys.exit(main())

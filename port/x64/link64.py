"""Links the 64-bit build (port/x64/build.py calls link(); port/x64/README.md).

usage: python port/x64/link64.py        links again what build.py compiled last

What the linker alone cannot do goes into one generated assembler file, build/port64/gen/link64.s:
- names: the same function has another decorated name in a converted unit (4-byte pointers), in an ordinary one (8 bytes) and in the
  32-bit build's lists. norm() brings all three to one spelling; `/alternatename` joins them. The `/alternatename` pragmas in src/ are
  read from the converted texts, as they carry 32-bit names;
- the code table: the port's function for every code address in the game's data (the 32-bit build's portcode.asm). __fastcall functions
  with an unused EDX parameter and methods that return a class get a thunk, as the callers pass `this` and the arguments only;
- a trap for every name that nothing provides.
"""
import collections
import concurrent.futures
import glob
import os
import re
import shutil
import subprocess
import sys

import build
import convert
import deps64
import ir32
import symbols

OUT = convert.OUT
GEN = os.path.join(OUT, "gen")
EXE = os.path.join(OUT, "deburn3_x64.exe")
BLOCK = 0x10000
RDATA, ZERO = ('\t.section .rodata,"a"', "\t.bss") if convert.LINUX else ('\t.section .rdata,"dr"', '\t.section .xzero,"bw"')
# the code is larger than the room below the Xbox data range. The linker puts .text, .bss and .data first and orders other sections by
# name: with these names, written into the object files, code and data come behind `.xbox`
RENAMED = {b".text": b".xtext", b".bss": b".xzero", b".data": b".xvars"}


def rename_sections(path):
    with open(path, "r+b") as f:
        head = f.read(56)
        big = head[:4] == b"\0\0\xff\xff"                           # /bigobj
        count = int.from_bytes(head[44:48] if big else head[2:4], "little")
        at = 56 if big else 20 + int.from_bytes(head[16:18], "little")
        f.seek(at)
        table = bytearray(f.read(40 * count))
        for i in range(0, len(table), 40):
            new = RENAMED.get(bytes(table[i:i + 8]).rstrip(b"\0"))
            if new:
                table[i:i + 8] = new.ljust(8, b"\0")
        f.seek(at)
        f.write(table)


def norm(name):
    """one spelling for a name of the 32-bit build, of a converted and of an ordinary 64-bit unit"""
    if not name.startswith("?"):
        return name
    if re.match(r"\?(?!\?)[^@]+(?:@[^@]+)*@@[0-3]", name):
        return ir32.key(name)
    s = re.sub(r"([PQRSAB])E([ABCD])", r"\1\2", name.replace("$$QE", "$$Q"))
    s = re.sub(r"(P8.*?@@)E?([ABCD])[AEGI]", r"\1\2A", s)
    s = re.sub(r"P6[AGI]", "P6A", s)
    # a method: access (the converter makes virtual ones ordinary: U -> Q, M -> I, E -> A), cv, calling convention
    s = re.sub(r"@@([A-X])E?([ABCD])[AEGI]", lambda m: "@@" + {"U": "Q", "M": "I", "E": "A"}.get(m.group(1), m.group(1)) + m.group(2) + "A", s)
    s = re.sub(r"@@Y[AGI]", "@@YA", s)
    return s.replace("_K", "I").replace("_J", "H")


def names32(name):
    """norm() of a name as the 32-bit build writes it: every C name has an underscore more there"""
    m = re.match(r"_(_imp_)_(\w+)@\d+$", name)
    if m:
        return m.group(1).join(("_", m.group(2)))
    m = re.match(r"@(\w+)@\d+$", name) or re.match(r"_(\w+?)(?:@\d+)?$", name)
    return m.group(1) if m else norm(name)


def scan(objs):
    nm = os.path.join(os.path.dirname(convert.setup()[1]), "llvm-nm.exe")
    r = subprocess.run([nm, "--format=posix", "--extern-only", *objs], capture_output=True, text=True, errors="replace", timeout=120)
    have, need = {}, set()
    for line in r.stdout.splitlines():
        m = re.match(r"(\S+) ([A-Za-z])(?: |$)", line)
        if m:
            if m.group(2) in "Uw":
                need.add(m.group(1))
            else:
                have[m.group(1)] = m.group(2)
    return have, need


def pragmas(path):
    with open(path, encoding="latin-1") as f:
        return re.findall(r'#pragma b3_alternatename "([^"=]+)=([^"]+)"', f.read())     # (renamed by fixes.py: the linker must not see them)


def libraries(env):
    out = []
    for p in env["INCLUDE"].split(";"):
        m = re.match(r"(.*)[\\/]Include[\\/]([\d.]+)[\\/](ucrt|um)$", p, re.I)
        if m:
            out.append(os.path.join(m.group(1), "Lib", m.group(2), m.group(3), "x64"))
        elif re.search(r"MSVC[\\/][\d.]+[\\/]include$", p, re.I):
            out.append(os.path.join(os.path.dirname(p), "lib", "x64"))
    return out


class Names:
    def __init__(self, objs, aliases):
        self.have, self.need = {}, set()
        with concurrent.futures.ThreadPoolExecutor(8) as ex:
            for h, n in ex.map(scan, [objs[i::8] for i in range(8)]):
                self.have.update(h)
                self.need |= n
        self.by = collections.defaultdict(list)
        for n in self.have:
            self.by[norm(n)].append(n)
        self.addresses = symbols.address_list()
        self.alias = {}
        for a, b in aliases:            # a few names have two targets that do the same: the first counts, as in link.exe
            self.alias.setdefault(names32(a), names32(b))
        self.absolute = {}
        self.unclear = []

    def find(self, key, depth=0):
        """the defined name for a norm() key, or None"""
        c = self.by.get(key)
        if c:
            if len(c) > 1 and len({re.sub(r"E(?=[ABCD])", "", x) for x in c}) > 1:
                self.unclear.append((key, c))
            return sorted(c, key=len)[-1]
        if key in self.addresses:
            s = "xbox_" + re.sub(r"\W", "_", key)
            self.absolute[s] = self.addresses[key]
            return s
        return self.find(self.alias[key], depth + 1) if key in self.alias and depth < 4 else None


def q(s):
    return '"' + s + '"'


def code_table(names):
    """assembler lines of g_portCodeTable, g_portCodeCount and their thunks; the functions that are missing"""
    with open(os.path.join(build.data_dir(), "portcode.asm"), encoding="latin-1") as f:
        rows = [(int(a, 16), s, int(k)) for a, s, k in re.findall(r"^DD 0([0-9A-F]+)h, (\S+), (\d+)", f.read(), re.M)]
    text, table, lost, thunks = ["\t.text"], [], [], set()
    for va, sym, kind in rows:
        f = None if sym.startswith("_pcx_") else names.find(names32(sym))
        if not f:
            f = f"pcx_{va:06X}"
            text += [f"{f}:", f"\tmovl ${va:#x}, %ecx", "\tsubq $40, %rsp", "\tcallq PortCodeTrap"]
            if kind < 3:
                lost.append(sym)
                kind = 3
        else:
            fast = re.search(r"@@YI(?:X|_?[A-Z]|PAX)(.*)@Z$", sym) or re.match(r"@\w+@(\d+)$", sym)
            dummy = fast and (int(fast.group(1)) >= 8 if fast.group(1).isdigit() else not fast.group(1).endswith("@"))
            if dummy and f not in thunks:
                text += [f"{q('edx_' + f)}:", "\tmovq %r8, %r9", "\tmovq %rdx, %r8", "\tmovaps %xmm2, %xmm3", "\tmovaps %xmm1, %xmm2", f"\tjmp {q(f)}"]
            elif re.search(r"@@[A-Z][ABCD]E\?[AB][UVT]", sym) and f not in thunks:
                text += [f"{q('ret_' + f)}:", "\txchgq %rcx, %rdx", f"\tjmp {q(f)}"]
                thunks.add(f)
                f = "ret_" + f
                table.append((va, f, kind))
                continue
            if dummy:
                thunks.add(f)
                f = "edx_" + f
            elif f in thunks:
                f = "ret_" + f
        table.append((va, f, kind))
    data = [RDATA, "\t.globl g_portCodeCount", "\t.p2align 2", "g_portCodeCount:", f"\t.long {len(table)}", "\t.globl g_portCodeTable",
            "g_portCodeTable:"]
    data += [f"\t.long {va:#x}, {q(f)}, {kind}" for va, f, kind in table]
    return text + data, lost, len(thunks)


def traps(missing):
    text, names, data = ["\t.text"], [RDATA], [ZERO]
    for i, s in enumerate(missing):
        if s.startswith("?") and re.search(r"@@[0-3]", s):
            data += [f"\t.globl {q(s)}", "\t.p2align 6", f"{q(s)}:", f"\t.zero {BLOCK}"]
        else:
            names.append(f'miss{i}: .asciz "{s}"')
            text += [f"\t.globl {q(s)}", f"{q(s)}:", f"\tleaq miss{i}(%rip), %rcx", "\tandq $-16, %rsp", "\tsubq $32, %rsp", "\tcallq Port64Missing"]
    return text + names + data


def assemble(name, lines):
    env, clang = convert.setup()
    path = os.path.join(GEN, name)
    with open(path, "w", encoding="latin-1", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    target = "--target=" + build.elf.TRIPLE if build.elf else convert.TARGET
    r = subprocess.run([clang, target, "-c", path, "-o", path + ".obj"], env=env, capture_output=True, text=True, timeout=120)
    if r.returncode:
        raise SystemExit(f"{name}: {r.stderr[:1500]}")
    return path + ".obj"


def prepare(objs):
    """(assembler lines of link64.s, {undefined name: the defined one it stands for}, Names, functions missing in the code table, thunks)"""
    os.makedirs(GEN, exist_ok=True)
    texts = [os.path.join(OUT, d, rel) for d in ("x64", "p") for rel in (os.path.relpath(p, os.path.join(OUT, d)) for p in
             glob.glob(os.path.join(OUT, d, "**", "*.c*"), recursive=True)) if rel.endswith((".c", ".cpp")) and not rel.startswith("data")]
    with concurrent.futures.ThreadPoolExecutor(8) as ex:
        aliases = [a for p in ex.map(pragmas, texts) for a in p]
    names = Names(objs, aliases)
    table, lost, thunks = code_table(names)
    joins = {}

    def found(n):
        return names.find(norm(n) if norm(n) in names.by or norm(n) in names.addresses or norm(n) in names.alias else n)
    for n in sorted(names.need - set(names.have)):
        f = found(n)
        if convert.LINUX and not f and found("__imp_" + n):     # an import there: ELF objects call the function by its own name
            table += ["\t.text", f"\t.globl {n}", f"{n}:", f"\tmovl {found('__imp_' + n)}(%rip), %eax", "\tjmpq *%rax"]
            continue
        if f and n.startswith("__imp_"):        # an import: 8 bytes that hold an address, the port's variable for it has 4
            table += ["\t.text", f"\t.globl {n}", f"get{n}:", f"\tmovl {f}(%rip), %eax", "\tjmpq *%rax", RDATA, "\t.p2align 3",
                      f"{n}:", f"\t.quad get{n}"]
        elif f and f != n:
            joins[n] = f
    lines = table + [x for s, va in sorted(names.absolute.items()) for x in (f"\t.globl {s}", f"{s} = {va:#x}")]
    return lines, joins, names, lost, thunks


def link(objs):
    env, _ = convert.setup()
    lines, joins, names, lost, thunks = prepare(objs)
    gen = [assemble("link64.s", lines)]
    with concurrent.futures.ThreadPoolExecutor(8) as ex:
        list(ex.map(rename_sections, objs))
    d = build.deps()
    rsp = os.path.join(GEN, "link64.rsp")
    with open(rsp, "w", encoding="latin-1") as f:
        f.write("\n".join(f'"{o}"' for o in objs + gen) + "\n" + "\n".join(f'"/alternatename:{a}={b}"' for a, b in joins.items()) + "\n")
    cmd = [os.path.join(convert.toolchain.BIN, "lld-link.exe"), "/nologo", "/subsystem:windows", "/entry:mainCRTStartup", "/machine:x64", "/out:" + EXE,
           "/demangle:no", "/errorlimit:0", "/fixed", "/dynamicbase:no", "/highentropyva:no", "/base:0x10000", "/largeaddressaware",
           "/opt:ref", "/opt:noicf", "/stack:0x200000", "/map:" + EXE[:-4] + ".map", "/manifest:embed",
           "/manifestinput:" + os.path.join(convert.ROOT, "port", "platform", "deburn3.manifest"), *["/libpath:" + x for x in libraries(env)],
           "libcmt.lib", "libcpmt.lib", "kernel32.lib", "oldnames.lib", "ws2_32.lib", "winmm.lib", os.path.join(d, "sdl3", "lib", "x64", "SDL3.lib"),
           "delayimp.lib", "/delayload:SDL3.dll", *deps64.libs(), *[f"/delayload:{n}.dll" for n in deps64.NAMES], "@" + rsp]
    for attempt in range(2):
        r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace", timeout=300)
        text = r.stdout + r.stderr
        missing = sorted(set(re.findall(r"undefined symbol: (\S+)", text)))
        if r.returncode and missing and not attempt:
            cmd.append(assemble("missing.s", traps(missing)))
            kept = missing
            continue
        break
    kept = kept if attempt else []
    with open(os.path.join(GEN, "link.log"), "w", encoding="utf-8") as f:
        f.write(text + "\n\nmissing:\n" + "\n".join(kept) + "\n\nnot in the code table:\n" + "\n".join(lost) + "\n\nmore than one:\n" +
                "\n".join(f"{k}: {c}" for k, c in names.unclear) + "\n\njoined:\n" + "\n".join(f"{a} = {b}" for a, b in joins.items()) + "\n")
    print(f"link: exit {r.returncode}; {len(joins)} names joined, {len(names.absolute)} by address, {thunks} thunks, {len(lost)} functions of the "
          f"code table missing, {len(kept)} traps, {len(names.unclear)} unclear (build/port64/gen/link.log)")
    if r.returncode:
        print(text[:3000])
        return False
    # the shader compiler goes where port/gfx/shadercache.cpp looks for it ("dxc32": its place in the 32-bit build)
    dxc = [(p, os.path.join("dxc32", os.path.basename(p))) for p in glob.glob(os.path.join(d, "dxc", "bin", "x64", "*.dll"))]
    for dll, name in [(p, os.path.basename(p)) for p in [os.path.join(d, "sdl3", "lib", "x64", "SDL3.dll"), *deps64.dlls()]] + dxc:
        to = os.path.join(OUT, name)
        os.makedirs(os.path.dirname(to), exist_ok=True)
        if not os.path.exists(to) or os.path.getmtime(to) < os.path.getmtime(dll):
            shutil.copy2(dll, to)
    return True


if __name__ == "__main__":
    convert.setup()
    sys.exit(0 if link([build.obj_path(k, r) for k, r, _ in build.units([])]) else 1)

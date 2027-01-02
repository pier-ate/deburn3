"""The Linux build (port/linux/README.md): what turns the 64-bit build's units into objects that a Linux linker takes.

The units keep Windows' calling convention, type sizes and names (clang's target x86_64-pc-windows-msvc-elf); only the file format is ELF.
"""
import os
import re
import shutil

import convert

TRIPLE = "x86_64-pc-windows-msvc-elf"
INCLUDE = os.path.join(convert.OUT, "include")
SYSV = "__attribute__((sysv_abi))"
# for the units of port/: Linux' own libraries are called with Linux' calling convention
DEFINES = ["-DPORT_LINUX", "-D_HAS_EXCEPTIONS=0", "-DSDL_DECLSPEC=", "-DSDLCALL=" + SYSV]
# port/ units that Linux doesn't need or has another version of
LEFT_OUT = {"gfx/d3d11/": "Direct3D", "platform/crash.cpp": "port/linux/crash.c"}
# C names that keep their spelling: the libraries' functions, and what the linker defines
OUTSIDE = re.compile(r"(?:SDL_|juice_|b3dxc_|__start_|__stop_)\w+$")


def fix(text):
    """clang's .ll for Windows -> one that its ELF writer takes"""
    text = re.sub(r'^target triple = ".*"$', f'target triple = "{TRIPLE}"', text, flags=re.M)
    text = re.sub(r'^(target datalayout = "e-m:)w', r"\1e", text, flags=re.M)
    text = re.sub(r"^!llvm\.linker\.options = .*\n", "", text, flags=re.M)
    text = re.sub(r"^(@.* )thread_local global ", r"\1thread_local(localexec) global ", text, flags=re.M)    # all in one executable
    return re.sub(r"^(\$.* = comdat )(?:largest|samesize|exactmatch)$", r"\1any", text, flags=re.M)


# names with a spelling of their own: C++ functions that this folder defines or calls (GCC can't spell them), a function it wraps
NAMES = {"SDL_OpenAudioDeviceStream": "b3_SDL_OpenAudioDeviceStream",
         "??2@YAPEAX_K@Z": "w32_operator_new", "??3@YAXPEAX_K@Z": "w32_operator_delete", "?_Throw_Cpp_error@std@@YAXH@Z": "w32_std_error",
       "?_Xlength_error@std@@YAXPEBD@Z": "w32_std_length", "?_Xout_of_range@std@@YAXPEBD@Z": "w32_std_length",
       "?_Raise_handler@std@@3P6AXAEBVexception@stdext@@@ZEA": "w32_std_raise_handler",
       "?PortOpenLog@@YAXXZ": "w32_PortOpenLog", "?PortRestartGame@@YA_NXZ": "w32_PortRestartGame", "?PortExitRun@@YAXH@Z": "w32_PortExitRun",
       "?PortDataFolder@@YAPEBDXZ": "w32_PortDataFolder", "?PortGameFolder@@YAPEBDXZ": "w32_PortGameFolder"}


def spelled(name):
    """A symbol as the Linux objects spell it. `@` would start a version there. A plain C name gets a prefix: the C library's function of
    that name has another calling convention, port/linux/ defines the one that is meant"""
    if name in NAMES:
        return NAMES[name]
    if name.startswith("?"):
        return name.replace("@", ".")
    return name if OUTSIDE.match(name) or not re.fullmatch(r"\w+", name) else "w32_" + name


def patched(source, to, *changes):
    with open(source, encoding="utf-8") as f:
        text = f.read()
    for pattern, new in changes:
        text, n = re.subn(pattern, new, text, flags=re.M)
        if not n:
            raise SystemExit(f"{source}: not found: {pattern}")
    os.makedirs(os.path.dirname(to), exist_ok=True)
    if not os.path.exists(to) or open(to, encoding="utf-8").read() != text:
        with open(to, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)


def headers(deps):
    """copies of the libraries' headers with Linux' calling convention in the declarations"""
    source, to = os.path.join(deps, "vulkan-headers", "include"), os.path.join(INCLUDE, "vulkan-headers")
    if not os.path.exists(to):
        shutil.copytree(source, to)
    patched(os.path.join(source, "vulkan", "vk_platform.h"), os.path.join(to, "vulkan", "vk_platform.h"),
            (r"#define VKAPI_CALL __stdcall$", "#define VKAPI_CALL " + SYSV))
    patched(os.path.join(deps, "libjuice", "include", "juice", "juice.h"), os.path.join(INCLUDE, "juice", "juice.h"),
            (r"#\s*define JUICE_EXPORT __declspec\(dllimport\)", f"#define JUICE_EXPORT {SYSV}\n#define JUICE_CALLBACK {SYSV}"),
            (r"^typedef void \(\*", "typedef void (" + SYSV + " *"))
    return [x for p in (to, INCLUDE) for x in ("-I", p)]

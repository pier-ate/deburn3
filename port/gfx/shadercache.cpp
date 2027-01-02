// PC port: the shader compiler and its disk cache (port/gfx/shadercache.h).
#include "shadercache.h"

#include <port/gamefolder.h>

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#ifndef PORT_LINUX
#include <unknwn.h>
#include <dxcapi.h>
#include <d3dcompiler.h>
#endif
#endif

namespace gfx {

uint64_t HashBytes(const void *data, size_t n, uint64_t h)
{
    const uint8_t *p = (const uint8_t *)data;
    for (size_t i = 0; i < n; i++) {
        h ^= p[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

std::string ShaderCacheDir()
{
    static std::string s_dir;
    if (s_dir.empty()) {
        s_dir = PortCacheDir();   // port/platform/gamefolder.cpp
        SDL_CreateDirectory(s_dir.c_str());
    }
    return s_dir;
}

std::string ShaderSeedDir()
{
    static bool s_done;
    static std::string s_dir;
    if (!s_done) {
        s_done = true;
        const char *e = getenv("B3_CACHE_SEED");
        if (e) {
            if (*e && strcmp(e, "0") != 0)
                s_dir = e;
        } else {
            const char *base = SDL_GetBasePath();   // the executable's folder, with a trailing separator
            std::string d = std::string(base ? base : "") + "cache_seed";
            SDL_PathInfo info;
            if (SDL_GetPathInfo(d.c_str(), &info) && info.type == SDL_PATHTYPE_DIRECTORY)
                s_dir = d;
        }
        if (!s_dir.empty())
            fprintf(stderr, "deburn3: shader cache seed %s\n", s_dir.c_str());
    }
    return s_dir;
}

static std::string DxcPath()
{
    const char *e = getenv("B3_DXC");
    if (e && *e)
        return e;
    const char *base = SDL_GetBasePath();   // the executable's folder, with a trailing separator
#ifdef PORT_LINUX
    return std::string(base ? base : "") + "dxc";
#else
    return std::string(base ? base : "") + "dxc.exe";
#endif
}

static bool ReadFile(const std::string &path, std::vector<uint8_t> &out)
{
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    out.resize(n > 0 ? (size_t)n : 0);
    bool ok = n > 0 && fread(out.data(), 1, (size_t)n, f) == (size_t)n;
    fclose(f);
    return ok;
}

// Writes `data` to `path` through a file of this process's own (`path`.<pid>.tmp) and a rename, so runs that share
// one cache folder never see each other's half-written files (two of them compiling one shader write the same bytes).
static bool WriteFileAtomic(const std::string &path, const void *data, size_t n)
{
    char suffix[32];
    snprintf(suffix, sizeof suffix, ".%lu.tmp", (unsigned long)
#ifdef _WIN32
                                                    GetCurrentProcessId()
#else
                                                    0
#endif
    );
    std::string tmp = path + suffix;
    FILE *f = fopen(tmp.c_str(), "wb");
    if (!f)
        return false;
    bool ok = fwrite(data, 1, n, f) == n;
    ok = fclose(f) == 0 && ok;
    if (ok) {
#ifdef _WIN32
        ok = MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
        ok = rename(tmp.c_str(), path.c_str()) == 0;
#endif
    }
    if (!ok)
        remove(tmp.c_str());
    return ok;
}

#if defined(PORT_LINUX)
// ---- DXC in process: libdxcompiler.so next to the executable ($B3_DXC_DLL: another one), called by port/linux/dxc.cc ----
// 1 = compiled (*data, valid until this thread's next call), 0 = the compiler refused it, -1 = there is no library
extern "C" __attribute__((sysv_abi)) int b3dxc_compile(const char *library, const char *profile, const char *hlsl, int spirv,
                                                       const uint8_t **data, size_t *size);

static bool CompileInProcess(const char *profile, const char *hlsl, bool spirv, std::vector<uint8_t> &out, bool *compiled)
{
    const char *inproc = getenv("B3_DXC_INPROC"), *exe = getenv("B3_DXC"), *dll = getenv("B3_DXC_DLL");
    if ((inproc && *inproc == '0') || (exe && *exe))
        return false;
    const char *base = SDL_GetBasePath();
    std::string path = dll && *dll ? std::string(dll) : std::string(base ? base : "") + "libdxcompiler.so";
    const uint8_t *data = NULL;
    size_t size = 0;
    int r = b3dxc_compile(path.c_str(), profile, hlsl, spirv, &data, &size);
    if (r < 0)
        return false;
    *compiled = r > 0;
    if (*compiled)
        out.assign(data, data + size);
    return true;
}
#elif defined(_WIN32)
// ---- DXC in process ----
// The 32-bit dxcompiler.dll (tools/portbuild.py copies it to dxc32/ next to the executable, beside the 64-bit dxc.exe
// and its own dxcompiler.dll). A compile costs a few ms instead of the ~25-50 ms of a dxc.exe process; the SPIR-V is
// the same release's, byte for byte. $B3_DXC (a dxc.exe) or $B3_DXC_INPROC=0 keeps the process.
static DxcCreateInstanceProc DxcCreate()
{
    static int s_state;   // 0 = not tried, 1 = loaded, -1 = not available
    static DxcCreateInstanceProc s_create;
    if (s_state)
        return s_create;
    s_state = -1;
    const char *inproc = getenv("B3_DXC_INPROC");
    const char *exe = getenv("B3_DXC");
    if ((inproc && *inproc == '0') || (exe && *exe))
        return NULL;
    const char *dll = getenv("B3_DXC_DLL");
    std::string path;
    if (dll && *dll) {
        path = dll;
    } else {
        const char *base = SDL_GetBasePath();
        path = std::string(base ? base : "") + "dxc32\\dxcompiler.dll";
    }
    HMODULE m = LoadLibraryExA(path.c_str(), NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!m) {
        fprintf(stderr, "deburn3: shader cache: %s not loaded (error %lu); dxc.exe compiles out of process\n",
                path.c_str(), (unsigned long)GetLastError());
        return NULL;
    }
    s_create = (DxcCreateInstanceProc)GetProcAddress(m, "DxcCreateInstance");
    if (s_create)
        s_state = 1;
    return s_create;
}

// One compiler per thread (DXC's objects are not thread-safe); false = not available, use the process.
static bool CompileInProcess(const char *profile, const char *hlsl, bool spirv, std::vector<uint8_t> &out,
                             bool *compiled)
{
    DxcCreateInstanceProc create = DxcCreate();
    if (!create)
        return false;
    static thread_local IDxcCompiler3 *s_compiler;
    if (!s_compiler && FAILED(create(CLSID_DxcCompiler, __uuidof(IDxcCompiler3), (void **)&s_compiler))) {
        s_compiler = NULL;
        return false;
    }
    wchar_t wprofile[16];
    for (int i = 0; i < 15; i++)
        if (!(wprofile[i] = (wchar_t)profile[i]))
            break;
    wprofile[15] = 0;
    const wchar_t *args[16];
    UINT32 n = 0;
    if (spirv) {
        args[n++] = L"-spirv";
        args[n++] = L"-fspv-target-env=vulkan1.1";
        args[n++] = L"-fvk-use-dx-layout";
    }
    args[n++] = L"-T";
    args[n++] = wprofile;
    args[n++] = L"-E";
    args[n++] = L"main";
    args[n++] = L"-O3";
    DxcBuffer src = {hlsl, strlen(hlsl), DXC_CP_UTF8};
    IDxcResult *res = NULL;
    *compiled = false;
    if (FAILED(s_compiler->Compile(&src, args, n, NULL, __uuidof(IDxcResult), (void **)&res)) || !res)
        return true;   // a compiler failure, reported as a failed compile
    HRESULT status = E_FAIL;
    res->GetStatus(&status);
    IDxcBlobUtf8 *errors = NULL;
    if (SUCCEEDED(res->GetOutput(DXC_OUT_ERRORS, __uuidof(IDxcBlobUtf8), (void **)&errors, NULL)) && errors) {
        if (errors->GetStringLength())
            fprintf(stderr, "%s\n", errors->GetStringPointer());
        errors->Release();
    }
    IDxcBlob *obj = NULL;
    if (SUCCEEDED(status) && SUCCEEDED(res->GetOutput(DXC_OUT_OBJECT, __uuidof(IDxcBlob), (void **)&obj, NULL)) &&
        obj && obj->GetBufferSize()) {
        const uint8_t *p = (const uint8_t *)obj->GetBufferPointer();
        out.assign(p, p + obj->GetBufferSize());
        *compiled = true;
    }
    if (obj)
        obj->Release();
    res->Release();
    return true;
}
#endif

// dxc.exe in a process: `src` -> `bin`
static bool CompileWithProcess(const char *profile, bool spirv, const std::string &src, const std::string &bin,
                               std::vector<uint8_t> &out)
{
    char suffix[32];
    snprintf(suffix, sizeof suffix, ".%lu.tmp", (unsigned long)
#ifdef _WIN32
                                                    GetCurrentProcessId()
#else
                                                    0
#endif
    );
    std::string dxc = DxcPath(), tmp = bin + suffix;
    const char *args[16];
    int n = 0;
    args[n++] = dxc.c_str();
    args[n++] = "-nologo";
    if (spirv) {
        args[n++] = "-spirv";
        args[n++] = "-fspv-target-env=vulkan1.1";
        args[n++] = "-fvk-use-dx-layout";
    }
    args[n++] = "-T";
    args[n++] = profile;
    args[n++] = "-E";
    args[n++] = "main";
    args[n++] = "-O3";
    args[n++] = "-Fo";
    args[n++] = tmp.c_str();
    args[n++] = src.c_str();
    args[n] = NULL;
    int code = -1;
    bool done = false;
#if defined(_WIN32) && !defined(PORT_LINUX)
    // not SDL_CreateProcess: deburn3 has no console, so dxc.exe would open a console window of its own
    std::string cmd;
    for (int i = 0; i < n; i++)
        cmd += std::string(i ? " \"" : "\"") + args[i] + "\"";
    STARTUPINFOA si = {};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessA(dxc.c_str(), &cmd[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        fprintf(stderr, "deburn3: cannot run %s (error %lu)\n", dxc.c_str(), GetLastError());
        return false;
    }
    done = WaitForSingleObject(pi.hProcess, 60000) == WAIT_OBJECT_0;
    if (!done) {
        TerminateProcess(pi.hProcess, 1);
        WaitForSingleObject(pi.hProcess, 5000);
    }
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    code = (int)exitCode;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
#else
    SDL_Process *p = SDL_CreateProcess(args, false);
    if (!p) {
        fprintf(stderr, "deburn3: cannot run %s: %s\n", dxc.c_str(), SDL_GetError());
        return false;
    }
    for (int i = 0; i < 60000 && !done; i++) {   // 60 s at most
        done = SDL_WaitProcess(p, false, &code);
        if (!done)
            SDL_Delay(1);
    }
    if (!done) {
        SDL_KillProcess(p, true);
        SDL_WaitProcess(p, true, &code);
    }
    SDL_DestroyProcess(p);
#endif
    if (!done)
        fprintf(stderr, "deburn3: dxc timed out on %s\n", src.c_str());
    if (!done || code != 0) {
        fprintf(stderr, "deburn3: shader %s did not compile (dxc exit %d)\n", src.c_str(), code);
        remove(tmp.c_str());
        return false;
    }
    bool ok = ReadFile(tmp, out);
    if (ok) {
#ifdef _WIN32
        MoveFileExA(tmp.c_str(), bin.c_str(), MOVEFILE_REPLACE_EXISTING);
#else
        rename(tmp.c_str(), bin.c_str());
#endif
    }
    remove(tmp.c_str());
    return ok;
}

std::string ShaderCacheName(ShaderStage stage, const char *hlsl, bool spirv)
{
    const char *profile = stage == STAGE_VERTEX ? "vs_6_0" : "ps_6_0";
    const char *kVersion = "b3shader-1";   // bump when the compile options change
    uint64_t h = HashBytes(kVersion, strlen(kVersion));
    h = HashBytes(profile, strlen(profile), h);
    h = HashBytes(spirv ? "spv" : "dxil", spirv ? 3 : 4, h);
    h = HashBytes(hlsl, strlen(hlsl), h);
    char name[32];
    snprintf(name, sizeof name, "%016llx", (unsigned long long)h);
    return name;
}

bool CompileHlsl(ShaderStage stage, const char *hlsl, bool spirv, std::vector<uint8_t> &out)
{
    const char *profile = stage == STAGE_VERTEX ? "vs_6_0" : "ps_6_0";
    std::string dir = ShaderCacheDir(), name = ShaderCacheName(stage, hlsl, spirv);
    std::string bin = dir + "/" + name + (spirv ? ".spv" : ".dxil");
    {
        PerfScope load(PERF_SHADER_LOAD);
        if (ReadFile(bin, out))
            return true;
        std::string seed = ShaderSeedDir();
        if (!seed.empty() && ReadFile(seed + "/" + name + (spirv ? ".spv" : ".dxil"), out))
            return true;
    }
    PerfScope compile(PERF_SHADER_COMPILE);
    std::string src = dir + "/" + name + ".hlsl";
    if (!WriteFileAtomic(src, hlsl, strlen(hlsl))) {
        fprintf(stderr, "deburn3: shader cache: cannot write %s\n", src.c_str());
        return false;
    }
#ifdef _WIN32
    bool compiled = false;
    if (CompileInProcess(profile, hlsl, spirv, out, &compiled)) {
        if (!compiled) {
            fprintf(stderr, "deburn3: shader %s did not compile (in process)\n", src.c_str());
            return false;
        }
        WriteFileAtomic(bin, out.data(), out.size());
        return true;
    }
#endif
    return CompileWithProcess(profile, spirv, src, bin, out);
}

#if defined(_WIN32) && !defined(PORT_LINUX)
bool CompileFxc(ShaderStage stage, const char *hlsl, std::vector<uint8_t> &out)
{
    const char *profile = stage == STAGE_VERTEX ? "vs_5_0" : "ps_5_0";
    const char *kVersion = "b3fxc-1";   // bump when the compile options change
    uint64_t h = HashBytes(kVersion, strlen(kVersion));
    h = HashBytes(profile, strlen(profile), h);
    h = HashBytes(hlsl, strlen(hlsl), h);
    char name[32];
    snprintf(name, sizeof name, "%016llx", (unsigned long long)h);
    std::string base = ShaderCacheDir() + "/" + name;
    {
        PerfScope load(PERF_SHADER_LOAD);
        if (ReadFile(base + ".dxbc", out))
            return true;
        std::string seed = ShaderSeedDir();
        if (!seed.empty() && ReadFile(seed + "/" + name + ".dxbc", out))
            return true;
    }
    PerfScope perf(PERF_SHADER_COMPILE);
    // loaded here, not linked: start-up must have mapped the Xbox memory ranges first (tools/portbuild.py link)
    static pD3DCompile s_compile;
    if (!s_compile) {
        HMODULE m = LoadLibraryExA("d3dcompiler_47.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        s_compile = m ? (pD3DCompile)GetProcAddress(m, "D3DCompile") : NULL;
        if (!s_compile) {
            fprintf(stderr, "deburn3: shader cache: d3dcompiler_47.dll not loaded (error %lu)\n",
                    (unsigned long)GetLastError());
            return false;
        }
    }
    WriteFileAtomic(base + ".hlsl", hlsl, strlen(hlsl));   // for debugging only
    // strict IEEE: without it FXC assumes there are no infinities or NaNs and drops the generators' isinf / isnan tests
    ID3DBlob *code = NULL, *messages = NULL;
    HRESULT hr = s_compile(hlsl, strlen(hlsl), name, NULL, NULL, "main", profile,
                           D3DCOMPILE_OPTIMIZATION_LEVEL3 | D3DCOMPILE_IEEE_STRICTNESS, 0, &code, &messages);
    bool ok = SUCCEEDED(hr) && code && code->GetBufferSize();
    if (ok) {
        const uint8_t *p = (const uint8_t *)code->GetBufferPointer();
        out.assign(p, p + code->GetBufferSize());
        WriteFileAtomic(base + ".dxbc", out.data(), out.size());
    } else {
        fprintf(stderr, "deburn3: shader %s.hlsl did not compile (0x%08lx)\n%.*s\n", base.c_str(), (unsigned long)hr,
                messages ? (int)messages->GetBufferSize() : 0,
                messages ? (const char *)messages->GetBufferPointer() : "");
    }
    if (code)
        code->Release();
    if (messages)
        messages->Release();
    return ok;
}
#endif

} // namespace gfx

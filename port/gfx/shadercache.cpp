// PC port: the shader compiler and its disk cache (port/gfx/shadercache.h).
#include "shadercache.h"

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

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

static std::string CacheDir()
{
    const char *e = getenv("B3_CACHE");
    std::string dir = e && *e ? e : "cache";
    SDL_CreateDirectory(dir.c_str());
    return dir;
}

static std::string DxcPath()
{
    const char *e = getenv("B3_DXC");
    if (e && *e)
        return e;
    const char *base = SDL_GetBasePath();   // the executable's folder, with a trailing separator
    return std::string(base ? base : "") + "dxc.exe";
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

bool CompileHlsl(ShaderStage stage, const char *hlsl, bool spirv, std::vector<uint8_t> &out)
{
    const char *profile = stage == STAGE_VERTEX ? "vs_6_0" : "ps_6_0";
    const char *kVersion = "b3shader-1";   // bump when the compile options change
    uint64_t h = HashBytes(kVersion, strlen(kVersion));
    h = HashBytes(profile, strlen(profile), h);
    h = HashBytes(spirv ? "spv" : "dxil", spirv ? 3 : 4, h);
    h = HashBytes(hlsl, strlen(hlsl), h);
    char name[32];
    snprintf(name, sizeof name, "%016llx", (unsigned long long)h);
    std::string dir = CacheDir();
    std::string bin = dir + "/" + name + (spirv ? ".spv" : ".dxil");
    if (ReadFile(bin, out))
        return true;
    std::string src = dir + "/" + name + ".hlsl";
    FILE *f = fopen(src.c_str(), "wb");
    if (!f) {
        fprintf(stderr, "deburn3: shader cache: cannot write %s\n", src.c_str());
        return false;
    }
    fwrite(hlsl, 1, strlen(hlsl), f);
    fclose(f);
    std::string dxc = DxcPath(), tmp = bin + ".tmp";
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
    SDL_Process *p = SDL_CreateProcess(args, false);
    if (!p) {
        fprintf(stderr, "deburn3: cannot run %s: %s\n", dxc.c_str(), SDL_GetError());
        return false;
    }
    int code = -1;
    bool done = false;
    for (int i = 0; i < 6000 && !done; i++) {   // 60 s at most
        done = SDL_WaitProcess(p, false, &code);
        if (!done)
            SDL_Delay(10);
    }
    if (!done) {
        SDL_KillProcess(p, true);
        SDL_WaitProcess(p, true, &code);
        fprintf(stderr, "deburn3: dxc timed out on %s\n", src.c_str());
    }
    SDL_DestroyProcess(p);
    if (!done || code != 0) {
        fprintf(stderr, "deburn3: shader %s did not compile (dxc exit %d)\n", src.c_str(), code);
        remove(tmp.c_str());
        return false;
    }
    remove(bin.c_str());
    if (rename(tmp.c_str(), bin.c_str()) != 0)
        return ReadFile(tmp, out);
    return ReadFile(bin, out);
}

} // namespace gfx

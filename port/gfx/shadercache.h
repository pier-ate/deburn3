// PC port: HLSL -> SPIR-V (or DXIL) through DXC, cached on disk by a hash of the source.
//
// Cache directory: $B3_CACHE (default `cache` in the working directory); <hash>.hlsl keeps each source next to its
// binary for debugging. Several runs may share one folder (files are written through a per-process temporary and a
// rename). Compiler: the 32-bit dxcompiler.dll in process (dxc32/ next to the executable, $B3_DXC_DLL), else
// ($B3_DXC=<dxc.exe>, $B3_DXC_INPROC=0, or no DLL) dxc.exe next to the executable in a process per shader
// (tools/portbuild.py copies both).
#pragma once

#include "gfx.h"

#include <string>
#include <vector>

namespace gfx {

// False (and the compiler's messages on stderr) if the shader does not compile.
bool CompileHlsl(ShaderStage stage, const char *hlsl, bool spirv, std::vector<uint8_t> &out);

// HLSL -> DXBC (shader model 5.0, entry point `main`) for Direct3D 11, through Windows' own d3dcompiler_47.dll, loaded
// at the first use; cached as <hash>.dxbc in the same folder. FXC knows no [[vk::..]] attributes: the caller removes
// them (port/gfx/d3d11).
bool CompileFxc(ShaderStage stage, const char *hlsl, std::vector<uint8_t> &out);

// The cache folder ($B3_CACHE, else `cache`; created on first use) and a shader's file name there (without the
// extension): a hash of the compile options and the source.
std::string ShaderCacheDir();
std::string ShaderCacheName(ShaderStage stage, const char *hlsl, bool spirv);

// The read-only seed folder, "" if none: $B3_CACHE_SEED (0 = none), else `cache_seed` next to the executable if it
// exists. It holds shader binaries and a vk_pipelist.txt of earlier runs (tools/porttest.py merges every passing
// run's cache into build/port/cache_seed); a cache miss reads the binary there before compiling, and the Vulkan
// prewarm creates the seed's pipelines too, so a fresh cache (a first launch, a test run) starts warm.
// pc-port.md "Pacing check, fresh-cache hitches, race-start frame".
std::string ShaderSeedDir();

uint64_t HashBytes(const void *data, size_t n, uint64_t seed = 0xcbf29ce484222325ull);

} // namespace gfx

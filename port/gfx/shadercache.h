// PC port: HLSL -> SPIR-V (or DXIL) through DXC, run out of process, cached on disk by a hash of the source.
//
// Cache directory: $B3_CACHE (default `cache` in the working directory); <hash>.hlsl keeps each source next to its
// binary for debugging. Compiler: $B3_DXC, else dxc.exe next to the executable (tools/portbuild.py copies it).
#pragma once

#include "gfx.h"

#include <vector>

namespace gfx {

// False (and the compiler's messages on stderr) if the shader does not compile.
bool CompileHlsl(ShaderStage stage, const char *hlsl, bool spirv, std::vector<uint8_t> &out);

uint64_t HashBytes(const void *data, size_t n, uint64_t seed = 0xcbf29ce484222325ull);

} // namespace gfx

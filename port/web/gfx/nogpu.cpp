// deburn3 web build: the GPU backend slot. port/gfx/gfx.cpp picks kVulkanBackend unless $B3_GFX=headless; the web
// build has no Vulkan (a WebGPU backend comes later: docs/research/pc-port-web.md "Next: the browser"), so this
// backend refuses to start and gfx::Init falls back to the headless one.
#include "../../gfx/gfx.h"

namespace gfx {
namespace {
bool NInit(const InitDesc &) { return false; }
void NShutdown() {}
Texture NCreateTexture(const TextureDesc &) { return 0; }
void NDestroyTexture(Texture) {}
void NUploadTexture(Texture, uint32_t, uint32_t, const void *, uint32_t) {}
Texture NBackBuffer() { return 0; }
Shader NCreateShader(ShaderStage, const char *) { return 0; }
void NSetRenderTarget(Texture, Texture) {}
void NClear(uint32_t, const Rect &, uint32_t, float, uint8_t) {}
void NDraw(const DrawCall &) {}
void NPresent() {}
bool NReadBackBuffer(void *, uint32_t, uint32_t) { return false; }
} // namespace

const Backend kVulkanBackend = {
    "none", NInit, NShutdown, NCreateTexture, NDestroyTexture, NUploadTexture, NBackBuffer, NCreateShader,
    NSetRenderTarget, NClear, NDraw, NPresent, NReadBackBuffer,
};
} // namespace gfx

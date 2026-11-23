// PC port: the headless graphics backend ($B3_GFX=headless): every call succeeds and nothing is drawn, so CI and
// smoke runs need no GPU, no window and no shader compiler. Handles are counters.
#include "../gfx.h"

namespace gfx {
namespace {

uint32_t s_next = 1;

bool HInit(const InitDesc &) { return true; }
void HShutdown() {}
Texture HCreateTexture(const TextureDesc &) { return s_next++; }
void HDestroyTexture(Texture) {}
void HUploadTexture(Texture, uint32_t, uint32_t, const void *, uint32_t) {}
Texture HBackBuffer() { return 0xFFFFFFFFu; }
Shader HCreateShader(ShaderStage, const char *) { return s_next++; }
void HSetRenderTarget(Texture, Texture) {}
void HClear(uint32_t, const Rect &, uint32_t, float, uint8_t) {}
void HDraw(const DrawCall &) {}
void HPresent() {}
bool HReadBackBuffer(void *, uint32_t, uint32_t) { return false; }

} // namespace

const Backend kHeadlessBackend = {
    "headless", HInit, HShutdown, HCreateTexture, HDestroyTexture, HUploadTexture, HBackBuffer, HCreateShader,
    HSetRenderTarget, HClear, HDraw, HPresent, HReadBackBuffer,
};

} // namespace gfx

// PC port: the post chain of the native backends (gfx.h SetAntiAlias; pc-port.md "Graphics settings").
//
// Runs between the game's last draw and Present's blit, on the picture only: the supersampled back buffer is
// box-filtered down to the fitted size, then FXAA, then contrast-adaptive sharpening, then the performance overlay,
// ping-ponging between two images of the presented size. Nothing runs (and Present shows the back buffer itself) when
// everything is off. The game never sees these images, so its render targets and their read-backs are untouched.
// Written once over the backend's own calls; used by port/gfx/vulkan and port/gfx/d3d11 (port/gfx/webgpu has its own).
#pragma once

#include "gfx.h"

namespace gfx {

struct PostBackend {
    const char *name;
    Shader (*createShader)(ShaderStage, const char *hlsl);
    Texture (*createTarget)(uint32_t w, uint32_t h);   // a BGRA8 render target of exactly this size (not scaled)
    void (*destroyTexture)(Texture);
    void (*setRenderTarget)(Texture color, Texture depth);
    void (*draw)(const DrawCall &);
};

// The picture to show: `backBuffer`, or the chain's last image. *w / *h: the back buffer's size in, the picture's out.
// Changes the render target when it draws: the caller restores its own.
Texture RunPostChain(const PostBackend &b, Texture backBuffer, uint32_t *w, uint32_t *h);

} // namespace gfx

// PC port, browser build: the command stream between the game thread and the WebGPU render thread
// (docs/research/pc-port-web.md "WebGPU backend").
//
// Why two threads: a WebGPU canvas is presented when the thread that owns it returns to its event loop (a browser has
// no `wgpuSurfacePresent`, and every buffer map / async callback needs the loop too), but the game is one blocking
// main loop that never returns. So gfx.h's calls (immediate-mode: every call copies its data, handles are plain
// integers) are serialized into a shared-memory ring by the game thread (wgpu_backend.cpp) and executed by a render
// thread that owns the device and the canvas (wgpu_exec.cpp), one frame per requestAnimationFrame.
//
// The ring is single-producer / single-consumer. Records are [Header][payload], 8-byte aligned, never wrapping the
// end of the ring (a PAD record fills the rest). The producer waits (sleeping, with a deadline) for room.
#pragma once

#include "../gfx.h"

#include <atomic>
#include <stddef.h>
#include <stdint.h>

namespace gfx {
namespace webgpu {

enum Cmd : uint32_t {
    CMD_PAD,            // skip to the start of the ring
    CMD_CREATE_TEXTURE, // CreateTexturePayload
    CMD_DESTROY_TEXTURE,// HandlePayload
    CMD_UPLOAD,         // UploadPayload + data
    CMD_CREATE_SHADER,  // ShaderPayload + text
    CMD_SET_RT,         // SetRtPayload
    CMD_CLEAR,          // ClearPayload
    CMD_DRAW,           // DrawPayload + blobs
    CMD_PRESENT,        // PresentPayload
    CMD_READ,           // ReadPayload: a read-back; the result is written to the game thread's buffer
    CMD_COPY_LAYER,     // CopyLayerPayload
    CMD_BEGIN_QUERY,    // HandlePayload (the slot)
    CMD_END_QUERY,      // HandlePayload (the slot)
    CMD_RESCALE,        // RescalePayload
    CMD_QUIT,
};

struct Header {
    uint32_t size;   // of the whole record (header included), a multiple of 8
    uint32_t cmd;
};

// A texture's size at the internal resolution (gfx.cpp ScaleBy): the same formula on both threads
inline uint32_t ScaleBy(uint32_t n, float k)
{
    if (k == 1.0f)
        return n;
    uint32_t v = (uint32_t)((float)n * k + 0.5f);
    return v ? v : 1;
}

// The backend's own render targets (the post chain's images): created at the size given, never rescaled
const uint32_t TEX_NOSCALE = 0x80000000u;

struct HandlePayload { uint32_t handle; uint32_t pad; };
struct CreateTexturePayload {
    uint32_t handle;
    uint32_t pad;
    TextureDesc desc;   // at the size to create (render targets already scaled)
    TextureDesc base;   // as the game asked: a rescale re-creates from it
};
struct UploadPayload { uint32_t handle, level, layer, rowBytes, bytes, pad; };   // + `bytes` of data
struct ShaderPayload { uint32_t handle; uint32_t stage; uint32_t length; uint32_t pad; };   // + text, NUL
struct SetRtPayload { uint32_t color, depth; };
struct ClearPayload {
    uint32_t flags;
    Rect rect;          // in the target's pixels, scaled and clipped by the game thread
    uint32_t argb;
    float depth;
    uint32_t stencil;
    uint32_t full;      // the rectangle is the whole target
};
struct CopyLayerPayload { uint32_t src, dst, layer, pad; };
struct RescalePayload { float kx, ky; };
struct PresentPayload {
    uint32_t backBuffer;    // the game's back buffer (the picture before the post chain)
    uint32_t fxaa;          // anti-aliasing mode FXAA
    float sharpen;          // 0..1
    uint32_t ssaa;          // supersampling factor (1 = none)
    float aspect;           // the picture's shape (gfx::DisplayAspect)
    char overlay[128];      // the overlay's text ("" = none)
    uint32_t blanks;        // (wb8) vertical blanks this frame stands for (2 in the game's 30 Hz scenes)
    float hz;               // (wb8) the limiter's rate when the render thread paces the presents, else 0
};
enum ReadKind : uint32_t { READ_BACKBUFFER, READ_TEXTURE, READ_OUTPUT };
struct ReadPayload {
    uint32_t kind, handle, width, height;
    float aspect;
    uint32_t fxaa, ssaa, pad;
    float sharpen, pad2;
    char overlay[128];
    void *dest;                     // width * height * 4 bytes in the game thread's memory
    std::atomic<int> *done;         // set to 1 (ok) or -1 (failed) when written
};
struct DrawPayload {
    PipelineState state;
    uint32_t vertexCount, indexed;      // indexed: `vertexCount` uint16 indices follow
    int32_t baseVertex;
    uint32_t stencilRef;
    Texture textures[kMaxTextures];
    SamplerState samplers[kMaxTextures];
    Rect scissor;                       // in the target's pixels, clipped, non-empty
    float blendConstant[4];
    uint32_t streamBytes[kMaxStreams];  // 0 = not sent; else the bytes that follow (padded to 16)
    uint32_t vsBytes, psBytes;          // constants that follow
    uint32_t hasConstAttrs;             // 256 bytes follow
    uint32_t queryBegin;                // 1 + the query to begin with this draw (0 = none)
};

// ---- the ring ----
struct Ring {
    uint8_t *base;
    uint32_t size;                      // a power of two
    std::atomic<uint64_t> head;         // bytes ever produced (the producer owns it)
    std::atomic<uint64_t> tail;         // bytes ever consumed (the consumer owns it)
};

// Everything the two threads share (one instance, allocated by the game thread before the render thread starts)
struct Shared {
    Ring ring;
    std::atomic<int> state;                 // 0 starting, 1 running, -1 the device could not be created
    std::atomic<int> quit;
    std::atomic<uint32_t> framesQueued, framesDone;
    std::atomic<uint32_t> outW, outH;       // the canvas's size in pixels (set by the page: b3_wgpu_set_output_size)
    std::atomic<uint64_t> queryResult[kMaxQueries];
    std::atomic<uint32_t> queryReady[kMaxQueries];
    std::atomic<double> gpuMs;              // the last frame's CPU time on the render thread (informational)
    uint32_t hasBC;                         // texture-compression-bc is in use (else BC textures are decoded on upload)
    char canvas[64];                        // the canvas selector ("#canvas")
    uint32_t ringBytes;
};

extern Shared *g_shared;

// The render thread (wgpu_exec.cpp): its entry point, run by a pthread that owns the canvas
void RenderThreadEntry(Shared *shared);

} // namespace webgpu
} // namespace gfx

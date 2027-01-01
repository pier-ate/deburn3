// PC port: the graphics backend interface (docs/research/pc-port.md "Renderer design").
//
// Three layers: port/xd3d emulates the Xbox D3D8 API (resources, state, Xbox shaders and formats) and calls this
// interface; a backend (port/gfx/vulkan, port/gfx/d3d11, port/gfx/headless) implements it. Nothing here knows about
// the Xbox: formats, states and shaders are plain values, shaders are HLSL text (each backend compiles them for its
// API, port/gfx/shadercache.h), vertex data and constants are copied at the call (immediate-mode style).
//
// Conventions shared by every backend:
// - Framebuffer coordinates: (0,0) is the top-left pixel; clip-space y points down (Vulkan's convention), depth
//   0..1. Shaders produce SV_Position in that space.
// - Shader resources (HLSL): b0 = vertex constants (cbuffer, space 0), b1 = pixel constants, t0..t3 = textures,
//   s0..s3 = samplers. HLSL declares them with both `register()` and `[[vk::binding()]]` (binding 0 / 1 for the
//   cbuffers, 2 + i textures, 6 + i samplers), see kBinding* below.
// - Vertex inputs: location i = `TEXCOORDi` semantic in HLSL (`[[vk::location(i)]]`), 16 locations.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace gfx {

typedef uint32_t Texture;   // 0 = none
typedef uint32_t Shader;    // 0 = none / failed

enum { kBindingVSConst = 0, kBindingPSConst = 1, kBindingTexture0 = 2, kBindingSampler0 = 6 };
enum { kMaxTextures = 4, kMaxStreams = 16, kMaxAttributes = 16 };

enum Format : uint8_t {
    FMT_NONE,
    FMT_BGRA8,     // bytes B, G, R, A (a little-endian ARGB dword)
    FMT_BC1,
    FMT_BC2,
    FMT_BC3,
    FMT_D16,
    FMT_D24S8,     // backends may store it as D32S8
    FMT_D32F,
};

enum TextureFlags : uint32_t {
    TEX_SAMPLED = 1,
    TEX_RENDER_TARGET = 2,   // colour attachment
    TEX_DEPTH = 4,           // depth (/stencil) attachment
    TEX_CUBE = 8,            // six layers, sampled as a cube
};

struct TextureDesc {
    uint32_t width, height, levels;
    Format format;
    uint32_t flags;
};

enum ShaderStage : uint8_t { STAGE_VERTEX, STAGE_PIXEL };

enum Topology : uint8_t { TOPO_POINTS, TOPO_LINES, TOPO_LINE_STRIP, TOPO_TRIANGLES, TOPO_TRIANGLE_STRIP,
                          TOPO_TRIANGLE_FAN };

enum VertexFormat : uint8_t {
    VF_NONE,
    VF_FLOAT1, VF_FLOAT2, VF_FLOAT3, VF_FLOAT4,
    VF_BGRA8_UNORM,                               // a D3DCOLOR: (r, g, b, a) in the shader
    VF_SHORT1, VF_SHORT2, VF_SHORT3, VF_SHORT4,   // signed, scaled (integer values as floats)
    VF_SHORT1_NORM, VF_SHORT2_NORM, VF_SHORT3_NORM, VF_SHORT4_NORM,
    VF_UBYTE1_NORM, VF_UBYTE2_NORM, VF_UBYTE3_NORM, VF_UBYTE4_NORM,
    VF_UINT1,                                     // raw dword (the shader unpacks it)
};

struct VertexAttribute {
    uint8_t stream;      // kMaxStreams - 1 is the constant-attribute stream (see DrawCall::constantAttributes)
    VertexFormat format;
    uint16_t offset;
};

enum BlendFactor : uint8_t {
    BF_ZERO, BF_ONE, BF_SRC_COLOR, BF_INV_SRC_COLOR, BF_SRC_ALPHA, BF_INV_SRC_ALPHA, BF_DST_ALPHA,
    BF_INV_DST_ALPHA, BF_DST_COLOR, BF_INV_DST_COLOR, BF_SRC_ALPHA_SAT, BF_CONST_COLOR, BF_INV_CONST_COLOR,
    BF_CONST_ALPHA, BF_INV_CONST_ALPHA,
};
enum BlendOp : uint8_t { BO_ADD, BO_SUBTRACT, BO_REV_SUBTRACT, BO_MIN, BO_MAX };
enum CompareFunc : uint8_t { CMP_NEVER, CMP_LESS, CMP_EQUAL, CMP_LESS_EQUAL, CMP_GREATER, CMP_NOT_EQUAL,
                             CMP_GREATER_EQUAL, CMP_ALWAYS };
enum StencilOp : uint8_t { SO_KEEP, SO_ZERO, SO_REPLACE, SO_INCR_SAT, SO_DECR_SAT, SO_INVERT, SO_INCR_WRAP,
                           SO_DECR_WRAP };
enum CullMode : uint8_t { CULL_NONE, CULL_CW, CULL_CCW };   // which screen-space winding is discarded

// Everything that selects a pipeline. Plain bytes (memset before filling): backends hash it.
struct PipelineState {
    Shader vs, ps;
    Topology topology;
    uint8_t blendEnable;
    BlendFactor srcBlend, dstBlend;
    BlendOp blendOp;
    uint8_t colorWriteMask;     // bit 0 R, 1 G, 2 B, 3 A
    uint8_t depthTest, depthWrite;
    CompareFunc depthFunc;
    uint8_t stencilEnable;
    CompareFunc stencilFunc;
    StencilOp stencilFail, stencilDepthFail, stencilPass;
    uint8_t stencilReadMask, stencilWriteMask;
    CullMode cull;
    uint8_t pad[3];
    uint16_t streamStride[kMaxStreams];   // bytes per vertex of each stream (0 = constant)
    VertexAttribute attributes[kMaxAttributes];   // location i; format VF_NONE = not provided
};

enum Filter : uint8_t { FILTER_POINT, FILTER_LINEAR };
enum Address : uint8_t { ADDR_WRAP, ADDR_MIRROR, ADDR_CLAMP, ADDR_BORDER };

struct SamplerState {
    Filter minFilter, magFilter, mipFilter;
    uint8_t mipEnable;
    Address u, v, w;
    uint8_t maxAnisotropy;      // 0/1 = off
    uint32_t borderColor;       // ARGB
    float lodBias;
};

struct Rect { int32_t x, y, w, h; };

struct StreamData {
    const void *data;   // copied at the call
    uint32_t bytes;
};

struct DrawCall {
    PipelineState state;
    StreamData streams[kMaxStreams];
    const float *constantAttributes;   // 16 float4 for the constant stream (attributes on stream 15)
    uint32_t vertexCount;              // non-indexed: vertices; indexed: indices
    const uint16_t *indices;           // NULL = non-indexed
    int32_t baseVertex;                // added to each index (indexed draws)
    const void *vsConstants;           // copied
    uint32_t vsConstantBytes;
    const void *psConstants;
    uint32_t psConstantBytes;
    Texture textures[kMaxTextures];
    SamplerState samplers[kMaxTextures];
    Rect scissor;                      // in render-target pixels
    float blendConstant[4];
    uint8_t stencilRef;
};

// ---- the interface ----
struct InitDesc {
    const char *title;
    uint32_t width, height;   // the game's resolution (the back buffer); the window scales it
    uint32_t windowW, windowH;   // the window's client size to ask for (filled by gfx::Init; 0 = the backend's choice)
};

// Picks the backend: `--renderer vulkan|d3d11|headless` on the command line, else $B3_GFX with the same names, else
// vulkan, and d3d11 if that does not start. False if the backend cannot start.
bool Init(const InitDesc &desc);

// Internal resolution and widescreen (pc-port.md "Internal resolution and widescreen"). The backend creates every
// render target and depth buffer (the back buffer included) at RenderScaleX() x RenderScaleY() times the size it is
// asked for, and scales the rectangles it gets (Clear, DrawCall::scissor), which stay in the game's own pixels.
// Everything else is resolution independent: shaders produce clip space, textures are sampled with normalized
// coordinates. So the game, port/xd3d included, keeps seeing its native sizes.
// - The picture's shape: 4:3, or 16:9 with PortSettings::widescreen ($B3_WIDESCREEN=1: the Xbox's own anamorphic
//   widescreen, XGetVideoFlags reports XC_VIDEO_FLAGS_WIDESCREEN and the game projects 16:9 into its 640x480 buffer).
// - The size: the picture fitted by its shape into the output resolution (PortSettings::resWidth x resHeight,
//   deburn3.ini resolution; Native = the window's client size, the desktop's in fullscreen, followed live), so a 4:3
//   picture on 1920x1080 renders at 1440x1080 and Present shows it pillarboxed; 16:9 on 1600x1200 renders at
//   1600x900, letterboxed. Scale X and Y are those sizes over the game's.
// - A fixed factor instead (the old model, for scripted runs): $B3_RES_SCALE=<factor> (1-8, fractions allowed) or
//   $B3_RES_HEIGHT=<pixels> (factor = pixels / the back buffer's height), and 1 in scripted runs ($B3_INPUT,
//   $B3_SCREENSHOT or $B3_FRAMES set) that have no settings file; widescreen then widens X by 4/3.
// Headless: always 1 x 1.
// SetDisplay changes them while running (a resolution chosen in the menu also ends a fixed factor): every render
// target and depth buffer is re-created at the new size under the same handle (colour contents carried over with a
// filtered blit), between two frames. Present re-fits after a window resize or a fullscreen toggle (Native).
// Widescreen (a PortWidescreen): Fill gives the picture the output's shape (>= 16:9, <= 4:1; the back buffer stays
// 640x480 and holds it anamorphically, X widened by aspect / (4/3)); it follows the output live, also under a fixed
// factor (pc-port.md "Ultrawide: Widescreen Fill").
void SetDisplay(int resWidth, int resHeight, int widescreen, bool resolutionChanged);
// The widescreen mode in force in the backend (a PortWidescreen).
int WidescreenMode();
// The output's size in pixels now (the window's client area / the swapchain); false if none (headless, minimised).
bool OutputSize(uint32_t *w, uint32_t *h);
// The window's picture as Present shows it (the fitted image and its black bars) at OutputSize, top-down BGRA8 rows;
// false if not supported (headless).
bool ReadOutput(void *out, uint32_t w, uint32_t h);
// The picture's size in pixels (the back buffer as the backend holds it).
uint32_t PictureW();
uint32_t PictureH();
// A fixed factor is in force ($B3_RES_SCALE / $B3_RES_HEIGHT / a scripted run without a file): its value, else 0.
float FixedScale();
// VSync on (FIFO) / off (immediate or mailbox): the swapchain is re-created at the next Present.
void SetVsync(bool on);
// Anti-aliasing (a PortAntiAlias; pc-port.md "Graphics settings"). Supersampling multiplies both render scales by k
// (2 or 3; lowered while the back buffer would exceed 8192 pixels on a side) and Present box-filters the k x k
// samples back to the fitted picture before anything else; FXAA and sharpening ($B3_SHARPEN / PortSettings) are
// passes on that picture, the performance overlay is drawn last. All of them run in Present / ReadOutput only, so the
// game's own render targets, screenshots of the back buffer (shot_<n>.png) and every draw are as before.
void SetAntiAlias(int mode);
// The supersampling factor in force (1 = none).
int SupersampleFactor();
// The performance overlay's text (ASCII: digits, letters, '.', ':', '/', ' '), drawn by Present in the picture's
// top-left corner; NULL or "" = none.
void SetOverlayText(const char *text);
const char *OverlayText();
float RenderScaleX();
float RenderScaleY();
// A width / height in the game's pixels -> that of the backend's image (rounded to the nearest pixel, at least 1).
uint32_t ScaledW(uint32_t n);
uint32_t ScaledH(uint32_t n);
// The shape the back buffer is shown at in the window: width / height (4:3, 16:9, or Fill's output aspect).
float DisplayAspect();
// The widescreen setting (also read by XGetVideoFlags, port/platform/xapi.cpp, before the device exists).
bool WidescreenRequested();
void Shutdown();
const char *BackendName();
bool IsHeadless();
// Would a start with this setting (a PortRenderer) use another renderer than the one that runs?
bool RendererNeedsRestart(int renderer);

Texture CreateTexture(const TextureDesc &desc);
void DestroyTexture(Texture t);
// Copies one level of one layer (cube face) from `data` (tightly packed rows of `rowBytes`, or 4x4 block rows for
// BC formats).
void UploadTexture(Texture t, uint32_t level, uint32_t layer, const void *data, uint32_t rowBytes);
// The colour target the game draws into as its back buffer (created by Init at the game's resolution).
Texture BackBuffer();

// Source text with an entry point `main`, compiled by the backend (cached); 0 if compilation failed. The text is in the
// language the backend asks for with ShaderLanguage(): HLSL (Vulkan, headless) or WGSL (WebGPU). port/xd3d's shader
// generators (shadergen.cpp) emit the language asked for; the HLSL text and its hash-keyed cache are unchanged.
// A backend that compiles in another thread or process (WebGPU) may return a handle at once and report a compile
// error later (on its console), skipping the draws that use the shader.
Shader CreateShader(ShaderStage stage, const char *source);
enum ShaderLang : uint8_t { LANG_HLSL, LANG_WGSL };
ShaderLang ShaderLanguage();

// Render targets: colour (0 = none) and depth/stencil (0 = none). Takes effect for the following draws / clears.
void SetRenderTarget(Texture color, Texture depth);
enum ClearFlags : uint32_t { CLEAR_COLOR = 1, CLEAR_DEPTH = 2, CLEAR_STENCIL = 4 };
void Clear(uint32_t flags, const Rect &rect, uint32_t argb, float depth, uint8_t stencil);
void Draw(const DrawCall &call);
// Ends the frame: shows the back buffer in the window (scaled), polls window events.
void Present();
// Reads the back buffer as top-down BGRA8 rows (width * 4 bytes each); false if not supported (headless). The size
// is the image's own: ScaledW / ScaledH of the game's size for the back buffer and render targets.
bool ReadBackBuffer(void *out, uint32_t width, uint32_t height);
// The same for any BGRA8 colour texture (a render target): debugging render-to-texture; false if not supported.
bool ReadTexture(Texture t, void *out, uint32_t width, uint32_t height);
// Copies level 0 of the colour texture `src` (a render target) into layer `layer` of `dst` (a cube face), with a
// linear filter when the sizes differ: render-to-cube (port/xd3d/texcache.cpp assembles a cube texture from the six
// face targets the game draws into). Recorded in order with the draws; a no-op where the backend lacks it.
void CopyToLayer(Texture src, Texture dst, uint32_t layer);

// Occlusion queries (the Xbox's visibility tests): the samples that pass the depth / stencil tests in the draws
// between BeginQuery and EndQuery, counted by the GPU and read back a frame or two later. `slot` < kMaxQueries; a
// slot can be reused once its result was read. QueryResult: 1 = ready (*samples set), 0 = not yet, -1 = not
// supported (headless) or never issued.
enum { kMaxQueries = 64 };
void BeginQuery(uint32_t slot);
void EndQuery(uint32_t slot);
int QueryResult(uint32_t slot, uint64_t *samples);

// ---- frame trace ($B3_FRAMETRACE=<csv>; pc-port.md "Stutter between menus and 3D scenes") ----
// Time spent per present in the renderer's one-off work, so a long frame can be told apart from the game's own
// loading: each PerfScope adds its wall time (and one event, plus `bytes`) to a counter; Present writes one CSV row
// per present (since the previous one) and, with $B3_HITCHMS (default 50), names on stderr every present that took
// longer. No cost beyond two clock reads per scope when the trace is off.
enum PerfCounter {
    PERF_SHADER_COMPILE,   // HLSL -> SPIR-V by the compiler (a cache miss)
    PERF_SHADER_LOAD,      // a cached SPIR-V read + its module created (a cache hit)
    PERF_PIPELINE,         // a new graphics pipeline
    PERF_TEX_CREATE,       // a texture / render target created
    PERF_TEX_UPLOAD,       // texture contents converted and copied (texcache Upload)
    PERF_TEX_HASH,         // texture contents hashed (texcache: once per texture per frame)
    PERF_PRESENT,          // gfx::Present itself (post passes, the swapchain, the wait for a frame in flight)
    PERF_COUNT
};
bool PerfEnabled();
double PerfNowMs();
// The backend's GPU time of a finished frame (Vulkan timestamps; it arrives a frame or two late): column gpu_ms.
void PerfGpuFrame(double ms);
// A scope nested in another one counts as its own (the outer one's time excludes it).
struct PerfScope {
    PerfCounter c;
    double t0, child0;
    uint64_t bytes;
    explicit PerfScope(PerfCounter counter, uint64_t b = 0);
    ~PerfScope();
};

// Shared helper: write top-down BGRA8 pixels as a PNG (no compression).
bool WritePng(const char *path, const void *bgra, uint32_t width, uint32_t height);

// ---- backend table (each backend fills one) ----
struct Backend {
    const char *name;
    bool (*init)(const InitDesc &);
    void (*shutdown)();
    Texture (*createTexture)(const TextureDesc &);
    void (*destroyTexture)(Texture);
    void (*uploadTexture)(Texture, uint32_t, uint32_t, const void *, uint32_t);
    Texture (*backBuffer)();
    Shader (*createShader)(ShaderStage, const char *);
    void (*setRenderTarget)(Texture, Texture);
    void (*clear)(uint32_t, const Rect &, uint32_t, float, uint8_t);
    void (*draw)(const DrawCall &);
    void (*present)();
    bool (*readBackBuffer)(void *, uint32_t, uint32_t);
    bool (*readTexture)(Texture, void *, uint32_t, uint32_t);   // optional (0)
    void (*beginQuery)(uint32_t);                               // optional (0): occlusion queries
    void (*endQuery)(uint32_t);
    int (*queryResult)(uint32_t, uint64_t *);
    void (*setVsync)(bool);                                     // optional (0)
    void (*rescaleTargets)();                                   // optional (0): RenderScaleX/Y changed
    bool (*outputSize)(uint32_t *, uint32_t *);                 // optional (0)
    bool (*readOutput)(void *, uint32_t, uint32_t);             // optional (0)
    void (*copyToLayer)(Texture, Texture, uint32_t);            // optional (0)
    uint8_t shaderLang;                                         // a ShaderLang (0 = HLSL), trailing: older tables stay valid
};
extern const Backend kHeadlessBackend;
extern const Backend kVulkanBackend;
extern const Backend kD3D11Backend;   // Windows only
// The browser backend (port/gfx/webgpu, built only for WebAssembly; gfx.cpp selects it when B3_WEBGPU is defined).
extern const Backend kWebGpuBackend;

} // namespace gfx

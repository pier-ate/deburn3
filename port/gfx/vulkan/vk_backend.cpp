// PC port: the Vulkan backend of port/gfx/gfx.h.
//
// Vulkan 1.3 (or 1.2 + VK_KHR_dynamic_rendering) through volk, loaded at run time from the system's vulkan-1.dll
// (SDL3's loader), so the port links no Vulkan import library. One graphics queue, two frames in flight, dynamic
// rendering. Every image except the swapchain's stays in VK_IMAGE_LAYOUT_GENERAL; rendering is ended (with a full
// barrier) whenever the next command needs a transfer or another render target, so hazards between draws into a
// target and later sampling of it are covered without per-resource tracking. Per frame: one command buffer, one
// host-visible ring for vertex / index / constant data and texture staging, one descriptor pool (one set per draw).
// Pipelines are created on first use from the hashed PipelineState + attachment formats. The game draws into an
// offscreen back buffer at its own resolution; Present blits it, aspect-correct, into the window's swapchain.
#define VK_NO_PROTOTYPES
#define VOLK_IMPLEMENTATION
#include <volk.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include "../gfx.h"
#include "../shadercache.h"
#include <port/settings.h>
#include <port/window.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace gfx {

void UploadImpl(Texture t, uint32_t level, uint32_t layer, const void *data, uint32_t rowBytes);

namespace {

const uint32_t kFrames = 2;
const VkDeviceSize kRingBytes = 48u << 20;
const uint32_t kSetsPerPool = 4096;
// The backend's own render targets (the post chain's images): created at the size given, not scaled by RenderScaleX/Y,
// and left alone by RescaleTargetsImpl
const uint32_t TEX_NOSCALE = 0x80000000u;

struct Image {
    bool live;
    TextureDesc base;            // as requested (the game's size: RescaleTargetsImpl re-creates targets from it)
    TextureDesc desc;
    VkFormat format;
    VkImageAspectFlags aspect;   // full aspect (depth | stencil for depth/stencil formats)
    VkImage image;
    VkDeviceMemory memory;       // its own allocation (render targets, big images), else VK_NULL_HANDLE and:
    uint32_t block;              // 1 + the index of the MemBlock it is placed in (0 = none)
    VkDeviceSize memOffset, memSize;
    VkImageView sampledView;
    VkImageView attachView;
};

struct Frame {
    VkCommandPool pool;
    VkCommandBuffer cmd;
    VkFence fence;
    VkSemaphore acquired;
    std::vector<VkDescriptorPool> descPools;
    uint32_t descPoolUsed, descSetsUsed;
    VkBuffer ring;
    VkDeviceMemory ringMemory;
    uint8_t *ringPtr;
    VkDeviceSize ringOffset;
    std::vector<Image> deadImages;   // destroyed when this frame slot comes round again
    // occlusion queries recorded in this frame's command buffer (gfx::BeginQuery): read back and reset when the
    // frame slot comes round again
    VkQueryPool queries;
    uint32_t numQueries;
    uint32_t querySlot[kMaxQueries];
    bool queryBegun[kMaxQueries];
    // $B3_FRAMETRACE: GPU time of the frame (timestamps at the start of its command buffer and before the present)
    VkQueryPool timestamps;
    bool tsPending;   // both written in the frame last recorded in this slot: read when the slot comes round
};

// Device memory the textures share (ImageMemAlloc): one vkAllocateMemory per 64 MB instead of one per texture (that
// call is ~0.3 ms on the RX 9060 XT: 95 % of a texture's creation; the race start creates ~80 in one frame). Free
// ranges sorted by offset, neighbours merged. Only optimal-tiling images live in these blocks, so
// bufferImageGranularity does not apply. pc-port.md "Pacing check, fresh-cache hitches, race-start frame".
struct MemBlock {
    VkDeviceMemory memory;
    uint32_t type;
    VkDeviceSize size;
    std::vector<std::pair<VkDeviceSize, VkDeviceSize>> free;   // (offset, size)
};

struct State {
    SDL_Window *window;
    VkInstance instance;
    VkSurfaceKHR surface;
    VkPhysicalDevice phys;
    VkPhysicalDeviceProperties props;
    VkPhysicalDeviceMemoryProperties memProps;
    VkDevice device;
    uint32_t queueFamily;
    VkQueue queue;
    PFN_vkCmdBeginRendering beginRendering;
    PFN_vkCmdEndRendering endRendering;
    VkFormat depthStencilFormat;

    VkSwapchainKHR swapchain;
    VkFormat swapFormat;
    VkExtent2D swapExtent;
    std::vector<VkImage> swapImages;
    std::vector<VkSemaphore> swapPresentSem;
    bool swapDirty;
    VkPresentModeKHR presentMode;

    Frame frames[kFrames];
    uint32_t frameIndex;
    bool recording;

    VkDescriptorSetLayout setLayout;
    VkPipelineLayout pipeLayout;
    VkPipelineCache pipeCache;
    std::string pipeCachePath;   // LoadPipelineCache: the driver's pipeline cache on disk ("" = not kept)
    double pipeNewAt;            // PerfNowMs of the last new pipeline not yet saved (< 0 = all saved)
    std::unordered_map<std::string, VkPipeline> pipelines;
    std::unordered_map<std::string, Shader> shaderByName;   // ShaderCacheName -> handle (one module per source)
    std::vector<std::string> shaderNames;                   // index = Shader handle
    std::unordered_map<std::string, bool> pipeListed;       // RecordPipeline: lines already in vk_pipelist.txt
    std::unordered_map<uint64_t, VkSampler> samplers;
    std::vector<VkShaderModule> shaders;   // index = Shader handle
    std::vector<Image> images;             // index = Texture handle
    std::vector<uint32_t> freeImages;
    std::vector<MemBlock> memBlocks;       // ImageMemAlloc

    Texture backBuffer, white2D, whiteCube;
    Texture rtColor, rtDepth;              // requested
    bool rendering;
    Texture renderingColor, renderingDepth;

    VkCommandPool oneShotPool;

    // occlusion queries: the one open (index into the frame's list, -1 = none), whether it was begun in the current
    // rendering instance and already ended (rendering stopped under it), and the results by gfx slot
    bool queriesPrecise;
    bool anisotropySupported;
    int openQuery;
    bool openQueryEnded;
    uint64_t queryResults[kMaxQueries];
    uint8_t queryReady[kMaxQueries];   // 0 pending / never, 1 ready

    // the post chain (RunPostChain): two ping-pong images at the presented picture's size and its shaders
    Texture post[2];
    bool postTried, postOk;
    bool midFrame, tsStarted;   // Frame::timestamps: SubmitAndWait inside a frame; the frame's start was written
    Shader postVS, postResolve, postFxaa, postCas, overlayVS, overlayPS;
};
State s;

void Check(VkResult r, const char *what)
{
    if (r != VK_SUCCESS) {
        fprintf(stderr, "deburn3: vulkan: %s failed (%d)\n", what, (int)r);
        fflush(stderr);
        abort();
    }
}

// ---- the driver's pipeline cache on disk (pc-port.md "Stutter between menus and 3D scenes") ----
// <cache>/vk_pipelines_<vendor>_<device>.bin: vkGetPipelineCacheData's bytes, whose Vulkan header (length, version 1,
// vendor, device, pipelineCacheUUID) must name this GPU and driver, else the file is ignored and rewritten. The
// standard practice for drivers that rely on it; measured on an RX 9060 XT (2026-11-26) it saves nothing: AMD's
// driver keeps its own disk cache per executable, and with a new executable name the pipelines compile again
// (~15-20 ms each) whatever this file holds (the file then grows by another copy; past 64 MB it starts again).
// The pipeline list below is what avoids those compiles. $B3_VK_PIPECACHE=0 turns it off.
void LoadPipelineCache()
{
    const char *off = getenv("B3_VK_PIPECACHE");
    std::vector<uint8_t> data;
    if (!(off && *off == '0')) {
        char name[64];
        snprintf(name, sizeof name, "/vk_pipelines_%04x_%04x.bin", s.props.vendorID, s.props.deviceID);
        s.pipeCachePath = ShaderCacheDir() + name;
        if (FILE *f = fopen(s.pipeCachePath.c_str(), "rb")) {
            fseek(f, 0, SEEK_END);
            long n = ftell(f);
            fseek(f, 0, SEEK_SET);
            if (n > 32) {
                data.resize((size_t)n);
                if (fread(data.data(), 1, data.size(), f) != data.size())
                    data.clear();
            }
            fclose(f);
        }
        uint32_t hdr[4] = {};
        if (data.size() > 32)
            memcpy(hdr, data.data(), sizeof hdr);
        bool ok = data.size() > 32 && hdr[0] >= 32 && hdr[0] <= data.size() &&
                  hdr[1] == VK_PIPELINE_CACHE_HEADER_VERSION_ONE && hdr[2] == s.props.vendorID &&
                  hdr[3] == s.props.deviceID && memcmp(data.data() + 16, s.props.pipelineCacheUUID, VK_UUID_SIZE) == 0;
        if (!ok && !data.empty())
            fprintf(stderr, "deburn3: vulkan: %s is for another GPU or driver; rebuilt\n", s.pipeCachePath.c_str());
        if (data.size() > (64u << 20))   // AMD's grows by each new executable's copy of the pipelines: start again
            ok = false;
        if (!ok)
            data.clear();
    }
    VkPipelineCacheCreateInfo pcci = {VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
    pcci.initialDataSize = data.size();
    pcci.pInitialData = data.empty() ? NULL : data.data();
    if (vkCreatePipelineCache(s.device, &pcci, NULL, &s.pipeCache) != VK_SUCCESS && !data.empty()) {
        pcci.initialDataSize = 0;
        pcci.pInitialData = NULL;
        vkCreatePipelineCache(s.device, &pcci, NULL, &s.pipeCache);
    }
    s.pipeNewAt = -1.0;
}

void SavePipelineCache()
{
    s.pipeNewAt = -1.0;
    if (s.pipeCachePath.empty() || !s.pipeCache)
        return;
    size_t n = 0;
    if (vkGetPipelineCacheData(s.device, s.pipeCache, &n, NULL) != VK_SUCCESS || !n)
        return;
    std::vector<uint8_t> data(n);
    if (vkGetPipelineCacheData(s.device, s.pipeCache, &n, data.data()) != VK_SUCCESS)
        return;
    char suffix[32];
    snprintf(suffix, sizeof suffix, ".%lu.tmp", (unsigned long)SDL_GetCurrentThreadID());
    std::string tmp = s.pipeCachePath + suffix;
    FILE *f = fopen(tmp.c_str(), "wb");
    if (!f)
        return;
    bool ok = fwrite(data.data(), 1, n, f) == n;
    ok = fclose(f) == 0 && ok;
    if (ok) {
        remove(s.pipeCachePath.c_str());   // rename does not replace on Windows; a reader meanwhile finds no file
        ok = rename(tmp.c_str(), s.pipeCachePath.c_str()) == 0;
    }
    if (!ok)
        remove(tmp.c_str());
}

uint32_t MemoryType(uint32_t bits, VkMemoryPropertyFlags want)
{
    for (uint32_t i = 0; i < s.memProps.memoryTypeCount; i++)
        if ((bits & (1u << i)) && (s.memProps.memoryTypes[i].propertyFlags & want) == want)
            return i;
    return 0xFFFFFFFFu;
}

VkFormat VkFormatOf(Format f)
{
    switch (f) {
    case FMT_BGRA8: return VK_FORMAT_B8G8R8A8_UNORM;
    case FMT_BC1: return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
    case FMT_BC2: return VK_FORMAT_BC2_UNORM_BLOCK;
    case FMT_BC3: return VK_FORMAT_BC3_UNORM_BLOCK;
    case FMT_D16: return VK_FORMAT_D16_UNORM;
    case FMT_D24S8: return s.depthStencilFormat;
    case FMT_D32F: return VK_FORMAT_D32_SFLOAT;
    default: return VK_FORMAT_UNDEFINED;
    }
}

bool IsBlock(Format f) { return f == FMT_BC1 || f == FMT_BC2 || f == FMT_BC3; }

// ---- command recording ----
void BeginFrameIfNeeded();
Shader AddShaderModule(const std::string &name, VkShaderModule m);
void RecordPipeline(const PipelineState &ps, VkFormat cf, VkFormat df, bool stencil);
void PrewarmPipelines();

void EndRenderingIfActive()
{
    if (!s.rendering)
        return;
    Frame &f = s.frames[s.frameIndex];
    if (s.openQuery >= 0 && f.queryBegun[s.openQuery] && !s.openQueryEnded) {
        vkCmdEndQuery(f.cmd, f.queries, (uint32_t)s.openQuery);   // a query cannot span rendering instances
        s.openQueryEnded = true;
    }
    s.endRendering(f.cmd);
    s.rendering = false;
    VkMemoryBarrier mb = {VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    mb.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT |
                       VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                       VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    vkCmdPipelineBarrier(f.cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                                    VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                         VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
}

void FullBarrier(VkCommandBuffer cmd)
{
    VkMemoryBarrier mb = {VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    mb.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
    mb.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &mb, 0,
                         NULL, 0, NULL);
}

const VkDeviceSize kMemBlockSize = 64ull << 20;

// A range of a shared block for an image (MemBlock): false if it should have its own allocation (too big, the
// blocks off with $B3_VK_SUBALLOC=0, or no new block could be allocated).
bool ImageMemAlloc(const VkMemoryRequirements &req, uint32_t type, Image &im)
{
    static bool s_off = getenv("B3_VK_SUBALLOC") && *getenv("B3_VK_SUBALLOC") == '0';
    if (s_off || req.size > kMemBlockSize / 4 || type == 0xFFFFFFFFu)
        return false;
    VkDeviceSize align = req.alignment ? req.alignment : 1;
    for (int pass = 0; pass < 2; pass++) {
        for (size_t b = 0; b < s.memBlocks.size(); b++) {
            MemBlock &mb = s.memBlocks[b];
            if (mb.type != type)
                continue;
            for (size_t i = 0; i < mb.free.size(); i++) {
                VkDeviceSize off = mb.free[i].first, len = mb.free[i].second;
                VkDeviceSize at = (off + align - 1) / align * align;
                if (at + req.size > off + len)
                    continue;
                VkDeviceSize tail = off + len - (at + req.size);
                mb.free.erase(mb.free.begin() + i);
                if (tail)
                    mb.free.insert(mb.free.begin() + i, {at + req.size, tail});
                if (at > off)
                    mb.free.insert(mb.free.begin() + i, {off, at - off});
                im.block = (uint32_t)b + 1;
                im.memOffset = at;
                im.memSize = req.size;
                return true;
            }
        }
        if (pass)
            break;
        MemBlock nb = {};
        VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = kMemBlockSize;
        ai.memoryTypeIndex = type;
        if (vkAllocateMemory(s.device, &ai, NULL, &nb.memory) != VK_SUCCESS)
            return false;
        nb.type = type;
        nb.size = kMemBlockSize;
        nb.free.push_back({0, kMemBlockSize});
        s.memBlocks.push_back(nb);
    }
    return false;
}

void ImageMemFree(Image &im)
{
    if (!im.block || im.block > s.memBlocks.size())
        return;
    auto &fr = s.memBlocks[im.block - 1].free;
    VkDeviceSize off = im.memOffset, len = im.memSize;
    size_t i = 0;
    while (i < fr.size() && fr[i].first < off)
        i++;
    fr.insert(fr.begin() + i, {off, len});
    if (i + 1 < fr.size() && fr[i].first + fr[i].second == fr[i + 1].first) {   // merge with the next range
        fr[i].second += fr[i + 1].second;
        fr.erase(fr.begin() + i + 1);
    }
    if (i > 0 && fr[i - 1].first + fr[i - 1].second == fr[i].first) {          // and with the previous one
        fr[i - 1].second += fr[i].second;
        fr.erase(fr.begin() + i);
    }
    im.block = 0;
}

void DestroyImageNow(Image &im)
{
    if (im.sampledView) vkDestroyImageView(s.device, im.sampledView, NULL);
    if (im.attachView) vkDestroyImageView(s.device, im.attachView, NULL);
    if (im.image) vkDestroyImage(s.device, im.image, NULL);
    if (im.memory) vkFreeMemory(s.device, im.memory, NULL);
    ImageMemFree(im);
    im = Image();
}

void ResetFrameResources(Frame &f)
{
    for (VkDescriptorPool p : f.descPools)
        vkResetDescriptorPool(s.device, p, 0);
    f.descPoolUsed = 0;
    f.descSetsUsed = 0;
    f.ringOffset = 0;
    for (Image &im : f.deadImages)
        DestroyImageNow(im);
    f.deadImages.clear();
}

void BeginFrameIfNeeded()
{
    if (s.recording)
        return;
    Frame &f = s.frames[s.frameIndex];
    Check(vkWaitForFences(s.device, 1, &f.fence, VK_TRUE, 10ull * 1000 * 1000 * 1000), "vkWaitForFences");
    Check(vkResetFences(s.device, 1, &f.fence), "vkResetFences");
    Check(vkResetCommandPool(s.device, f.pool, 0), "vkResetCommandPool");
    ResetFrameResources(f);
    // the queries this frame slot recorded last time are complete (fence): keep their results by gfx slot
    for (uint32_t i = 0; i < f.numQueries; i++) {
        uint64_t v = 0;
        if (f.queryBegun[i] &&
            vkGetQueryPoolResults(s.device, f.queries, i, 1, sizeof v, &v, sizeof v, VK_QUERY_RESULT_64_BIT) != VK_SUCCESS)
            v = 0;
        s.queryResults[f.querySlot[i]] = v;
        s.queryReady[f.querySlot[i]] = 1;
    }
    f.numQueries = 0;
    if (s.openQuery >= 0)
        s.openQuery = -1;   // left open across a submit: its draws were ended with the rendering
    VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    Check(vkBeginCommandBuffer(f.cmd, &bi), "vkBeginCommandBuffer");
    vkCmdResetQueryPool(f.cmd, f.queries, 0, kMaxQueries);
    if (f.timestamps && !s.midFrame) {
        if (f.tsPending) {
            uint64_t ts[2] = {};
            if (vkGetQueryPoolResults(s.device, f.timestamps, 0, 2, sizeof ts, ts, sizeof ts[0],
                                      VK_QUERY_RESULT_64_BIT) == VK_SUCCESS && ts[1] >= ts[0])
                PerfGpuFrame((double)(ts[1] - ts[0]) * s.props.limits.timestampPeriod * 1e-6);
            f.tsPending = false;
        }
        vkCmdResetQueryPool(f.cmd, f.timestamps, 0, 2);
        vkCmdWriteTimestamp(f.cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, f.timestamps, 0);
        s.tsStarted = true;
    }
    s.recording = true;
}

// Submits what was recorded so far, waits for it, and starts recording again (ring overflow, read-backs).
void SubmitAndWait()
{
    if (!s.recording)
        return;
    EndRenderingIfActive();
    Frame &f = s.frames[s.frameIndex];
    Check(vkEndCommandBuffer(f.cmd), "vkEndCommandBuffer");
    VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers = &f.cmd;
    Check(vkQueueSubmit(s.queue, 1, &si, f.fence), "vkQueueSubmit");
    s.recording = false;
    s.midFrame = true;   // the frame goes on: its start timestamp stays
    BeginFrameIfNeeded();
    s.midFrame = false;
}

// Ring space for this frame; submits and waits when the ring is full.
VkDeviceSize RingAlloc(VkDeviceSize bytes, VkDeviceSize align, uint8_t **ptr)
{
    BeginFrameIfNeeded();
    Frame *f = &s.frames[s.frameIndex];
    VkDeviceSize off = (f->ringOffset + align - 1) & ~(align - 1);
    if (off + bytes > kRingBytes) {
        if (bytes > kRingBytes) {
            fprintf(stderr, "deburn3: vulkan: %llu bytes do not fit the upload ring\n", (unsigned long long)bytes);
            abort();
        }
        SubmitAndWait();
        f = &s.frames[s.frameIndex];
        off = 0;
    }
    f->ringOffset = off + bytes;
    *ptr = f->ringPtr + off;
    return off;
}

// Makes sure `bytes` (plus alignment slack) fit without a flush, so offsets taken for one draw stay valid.
void RingEnsure(VkDeviceSize bytes)
{
    BeginFrameIfNeeded();
    if (s.frames[s.frameIndex].ringOffset + bytes > kRingBytes)
        SubmitAndWait();
}

VkDescriptorSet AllocSet()
{
    Frame &f = s.frames[s.frameIndex];
    if (f.descPoolUsed >= f.descPools.size() || f.descSetsUsed >= kSetsPerPool) {
        if (f.descSetsUsed >= kSetsPerPool)
            f.descPoolUsed++;
        f.descSetsUsed = 0;
        if (f.descPoolUsed >= f.descPools.size()) {
            VkDescriptorPoolSize sizes[3] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2 * kSetsPerPool},
                                             {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 4 * kSetsPerPool},
                                             {VK_DESCRIPTOR_TYPE_SAMPLER, 4 * kSetsPerPool}};
            VkDescriptorPoolCreateInfo pi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
            pi.maxSets = kSetsPerPool;
            pi.poolSizeCount = 3;
            pi.pPoolSizes = sizes;
            VkDescriptorPool p;
            Check(vkCreateDescriptorPool(s.device, &pi, NULL, &p), "vkCreateDescriptorPool");
            f.descPools.push_back(p);
        }
    }
    VkDescriptorSetAllocateInfo ai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    ai.descriptorPool = f.descPools[f.descPoolUsed];
    ai.descriptorSetCount = 1;
    ai.pSetLayouts = &s.setLayout;
    VkDescriptorSet set;
    Check(vkAllocateDescriptorSets(s.device, &ai, &set), "vkAllocateDescriptorSets");
    f.descSetsUsed++;
    return set;
}

// ---- images ----
Texture CreateTextureImpl(const TextureDesc &d);

void Transition(VkCommandBuffer cmd, VkImage image, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to,
                VkAccessFlags srcAccess, VkAccessFlags dstAccess)
{
    VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.srcAccessMask = srcAccess;
    b.dstAccessMask = dstAccess;
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange = {aspect, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, NULL, 0,
                         NULL, 1, &b);
}

Texture CreateTextureImpl(const TextureDesc &dIn)
{
    // render targets and depth buffers at the internal resolution (gfx.h RenderScaleX); desc keeps the image's own size
    TextureDesc d = dIn;
    if ((d.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) && !(d.flags & TEX_NOSCALE)) {
        d.width = ScaledW(d.width);
        d.height = ScaledH(d.height);
    }
    Image im = Image();
    im.base = dIn;
    im.desc = d;
    if (!im.desc.levels)
        im.desc.levels = 1;
    im.format = VkFormatOf(d.format);
    if (im.format == VK_FORMAT_UNDEFINED || !d.width || !d.height)
        return 0;
    bool depth = (d.flags & TEX_DEPTH) != 0;
    im.aspect = !depth ? VK_IMAGE_ASPECT_COLOR_BIT
                : (im.format == VK_FORMAT_D16_UNORM || im.format == VK_FORMAT_D32_SFLOAT)
                    ? VK_IMAGE_ASPECT_DEPTH_BIT
                    : VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    bool cube = (d.flags & TEX_CUBE) != 0;
    VkImageCreateInfo ci = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.flags = cube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0;
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = im.format;
    ci.extent = {d.width, d.height, 1};
    if (cube && d.width != d.height)
        ci.extent.height = d.width;
    ci.mipLevels = im.desc.levels;
    ci.arrayLayers = cube ? 6 : 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if (d.flags & TEX_RENDER_TARGET)
        ci.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (depth)
        ci.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(s.device, &ci, NULL, &im.image) != VK_SUCCESS) {
        fprintf(stderr, "deburn3: vulkan: cannot create a %ux%u image (format %d)\n", d.width, d.height, (int)im.format);
        return 0;
    }
    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(s.device, im.image, &req);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = MemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    // textures share 64 MB blocks (MemBlock); render targets and depth buffers keep their own allocations
    if ((d.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) || !ImageMemAlloc(req, ai.memoryTypeIndex, im))
        Check(vkAllocateMemory(s.device, &ai, NULL, &im.memory), "vkAllocateMemory (image)");
    if (im.block)
        Check(vkBindImageMemory(s.device, im.image, s.memBlocks[im.block - 1].memory, im.memOffset),
              "vkBindImageMemory");
    else
        Check(vkBindImageMemory(s.device, im.image, im.memory, 0), "vkBindImageMemory");
    VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = im.image;
    vi.viewType = cube ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_2D;
    vi.format = im.format;
    vi.subresourceRange = {depth ? (VkImageAspectFlags)VK_IMAGE_ASPECT_DEPTH_BIT : (VkImageAspectFlags)VK_IMAGE_ASPECT_COLOR_BIT,
                           0, im.desc.levels, 0, cube ? 6u : 1u};
    Check(vkCreateImageView(s.device, &vi, NULL, &im.sampledView), "vkCreateImageView");
    if (d.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) {
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.subresourceRange = {im.aspect, 0, 1, 0, 1};
        Check(vkCreateImageView(s.device, &vi, NULL, &im.attachView), "vkCreateImageView (attachment)");
    }
    im.live = true;
    // to GENERAL, cleared (render targets start black / depth 1, as fresh memory would be sampled as garbage)
    BeginFrameIfNeeded();
    EndRenderingIfActive();
    VkCommandBuffer cmd = s.frames[s.frameIndex].cmd;
    Transition(cmd, im.image, im.aspect, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, 0,
               VK_ACCESS_TRANSFER_WRITE_BIT);
    VkImageSubresourceRange all = {im.aspect, 0, im.desc.levels, 0, cube ? 6u : 1u};
    if (depth) {
        VkClearDepthStencilValue v = {1.0f, 0};
        vkCmdClearDepthStencilImage(cmd, im.image, VK_IMAGE_LAYOUT_GENERAL, &v, 1, &all);
    } else if (!IsBlock(d.format)) {
        VkClearColorValue v = {{0, 0, 0, 0}};
        vkCmdClearColorImage(cmd, im.image, VK_IMAGE_LAYOUT_GENERAL, &v, 1, &all);
    }
    FullBarrier(cmd);
    uint32_t h;
    if (!s.freeImages.empty()) {
        h = s.freeImages.back();
        s.freeImages.pop_back();
        s.images[h] = im;
    } else {
        h = (uint32_t)s.images.size();
        s.images.push_back(im);
    }
    return h;
}

Image *Get(Texture t) { return t && t < s.images.size() && s.images[t].live ? &s.images[t] : NULL; }

// ---- swapchain ----
void DestroySwapchain()
{
    for (VkSemaphore sem : s.swapPresentSem)
        vkDestroySemaphore(s.device, sem, NULL);
    s.swapPresentSem.clear();
    if (s.swapchain)
        vkDestroySwapchainKHR(s.device, s.swapchain, NULL);
    s.swapchain = VK_NULL_HANDLE;
    s.swapImages.clear();
}

bool CreateSwapchain()
{
    vkDeviceWaitIdle(s.device);
    VkSurfaceCapabilitiesKHR caps;
    Check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(s.phys, s.surface, &caps), "surface capabilities");
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(s.window, &w, &h);
    VkExtent2D ext = caps.currentExtent;
    if (ext.width == 0xFFFFFFFFu) {
        ext.width = (uint32_t)w;
        ext.height = (uint32_t)h;
    }
    if (!ext.width || !ext.height)
        return false;   // minimised
    VkSwapchainKHR old = s.swapchain;
    for (VkSemaphore sem : s.swapPresentSem)
        vkDestroySemaphore(s.device, sem, NULL);
    s.swapPresentSem.clear();
    VkSwapchainCreateInfoKHR ci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    ci.surface = s.surface;
    ci.minImageCount = caps.minImageCount + 1;
    if (caps.maxImageCount && ci.minImageCount > caps.maxImageCount)
        ci.minImageCount = caps.maxImageCount;
    ci.imageFormat = s.swapFormat;
    ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    ci.imageExtent = ext;
    ci.imageArrayLayers = 1;
    ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.preTransform = caps.currentTransform;
    ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    ci.presentMode = s.presentMode;
    ci.clipped = VK_TRUE;
    ci.oldSwapchain = old;
    Check(vkCreateSwapchainKHR(s.device, &ci, NULL, &s.swapchain), "vkCreateSwapchainKHR");
    if (old)
        vkDestroySwapchainKHR(s.device, old, NULL);
    uint32_t n = 0;
    vkGetSwapchainImagesKHR(s.device, s.swapchain, &n, NULL);
    s.swapImages.resize(n);
    vkGetSwapchainImagesKHR(s.device, s.swapchain, &n, s.swapImages.data());
    s.swapPresentSem.resize(n);
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    for (auto &sem : s.swapPresentSem)
        Check(vkCreateSemaphore(s.device, &si, NULL, &sem), "vkCreateSemaphore");
    s.swapExtent = ext;
    s.swapDirty = false;
    return true;
}

// VSync on: FIFO (always there); off: immediate, else mailbox, else FIFO
VkPresentModeKHR PresentModeFor(bool vsync)
{
    VkPresentModeKHR mode = VK_PRESENT_MODE_FIFO_KHR;
    if (vsync)
        return mode;
    uint32_t npm = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(s.phys, s.surface, &npm, NULL);
    std::vector<VkPresentModeKHR> pm(npm);
    vkGetPhysicalDeviceSurfacePresentModesKHR(s.phys, s.surface, &npm, pm.data());
    for (auto m : pm)
        if (m == VK_PRESENT_MODE_IMMEDIATE_KHR || (m == VK_PRESENT_MODE_MAILBOX_KHR && mode == VK_PRESENT_MODE_FIFO_KHR))
            mode = m;
    return mode;
}

// ---- init ----
bool InitImpl(const InitDesc &desc)
{
    // the size gfx::Init asks for (the resolution setting, or twice the game's height at the shape the picture is
    // shown at); PortWindowCreate clamps it to the desktop
    int winH = desc.windowH ? (int)desc.windowH : (int)desc.height * 2;
    int winW = desc.windowW ? (int)desc.windowW : (int)((float)winH * DisplayAspect() + 0.5f);
    s.window = PortWindowCreate(desc.title, winW, winH, SDL_WINDOW_VULKAN);
    if (!s.window)
        return false;
    PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)SDL_Vulkan_GetVkGetInstanceProcAddr();
    if (!gipa) {
        fprintf(stderr, "deburn3: vulkan: no loader (%s)\n", SDL_GetError());
        return false;
    }
    volkInitializeCustom(gipa);
    uint32_t loaderVersion = volkGetInstanceVersion();
    Uint32 nExt = 0;
    const char *const *sdlExt = SDL_Vulkan_GetInstanceExtensions(&nExt);
    std::vector<const char *> exts(sdlExt, sdlExt + nExt);
    VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "deburn3";
    app.apiVersion = loaderVersion >= VK_API_VERSION_1_3 ? VK_API_VERSION_1_3 : VK_API_VERSION_1_2;
    VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = (uint32_t)exts.size();
    ici.ppEnabledExtensionNames = exts.data();
    const char *layer = "VK_LAYER_KHRONOS_validation";
    if (getenv("B3_VK_VALIDATION")) {
        ici.enabledLayerCount = 1;
        ici.ppEnabledLayerNames = &layer;
    }
    VkResult r = vkCreateInstance(&ici, NULL, &s.instance);
    if (r != VK_SUCCESS) {
        fprintf(stderr, "deburn3: vulkan: vkCreateInstance failed (%d)\n", (int)r);
        return false;
    }
    volkLoadInstance(s.instance);
    if (!SDL_Vulkan_CreateSurface(s.window, s.instance, NULL, &s.surface)) {
        fprintf(stderr, "deburn3: vulkan: SDL_Vulkan_CreateSurface: %s\n", SDL_GetError());
        return false;
    }
    uint32_t nPhys = 0;
    vkEnumeratePhysicalDevices(s.instance, &nPhys, NULL);
    std::vector<VkPhysicalDevice> phys(nPhys);
    vkEnumeratePhysicalDevices(s.instance, &nPhys, phys.data());
    bool useKhrRendering = false;
    for (int pass = 0; pass < 2 && !s.phys; pass++) {
        for (VkPhysicalDevice p : phys) {
            VkPhysicalDeviceProperties pr;
            vkGetPhysicalDeviceProperties(p, &pr);
            if (pass == 0 && pr.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU &&
                pr.deviceType != VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
                continue;
            uint32_t nq = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(p, &nq, NULL);
            std::vector<VkQueueFamilyProperties> qf(nq);
            vkGetPhysicalDeviceQueueFamilyProperties(p, &nq, qf.data());
            for (uint32_t i = 0; i < nq; i++) {
                VkBool32 present = VK_FALSE;
                vkGetPhysicalDeviceSurfaceSupportKHR(p, i, s.surface, &present);
                if ((qf[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present) {
                    bool ok = pr.apiVersion >= VK_API_VERSION_1_3 && app.apiVersion >= VK_API_VERSION_1_3;
                    if (!ok) {
                        uint32_t ne = 0;
                        vkEnumerateDeviceExtensionProperties(p, NULL, &ne, NULL);
                        std::vector<VkExtensionProperties> ep(ne);
                        vkEnumerateDeviceExtensionProperties(p, NULL, &ne, ep.data());
                        for (auto &e : ep)
                            if (!strcmp(e.extensionName, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME))
                                ok = useKhrRendering = true;
                    }
                    if (ok) {
                        s.phys = p;
                        s.queueFamily = i;
                        s.props = pr;
                        break;
                    }
                }
            }
            if (s.phys)
                break;
        }
    }
    if (!s.phys) {
        fprintf(stderr, "deburn3: vulkan: no device with graphics + present and dynamic rendering\n");
        return false;
    }
    vkGetPhysicalDeviceMemoryProperties(s.phys, &s.memProps);
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = s.queueFamily;
    qci.queueCount = 1;
    qci.pQueuePriorities = &prio;
    std::vector<const char *> dext = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkPhysicalDeviceVulkan13Features f13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceDynamicRenderingFeaturesKHR fdr = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR};
    VkPhysicalDeviceFeatures2 feat = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    VkPhysicalDeviceFeatures supported;
    vkGetPhysicalDeviceFeatures(s.phys, &supported);
    feat.features.samplerAnisotropy = supported.samplerAnisotropy;
    s.anisotropySupported = supported.samplerAnisotropy != VK_FALSE;
    feat.features.textureCompressionBC = supported.textureCompressionBC;
    feat.features.fillModeNonSolid = supported.fillModeNonSolid;
    feat.features.occlusionQueryPrecise = supported.occlusionQueryPrecise;   // the Xbox's tests count samples
    s.queriesPrecise = supported.occlusionQueryPrecise != VK_FALSE;
    if (useKhrRendering) {
        dext.push_back(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME);
        fdr.dynamicRendering = VK_TRUE;
        feat.pNext = &fdr;
    } else {
        f13.dynamicRendering = VK_TRUE;
        feat.pNext = &f13;
    }
    VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.pNext = &feat;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = (uint32_t)dext.size();
    dci.ppEnabledExtensionNames = dext.data();
    r = vkCreateDevice(s.phys, &dci, NULL, &s.device);
    if (r != VK_SUCCESS) {
        fprintf(stderr, "deburn3: vulkan: vkCreateDevice failed (%d)\n", (int)r);
        return false;
    }
    volkLoadDevice(s.device);
    s.beginRendering = useKhrRendering ? vkCmdBeginRenderingKHR : vkCmdBeginRendering;
    s.endRendering = useKhrRendering ? vkCmdEndRenderingKHR : vkCmdEndRendering;
    vkGetDeviceQueue(s.device, s.queueFamily, 0, &s.queue);
    fprintf(stderr, "deburn3: vulkan: %s (api %u.%u.%u%s), BC %s\n", s.props.deviceName,
            VK_API_VERSION_MAJOR(s.props.apiVersion), VK_API_VERSION_MINOR(s.props.apiVersion),
            VK_API_VERSION_PATCH(s.props.apiVersion), useKhrRendering ? ", KHR dynamic rendering" : "",
            supported.textureCompressionBC ? "yes" : "NO");

    VkFormatProperties fp;
    vkGetPhysicalDeviceFormatProperties(s.phys, VK_FORMAT_D24_UNORM_S8_UINT, &fp);
    s.depthStencilFormat = (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
                               ? VK_FORMAT_D24_UNORM_S8_UINT : VK_FORMAT_D32_SFLOAT_S8_UINT;

    // swapchain
    uint32_t nf = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(s.phys, s.surface, &nf, NULL);
    std::vector<VkSurfaceFormatKHR> sf(nf);
    vkGetPhysicalDeviceSurfaceFormatsKHR(s.phys, s.surface, &nf, sf.data());
    s.swapFormat = sf.empty() ? VK_FORMAT_B8G8R8A8_UNORM : sf[0].format;
    for (auto &f : sf)
        if (f.format == VK_FORMAT_B8G8R8A8_UNORM && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            s.swapFormat = f.format;
    s.presentMode = PresentModeFor(PortSettingsGet().vsync);   // deburn3.ini vsync / $B3_VSYNC
    CreateSwapchain();

    // frames
    for (Frame &f : s.frames) {
        VkCommandPoolCreateInfo pci = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pci.queueFamilyIndex = s.queueFamily;
        Check(vkCreateCommandPool(s.device, &pci, NULL, &f.pool), "vkCreateCommandPool");
        VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = f.pool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1;
        Check(vkAllocateCommandBuffers(s.device, &cai, &f.cmd), "vkAllocateCommandBuffers");
        VkFenceCreateInfo fci = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        Check(vkCreateFence(s.device, &fci, NULL, &f.fence), "vkCreateFence");
        VkSemaphoreCreateInfo sci = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        Check(vkCreateSemaphore(s.device, &sci, NULL, &f.acquired), "vkCreateSemaphore");
        VkBufferCreateInfo bci = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bci.size = kRingBytes;
        bci.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
                    VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        Check(vkCreateBuffer(s.device, &bci, NULL, &f.ring), "vkCreateBuffer (ring)");
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(s.device, f.ring, &req);
        VkMemoryAllocateInfo mai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        mai.allocationSize = req.size;
        mai.memoryTypeIndex = MemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                                                 VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        Check(vkAllocateMemory(s.device, &mai, NULL, &f.ringMemory), "vkAllocateMemory (ring)");
        Check(vkBindBufferMemory(s.device, f.ring, f.ringMemory, 0), "vkBindBufferMemory");
        Check(vkMapMemory(s.device, f.ringMemory, 0, kRingBytes, 0, (void **)&f.ringPtr), "vkMapMemory");
        VkQueryPoolCreateInfo qpci = {VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qpci.queryType = VK_QUERY_TYPE_OCCLUSION;
        qpci.queryCount = kMaxQueries;
        Check(vkCreateQueryPool(s.device, &qpci, NULL, &f.queries), "vkCreateQueryPool");
        f.numQueries = 0;
        if (PerfEnabled() && s.props.limits.timestampPeriod > 0.0f) {
            VkQueryPoolCreateInfo tpci = {VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
            tpci.queryType = VK_QUERY_TYPE_TIMESTAMP;
            tpci.queryCount = 2;
            if (vkCreateQueryPool(s.device, &tpci, NULL, &f.timestamps) != VK_SUCCESS)
                f.timestamps = VK_NULL_HANDLE;
        }
    }
    s.openQuery = -1;
    VkCommandPoolCreateInfo opci = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    opci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    opci.queueFamilyIndex = s.queueFamily;
    Check(vkCreateCommandPool(s.device, &opci, NULL, &s.oneShotPool), "vkCreateCommandPool");

    // one descriptor-set layout for every pipeline
    VkDescriptorSetLayoutBinding b[10] = {};
    for (uint32_t i = 0; i < 10; i++) {
        b[i].binding = i;
        b[i].descriptorCount = 1;
        b[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        b[i].descriptorType = i < 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER
                              : i < 6 ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE : VK_DESCRIPTOR_TYPE_SAMPLER;
    }
    VkDescriptorSetLayoutCreateInfo lci = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    lci.bindingCount = 10;
    lci.pBindings = b;
    Check(vkCreateDescriptorSetLayout(s.device, &lci, NULL, &s.setLayout), "vkCreateDescriptorSetLayout");
    VkPipelineLayoutCreateInfo plci = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    plci.setLayoutCount = 1;
    plci.pSetLayouts = &s.setLayout;
    Check(vkCreatePipelineLayout(s.device, &plci, NULL, &s.pipeLayout), "vkCreatePipelineLayout");
    LoadPipelineCache();

    s.images.resize(1);    // handle 0 = none
    s.shaders.resize(1);
    s.shaderNames.resize(1);
    TextureDesc bb = {desc.width, desc.height, 1, FMT_BGRA8, TEX_SAMPLED | TEX_RENDER_TARGET};
    s.backBuffer = CreateTextureImpl(bb);
    TextureDesc w = {1, 1, 1, FMT_BGRA8, TEX_SAMPLED};
    s.white2D = CreateTextureImpl(w);
    w.flags |= TEX_CUBE;
    s.whiteCube = CreateTextureImpl(w);
    uint32_t white[6] = {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu};
    UploadImpl(s.white2D, 0, 0, white, 4);
    for (uint32_t f = 0; f < 6; f++)
        UploadImpl(s.whiteCube, 0, f, white, 4);
    s.rtColor = s.backBuffer;
    PrewarmPipelines();
    return true;
}

} // namespace

void UploadImpl(Texture t, uint32_t level, uint32_t layer, const void *data, uint32_t rowBytes)
{
    Image *im = Get(t);
    if (!im || level >= im->desc.levels)
        return;
    uint32_t w = im->desc.width >> level, h = im->desc.height >> level;
    if (im->desc.flags & TEX_CUBE)
        h = w;
    if (!w) w = 1;
    if (!h) h = 1;
    uint32_t rows = IsBlock(im->desc.format) ? (h + 3) / 4 : h;
    VkDeviceSize bytes = (VkDeviceSize)rowBytes * rows;
    uint8_t *dst;
    VkDeviceSize off = RingAlloc(bytes, 16, &dst);
    memcpy(dst, data, (size_t)bytes);
    EndRenderingIfActive();
    VkCommandBuffer cmd = s.frames[s.frameIndex].cmd;
    VkBufferImageCopy c = {};
    c.bufferOffset = off;
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, layer, 1};
    c.imageExtent = {w, h, 1};
    vkCmdCopyBufferToImage(cmd, s.frames[s.frameIndex].ring, im->image, VK_IMAGE_LAYOUT_GENERAL, 1, &c);
    FullBarrier(cmd);
}

namespace {

void ShutdownImpl()
{
    if (s.device) {
        vkDeviceWaitIdle(s.device);
        if (s.pipeNewAt >= 0.0)
            SavePipelineCache();
    }
}

void DestroyTextureImpl(Texture t)
{
    Image *im = Get(t);
    if (!im || t == s.backBuffer)
        return;
    if (s.rtColor == t) s.rtColor = 0;
    if (s.rtDepth == t) s.rtDepth = 0;
    if (s.renderingColor == t || s.renderingDepth == t)
        EndRenderingIfActive();
    BeginFrameIfNeeded();
    s.frames[s.frameIndex].deadImages.push_back(*im);
    *im = Image();
    s.freeImages.push_back(t);
}

Texture BackBufferImpl() { return s.backBuffer; }

Shader CreateShaderImpl(ShaderStage stage, const char *hlsl)
{
    std::string name = ShaderCacheName(stage, hlsl, true);
    auto known = s.shaderByName.find(name);
    if (known != s.shaderByName.end())
        return known->second;
    std::vector<uint8_t> spv;
    if (!CompileHlsl(stage, hlsl, true, spv))
        return 0;
    VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = spv.size();
    ci.pCode = (const uint32_t *)spv.data();
    VkShaderModule m;
    if (vkCreateShaderModule(s.device, &ci, NULL, &m) != VK_SUCCESS)
        return 0;
    return AddShaderModule(name, m);
}

void SetRenderTargetImpl(Texture color, Texture depth)
{
    s.rtColor = color;
    s.rtDepth = depth;
}

// Begins rendering into the requested targets if that is not what is active.
bool EnsureRendering()
{
    BeginFrameIfNeeded();
    Image *c = Get(s.rtColor), *d = Get(s.rtDepth);
    if (!c && !d)
        return false;
    if (s.rendering && s.renderingColor == s.rtColor && s.renderingDepth == s.rtDepth)
        return true;
    EndRenderingIfActive();
    uint32_t w = c ? c->desc.width : d->desc.width, h = c ? c->desc.height : d->desc.height;
    if (c && d) {
        if (d->desc.width < w) w = d->desc.width;
        if (d->desc.height < h) h = d->desc.height;
    }
    VkRenderingAttachmentInfo ca = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = c ? c->attachView : VK_NULL_HANDLE;
    ca.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingAttachmentInfo da = ca;
    da.imageView = d ? d->attachView : VK_NULL_HANDLE;
    VkRenderingInfo ri = {VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {w, h}};
    ri.layerCount = 1;
    ri.colorAttachmentCount = c ? 1 : 0;
    ri.pColorAttachments = c ? &ca : NULL;
    if (d) {
        ri.pDepthAttachment = &da;
        if (d->aspect & VK_IMAGE_ASPECT_STENCIL_BIT)
            ri.pStencilAttachment = &da;
    }
    s.beginRendering(s.frames[s.frameIndex].cmd, &ri);
    s.rendering = true;
    s.renderingColor = s.rtColor;
    s.renderingDepth = s.rtDepth;
    return true;
}

void TargetSize(uint32_t *w, uint32_t *h)
{
    Image *c = Get(s.renderingColor), *d = Get(s.renderingDepth);
    *w = c ? c->desc.width : d->desc.width;
    *h = c ? c->desc.height : d->desc.height;
    if (c && d) {
        if (d->desc.width < *w) *w = d->desc.width;
        if (d->desc.height < *h) *h = d->desc.height;
    }
}

// `r` is in the game's pixels; the result in the image's (gfx.h RenderScaleX: each edge scaled and rounded, so
// adjacent rectangles stay adjacent).
bool ClipRect(const Rect &r, VkRect2D *out)
{
    uint32_t w, h;
    TargetSize(&w, &h);
    float kx = RenderScaleX(), ky = RenderScaleY();
    int32_t rx0 = r.x, ry0 = r.y, rx1 = r.x + r.w, ry1 = r.y + r.h;
    if (kx != 1.0f || ky != 1.0f) {
        rx0 = (int32_t)floorf((float)rx0 * kx + 0.5f);
        ry0 = (int32_t)floorf((float)ry0 * ky + 0.5f);
        rx1 = (int32_t)floorf((float)rx1 * kx + 0.5f);
        ry1 = (int32_t)floorf((float)ry1 * ky + 0.5f);
    }
    int32_t x0 = rx0 < 0 ? 0 : rx0, y0 = ry0 < 0 ? 0 : ry0;
    int32_t x1 = rx1, y1 = ry1;
    if (x1 > (int32_t)w) x1 = (int32_t)w;
    if (y1 > (int32_t)h) y1 = (int32_t)h;
    if (x1 <= x0 || y1 <= y0)
        return false;
    out->offset = {x0, y0};
    out->extent = {(uint32_t)(x1 - x0), (uint32_t)(y1 - y0)};
    return true;
}

void ClearImpl(uint32_t flags, const Rect &rect, uint32_t argb, float depth, uint8_t stencil)
{
    if (!EnsureRendering())
        return;
    VkClearAttachment att[2];
    uint32_t n = 0;
    if ((flags & CLEAR_COLOR) && Get(s.renderingColor)) {
        att[n].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        att[n].colorAttachment = 0;
        att[n].clearValue.color = {{((argb >> 16) & 0xFF) / 255.0f, ((argb >> 8) & 0xFF) / 255.0f,
                                    (argb & 0xFF) / 255.0f, (argb >> 24) / 255.0f}};
        n++;
    }
    Image *d = Get(s.renderingDepth);
    if (d && (flags & (CLEAR_DEPTH | CLEAR_STENCIL))) {
        att[n].aspectMask = 0;
        if (flags & CLEAR_DEPTH)
            att[n].aspectMask |= VK_IMAGE_ASPECT_DEPTH_BIT;
        if ((flags & CLEAR_STENCIL) && (d->aspect & VK_IMAGE_ASPECT_STENCIL_BIT))
            att[n].aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
        att[n].colorAttachment = 0;
        att[n].clearValue.depthStencil = {depth, stencil};
        if (att[n].aspectMask)
            n++;
    }
    VkClearRect cr;
    if (!n || !ClipRect(rect, &cr.rect))
        return;
    cr.baseArrayLayer = 0;
    cr.layerCount = 1;
    vkCmdClearAttachments(s.frames[s.frameIndex].cmd, n, att, 1, &cr);
}

VkFormat VertexFormatOf(VertexFormat f)
{
    switch (f) {
    case VF_FLOAT1: return VK_FORMAT_R32_SFLOAT;
    case VF_FLOAT2: return VK_FORMAT_R32G32_SFLOAT;
    case VF_FLOAT3: return VK_FORMAT_R32G32B32_SFLOAT;
    case VF_FLOAT4: return VK_FORMAT_R32G32B32A32_SFLOAT;
    case VF_BGRA8_UNORM: return VK_FORMAT_B8G8R8A8_UNORM;
    case VF_SHORT1: return VK_FORMAT_R16_SSCALED;
    case VF_SHORT2: return VK_FORMAT_R16G16_SSCALED;
    case VF_SHORT3: return VK_FORMAT_R16G16B16_SSCALED;
    case VF_SHORT4: return VK_FORMAT_R16G16B16A16_SSCALED;
    case VF_SHORT1_NORM: return VK_FORMAT_R16_SNORM;
    case VF_SHORT2_NORM: return VK_FORMAT_R16G16_SNORM;
    case VF_SHORT3_NORM: return VK_FORMAT_R16G16B16_SNORM;
    case VF_SHORT4_NORM: return VK_FORMAT_R16G16B16A16_SNORM;
    case VF_UBYTE1_NORM: return VK_FORMAT_R8_UNORM;
    case VF_UBYTE2_NORM: return VK_FORMAT_R8G8_UNORM;
    case VF_UBYTE3_NORM: return VK_FORMAT_R8G8B8_UNORM;
    case VF_UBYTE4_NORM: return VK_FORMAT_R8G8B8A8_UNORM;
    case VF_UINT1: return VK_FORMAT_R32_UINT;
    default: return VK_FORMAT_UNDEFINED;
    }
}

// a 3-component 8/16-bit format the device cannot fetch -> its 4-component form
VkFormat SupportedVertexFormat(VkFormat f)
{
    static std::unordered_map<int, VkFormat> cache;
    auto it = cache.find((int)f);
    if (it != cache.end())
        return it->second;
    VkFormatProperties fp;
    vkGetPhysicalDeviceFormatProperties(s.phys, f, &fp);
    VkFormat out = f;
    if (!(fp.bufferFeatures & VK_FORMAT_FEATURE_VERTEX_BUFFER_BIT)) {
        switch (f) {
        case VK_FORMAT_R16G16B16_SSCALED: out = VK_FORMAT_R16G16B16A16_SSCALED; break;
        case VK_FORMAT_R16G16B16_SNORM: out = VK_FORMAT_R16G16B16A16_SNORM; break;
        case VK_FORMAT_R8G8B8_UNORM: out = VK_FORMAT_R8G8B8A8_UNORM; break;
        default: break;
        }
        fprintf(stderr, "deburn3: vulkan: vertex format %d not supported, fetching %d\n", (int)f, (int)out);
    }
    cache[(int)f] = out;
    return out;
}

const VkBlendFactor kBlend[] = {
    VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_SRC_COLOR, VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,
    VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_FACTOR_DST_ALPHA,
    VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA, VK_BLEND_FACTOR_DST_COLOR, VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR,
    VK_BLEND_FACTOR_SRC_ALPHA_SATURATE, VK_BLEND_FACTOR_CONSTANT_COLOR, VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR,
    VK_BLEND_FACTOR_CONSTANT_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA,
};
// alpha channel: colour factors on alpha are the alpha factors
const VkBlendFactor kBlendAlpha[] = {
    VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
    VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_FACTOR_DST_ALPHA,
    VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA, VK_BLEND_FACTOR_DST_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA,
    VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_CONSTANT_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA,
    VK_BLEND_FACTOR_CONSTANT_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA,
};
const VkBlendOp kBlendOp[] = {VK_BLEND_OP_ADD, VK_BLEND_OP_SUBTRACT, VK_BLEND_OP_REVERSE_SUBTRACT, VK_BLEND_OP_MIN,
                              VK_BLEND_OP_MAX};
const VkStencilOp kStencilOp[] = {VK_STENCIL_OP_KEEP, VK_STENCIL_OP_ZERO, VK_STENCIL_OP_REPLACE,
                                  VK_STENCIL_OP_INCREMENT_AND_CLAMP, VK_STENCIL_OP_DECREMENT_AND_CLAMP,
                                  VK_STENCIL_OP_INVERT, VK_STENCIL_OP_INCREMENT_AND_WRAP,
                                  VK_STENCIL_OP_DECREMENT_AND_WRAP};
const VkPrimitiveTopology kTopology[] = {VK_PRIMITIVE_TOPOLOGY_POINT_LIST, VK_PRIMITIVE_TOPOLOGY_LINE_LIST,
                                         VK_PRIMITIVE_TOPOLOGY_LINE_STRIP, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
                                         VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN};

std::string PipelineKey(const PipelineState &ps, VkFormat cf, VkFormat df)
{
    std::string key((const char *)&ps, sizeof ps);
    key.append((const char *)&cf, sizeof cf);
    key.append((const char *)&df, sizeof df);
    return key;
}

// A pipeline for `ps` drawing into colour format `cf` / depth format `df` (UNDEFINED = no such attachment; `stencil`:
// the depth image has a stencil aspect). Reads only s.shaders, the device and the pipeline cache (internally
// synchronised): the prewarm threads call it too (SupportedVertexFormat's answers resolved beforehand).
VkPipeline CreatePipeline(const PipelineState &ps, VkFormat cf, VkFormat df, bool stencil)
{
    bool c = cf != VK_FORMAT_UNDEFINED, d = df != VK_FORMAT_UNDEFINED;
    VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},
                                             {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
    st[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    st[0].module = s.shaders[ps.vs];
    st[0].pName = "main";
    st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    st[1].module = s.shaders[ps.ps];
    st[1].pName = "main";

    VkVertexInputBindingDescription binds[kMaxStreams];
    VkVertexInputAttributeDescription attrs[kMaxAttributes];
    uint32_t nb = 0, na = 0;
    bool used[kMaxStreams] = {};
    for (uint32_t i = 0; i < kMaxAttributes; i++) {
        const VertexAttribute &a = ps.attributes[i];
        VkVertexInputAttributeDescription &d2 = attrs[na++];
        d2.location = i;
        if (a.format == VF_NONE || a.stream >= kMaxStreams) {
            d2.binding = kMaxStreams - 1;
            d2.format = VK_FORMAT_R32G32B32A32_SFLOAT;
            d2.offset = i * 16;
            used[kMaxStreams - 1] = true;
        } else {
            d2.binding = a.stream;
            d2.format = SupportedVertexFormat(VertexFormatOf(a.format));
            d2.offset = a.offset;
            used[a.stream] = true;
        }
    }
    for (uint32_t b = 0; b < kMaxStreams; b++) {
        if (!used[b])
            continue;
        binds[nb].binding = b;
        binds[nb].stride = b == kMaxStreams - 1 ? 0 : ps.streamStride[b];
        binds[nb].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        nb++;
    }
    VkPipelineVertexInputStateCreateInfo vi = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vi.vertexBindingDescriptionCount = nb;
    vi.pVertexBindingDescriptions = binds;
    vi.vertexAttributeDescriptionCount = na;
    vi.pVertexAttributeDescriptions = attrs;
    VkPipelineInputAssemblyStateCreateInfo ia = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = kTopology[ps.topology];
    VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount = 1;
    vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = ps.cull == CULL_NONE ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT;
    rs.frontFace = ps.cull == CULL_CW ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    if (d) {
        ds.depthTestEnable = ps.depthTest;
        ds.depthWriteEnable = ps.depthWrite;
        ds.depthCompareOp = (VkCompareOp)ps.depthFunc;
        if (ps.stencilEnable && stencil) {
            ds.stencilTestEnable = VK_TRUE;
            VkStencilOpState so = {};
            so.failOp = kStencilOp[ps.stencilFail];
            so.depthFailOp = kStencilOp[ps.stencilDepthFail];
            so.passOp = kStencilOp[ps.stencilPass];
            so.compareOp = (VkCompareOp)ps.stencilFunc;
            so.compareMask = ps.stencilReadMask;
            so.writeMask = ps.stencilWriteMask;
            ds.front = ds.back = so;
        }
    }
    VkPipelineColorBlendAttachmentState cb = {};
    cb.blendEnable = ps.blendEnable;
    cb.srcColorBlendFactor = kBlend[ps.srcBlend];
    cb.dstColorBlendFactor = kBlend[ps.dstBlend];
    cb.colorBlendOp = kBlendOp[ps.blendOp];
    cb.srcAlphaBlendFactor = kBlendAlpha[ps.srcBlend];
    cb.dstAlphaBlendFactor = kBlendAlpha[ps.dstBlend];
    cb.alphaBlendOp = kBlendOp[ps.blendOp];
    cb.colorWriteMask = ps.colorWriteMask;
    VkPipelineColorBlendStateCreateInfo cbs = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cbs.attachmentCount = c ? 1 : 0;
    cbs.pAttachments = &cb;
    VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_BLEND_CONSTANTS,
                            VK_DYNAMIC_STATE_STENCIL_REFERENCE};
    VkPipelineDynamicStateCreateInfo dy = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dy.dynamicStateCount = 4;
    dy.pDynamicStates = dyn;
    VkPipelineRenderingCreateInfo pri = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    pri.colorAttachmentCount = c ? 1 : 0;
    pri.pColorAttachmentFormats = &cf;
    pri.depthAttachmentFormat = df;
    pri.stencilAttachmentFormat = d && stencil ? df : VK_FORMAT_UNDEFINED;
    VkGraphicsPipelineCreateInfo gci = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gci.pNext = &pri;
    gci.stageCount = 2;
    gci.pStages = st;
    gci.pVertexInputState = &vi;
    gci.pInputAssemblyState = &ia;
    gci.pViewportState = &vp;
    gci.pRasterizationState = &rs;
    gci.pMultisampleState = &ms;
    gci.pDepthStencilState = &ds;
    gci.pColorBlendState = &cbs;
    gci.pDynamicState = &dy;
    gci.layout = s.pipeLayout;
    VkPipeline p = VK_NULL_HANDLE;
    if (vkCreateGraphicsPipelines(s.device, s.pipeCache, 1, &gci, NULL, &p) != VK_SUCCESS) {
        fprintf(stderr, "deburn3: vulkan: pipeline creation failed\n");
        p = VK_NULL_HANDLE;
    }
    return p;
}

VkPipeline GetPipeline(const PipelineState &ps)
{
    Image *c = Get(s.renderingColor), *d = Get(s.renderingDepth);
    VkFormat cf = c ? c->format : VK_FORMAT_UNDEFINED, df = d ? d->format : VK_FORMAT_UNDEFINED;
    std::string key = PipelineKey(ps, cf, df);
    auto it = s.pipelines.find(key);
    if (it != s.pipelines.end())
        return it->second;
    if (ps.vs >= s.shaders.size() || ps.ps >= s.shaders.size() || !s.shaders[ps.vs] || !s.shaders[ps.ps])
        return VK_NULL_HANDLE;
    PerfScope perf(PERF_PIPELINE);   // gfx.h "frame trace"
    bool stencil = d && (d->aspect & VK_IMAGE_ASPECT_STENCIL_BIT);
    VkPipeline p = CreatePipeline(ps, cf, df, stencil);
    s.pipeNewAt = PerfNowMs();   // saved by PresentImpl once no new ones come for a while
    s.pipelines[key] = p;
    RecordPipeline(ps, cf, df, stencil);
    return p;
}

Shader AddShaderModule(const std::string &name, VkShaderModule m)
{
    s.shaders.push_back(m);
    s.shaderNames.push_back(name);
    Shader h = (Shader)(s.shaders.size() - 1);
    s.shaderByName[name] = h;
    return h;
}

// ---- the pipeline list and its prewarm (pc-port.md "Stutter between menus and 3D scenes") ----
// <cache>/vk_pipelist.txt: one line per pipeline any run created, `p1 <sizeof PipelineState> <vs> <ps> <colour
// format> <depth format> <stencil> <PipelineState in hex, shader handles 0>`, the shaders by their cache names
// (<name>.spv beside it). At start-up PrewarmPipelines creates every listed pipeline whose shaders are cached, on
// worker threads, before the first frame: after a driver update (the pipeline cache no longer applies) or with a new
// executable the scenes the game reaches later then cost nothing; with a valid pipeline cache this takes ~0.1 ms a
// pipeline. Appended by every run (lines are unique within a run; duplicates across runs are dropped when read);
// shaders a newer build no longer generates stay listed and are built in vain, so a new cache folder resets it.
// $B3_VK_PREWARM=0 turns the prewarm off (the list is still written).
std::string PipelineListPath() { return ShaderCacheDir() + "/vk_pipelist.txt"; }

void RecordPipeline(const PipelineState &psIn, VkFormat cf, VkFormat df, bool stencil)
{
    if (psIn.vs >= s.shaderNames.size() || psIn.ps >= s.shaderNames.size())
        return;
    PipelineState ps = psIn;
    ps.vs = ps.ps = 0;
    std::string line = "p1 " + std::to_string(sizeof ps) + " " + s.shaderNames[psIn.vs] + " " +
                       s.shaderNames[psIn.ps] + " " + std::to_string((int)cf) + " " + std::to_string((int)df) + " " +
                       (stencil ? "1 " : "0 ");
    static const char kHex[] = "0123456789abcdef";
    const uint8_t *b = (const uint8_t *)&ps;
    for (size_t i = 0; i < sizeof ps; i++) {
        line += kHex[b[i] >> 4];
        line += kHex[b[i] & 15];
    }
    if (s.pipeListed.count(line))
        return;
    s.pipeListed[line] = true;
    line += '\n';
    if (FILE *f = fopen(PipelineListPath().c_str(), "ab")) {   // one write per line: runs sharing a folder interleave
        fwrite(line.data(), 1, line.size(), f);                 // whole lines
        fclose(f);
    }
}

void PrewarmPipelines()
{
    const char *off = getenv("B3_VK_PREWARM");
    if (off && *off == '0')
        return;
    double t0 = PerfNowMs();
    struct Job {
        PipelineState ps;
        VkFormat cf, df;
        bool stencil;
        std::string key;
        VkPipeline p;
    };
    std::vector<Job> jobs;
    // the cache's own list, then the seed's (shadercache.h ShaderSeedDir: binaries looked up in the cache, then there)
    std::string dir = ShaderCacheDir(), seed = ShaderSeedDir();
    uint32_t newShaders = 0, seeded = 0;
    char buf[4096];
    for (int pass = 0; pass < 2; pass++) {
    FILE *f = fopen((pass == 0 ? PipelineListPath() : seed.empty() ? std::string() : seed + "/vk_pipelist.txt").c_str(),
                    "rb");
    if (!f)
        continue;
    while (fgets(buf, sizeof buf, f)) {
        char vs[64], psn[64], hex[2048];
        unsigned size = 0;
        int cf = 0, df = 0, st = 0;
        if (sscanf(buf, "p1 %u %63s %63s %d %d %d %2047s", &size, vs, psn, &cf, &df, &st, hex) != 7 ||
            size != sizeof(PipelineState) || strlen(hex) != 2 * sizeof(PipelineState))
            continue;
        std::string line(buf);
        while (!line.empty() && (line.back() == '\n' || line.back() == '\r'))
            line.pop_back();
        if (s.pipeListed.count(line))
            continue;
        s.pipeListed[line] = true;
        Shader h[2] = {0, 0};
        const char *names[2] = {vs, psn};
        for (int k = 0; k < 2; k++) {
            auto it = s.shaderByName.find(names[k]);
            if (it != s.shaderByName.end()) {
                h[k] = it->second;
                continue;
            }
            std::string path = dir + "/" + names[k] + ".spv";
            FILE *sf = fopen(path.c_str(), "rb");
            if (!sf && !seed.empty())
                sf = fopen((seed + "/" + names[k] + ".spv").c_str(), "rb");
            if (!sf)
                break;
            std::vector<uint8_t> spv;
            fseek(sf, 0, SEEK_END);
            long n = ftell(sf);
            fseek(sf, 0, SEEK_SET);
            if (n > 0 && (n & 3) == 0) {
                spv.resize((size_t)n);
                if (fread(spv.data(), 1, spv.size(), sf) != spv.size())
                    spv.clear();
            }
            fclose(sf);
            if (spv.empty())
                break;
            VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
            ci.codeSize = spv.size();
            ci.pCode = (const uint32_t *)spv.data();
            VkShaderModule m;
            if (vkCreateShaderModule(s.device, &ci, NULL, &m) != VK_SUCCESS)
                break;
            h[k] = AddShaderModule(names[k], m);
            newShaders++;
        }
        if (!h[0] || !h[1])
            continue;
        Job j;
        uint8_t *b = (uint8_t *)&j.ps;
        for (size_t i = 0; i < sizeof j.ps; i++) {
            auto nib = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
            b[i] = (uint8_t)(nib(hex[2 * i]) << 4 | nib(hex[2 * i + 1]));
        }
        j.ps.vs = h[0];
        j.ps.ps = h[1];
        j.cf = (VkFormat)cf;
        j.df = (VkFormat)df;
        j.stencil = st != 0;
        j.key = PipelineKey(j.ps, j.cf, j.df);
        j.p = VK_NULL_HANDLE;
        if (s.pipelines.count(j.key))
            continue;
        for (uint32_t i = 0; i < kMaxAttributes; i++)   // SupportedVertexFormat's cache is filled here, read there
            if (j.ps.attributes[i].format != VF_NONE && j.ps.attributes[i].stream < kMaxStreams)
                SupportedVertexFormat(VertexFormatOf(j.ps.attributes[i].format));
        jobs.push_back(j);
        seeded += pass;
    }
    fclose(f);
    }
    if (jobs.empty())
        return;
    unsigned hw = std::thread::hardware_concurrency();
    unsigned n = hw > 2 ? hw - 1 : 1;
    if (n > 8)
        n = 8;
    if (n > jobs.size())
        n = (unsigned)jobs.size();
    std::atomic<size_t> next(0);
    auto work = [&]() {
        for (size_t i; (i = next++) < jobs.size();)
            jobs[i].p = CreatePipeline(jobs[i].ps, jobs[i].cf, jobs[i].df, jobs[i].stencil);
    };
    std::vector<std::thread> threads;
    for (unsigned i = 1; i < n; i++)
        threads.emplace_back(work);
    work();
    for (std::thread &t : threads)
        t.join();
    uint32_t made = 0;
    for (Job &j : jobs)
        if (j.p) {
            s.pipelines[j.key] = j.p;
            made++;
        }
    s.pipeNewAt = PerfNowMs();
    fprintf(stderr, "deburn3: vulkan: prewarmed %u pipelines (%u shaders; %u from the seed) on %u threads in %.0f ms\n",
            made, newShaders, seeded, n, PerfNowMs() - t0);
}

VkSampler GetSampler(const SamplerState &ss)
{
    uint64_t h = HashBytes(&ss, sizeof ss);
    auto it = s.samplers.find(h);
    if (it != s.samplers.end())
        return it->second;
    static const VkSamplerAddressMode kAddr[] = {VK_SAMPLER_ADDRESS_MODE_REPEAT, VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT,
                                                 VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                                 VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER};
    VkSamplerCreateInfo ci = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    ci.magFilter = ss.magFilter == FILTER_LINEAR ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    ci.minFilter = ss.minFilter == FILTER_LINEAR ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    ci.mipmapMode = ss.mipFilter == FILTER_LINEAR ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
    ci.addressModeU = kAddr[ss.u];
    ci.addressModeV = kAddr[ss.v];
    ci.addressModeW = kAddr[ss.w];
    ci.mipLodBias = ss.lodBias;
    float aniso = ss.maxAnisotropy > 1 && s.anisotropySupported ? (float)ss.maxAnisotropy : 1.0f;
    if (aniso > s.props.limits.maxSamplerAnisotropy)
        aniso = s.props.limits.maxSamplerAnisotropy;
    ci.anisotropyEnable = aniso > 1.0f;
    ci.maxAnisotropy = aniso > 1.0f ? aniso : 1.0f;
    ci.minLod = 0.0f;
    ci.maxLod = ss.mipEnable ? 16.0f : 0.25f;
    ci.borderColor = (ss.borderColor >> 24) >= 0x80 ? ((ss.borderColor & 0xFFFFFF) == 0 ? VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK
                                                                                         : VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE)
                                                    : VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    VkSampler smp;
    Check(vkCreateSampler(s.device, &ci, NULL, &smp), "vkCreateSampler");
    s.samplers[h] = smp;
    return smp;
}

// copies `bytes` into the ring, followed by `slack` zero bytes (wide attribute fetches past the last vertex)
VkDeviceSize PushData(const void *data, uint32_t bytes, VkDeviceSize align, uint32_t slack = 0)
{
    uint8_t *dst;
    VkDeviceSize off = RingAlloc(bytes + slack ? bytes + slack : 16, align, &dst);
    if (bytes && data)
        memcpy(dst, data, bytes);
    else
        memset(dst, 0, bytes ? bytes : 16);
    if (slack)
        memset(dst + bytes, 0, slack);
    return off;
}

void DrawImpl(const DrawCall &dc)
{
    if (!dc.vertexCount)
        return;
    // uploads first (they end rendering), then the draw inside rendering
    VkDeviceSize uboAlign = s.props.limits.minUniformBufferOffsetAlignment;
    if (uboAlign < 16)
        uboAlign = 16;
    VkDeviceSize need = 2 * (uboAlign + 16) + dc.vsConstantBytes + dc.psConstantBytes + 256 + 16 +
                        (dc.indices ? dc.vertexCount * 2 + 4 : 0);
    for (uint32_t b = 0; b < kMaxStreams - 1; b++)
        need += dc.streams[b].bytes + 32;
    RingEnsure(need);
    VkDeviceSize vsOff = PushData(dc.vsConstants, dc.vsConstantBytes, uboAlign);
    VkDeviceSize psOff = PushData(dc.psConstants, dc.psConstantBytes, uboAlign);
    VkDeviceSize streamOff[kMaxStreams] = {};
    bool streamUsed[kMaxStreams] = {};
    for (uint32_t i = 0; i < kMaxAttributes; i++) {
        const VertexAttribute &a = dc.state.attributes[i];
        streamUsed[a.format == VF_NONE || a.stream >= kMaxStreams ? kMaxStreams - 1 : a.stream] = true;
    }
    for (uint32_t b = 0; b < kMaxStreams - 1; b++)
        if (streamUsed[b])
            streamOff[b] = PushData(dc.streams[b].data, dc.streams[b].bytes, 16, 16);
    static const float kDefaults[16][4] = {{0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}, {1, 1, 1, 1}, {0, 0, 0, 0},
                                           {0, 0, 0, 1}, {0, 0, 0, 1}, {1, 1, 1, 1}, {0, 0, 0, 0}, {0, 0, 0, 1},
                                           {0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1},
                                           {0, 0, 0, 1}};
    streamOff[kMaxStreams - 1] = PushData(dc.constantAttributes ? (const void *)dc.constantAttributes
                                                                : (const void *)kDefaults, 256, 16);
    VkDeviceSize indexOff = 0;
    if (dc.indices)
        indexOff = PushData(dc.indices, dc.vertexCount * 2, 4);
    if (!EnsureRendering())
        return;
    VkPipeline pipe = GetPipeline(dc.state);
    if (!pipe)
        return;
    VkRect2D sc;
    if (!ClipRect(dc.scissor, &sc))
        return;
    Frame &f = s.frames[s.frameIndex];
    VkCommandBuffer cmd = f.cmd;
    VkDescriptorSet set = AllocSet();
    VkDescriptorBufferInfo bi[2] = {{f.ring, vsOff, dc.vsConstantBytes ? dc.vsConstantBytes : 16},
                                    {f.ring, psOff, dc.psConstantBytes ? dc.psConstantBytes : 16}};
    VkDescriptorImageInfo ii[kMaxTextures], si[kMaxTextures];
    for (uint32_t t = 0; t < kMaxTextures; t++) {
        Image *im = Get(dc.textures[t]);
        if (!im || im->desc.format >= FMT_D16)
            im = Get(s.white2D);
        ii[t].imageView = im->sampledView;
        ii[t].imageLayout = VK_IMAGE_LAYOUT_GENERAL;
        ii[t].sampler = VK_NULL_HANDLE;
        si[t].sampler = GetSampler(dc.samplers[t]);
        si[t].imageView = VK_NULL_HANDLE;
        si[t].imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    }
    VkWriteDescriptorSet w[10];
    for (uint32_t i = 0; i < 10; i++) {
        w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w[i].dstSet = set;
        w[i].dstBinding = i;
        w[i].descriptorCount = 1;
        if (i < 2) {
            w[i].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            w[i].pBufferInfo = &bi[i];
        } else if (i < 6) {
            w[i].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
            w[i].pImageInfo = &ii[i - 2];
        } else {
            w[i].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
            w[i].pImageInfo = &si[i - 6];
        }
    }
    vkUpdateDescriptorSets(s.device, 10, w, 0, NULL);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s.pipeLayout, 0, 1, &set, 0, NULL);
    for (uint32_t b = 0; b < kMaxStreams; b++)
        if (streamUsed[b])
            vkCmdBindVertexBuffers(cmd, b, 1, &f.ring, &streamOff[b]);
    uint32_t w0, h0;
    TargetSize(&w0, &h0);
    VkViewport v = {0.0f, 0.0f, (float)w0, (float)h0, 0.0f, 1.0f};
    vkCmdSetViewport(cmd, 0, 1, &v);
    vkCmdSetScissor(cmd, 0, 1, &sc);
    vkCmdSetBlendConstants(cmd, dc.blendConstant);
    vkCmdSetStencilReference(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, dc.stencilRef);
    // an open occlusion query starts with its first draw (inside rendering, after the draw's uploads)
    if (s.openQuery >= 0 && !f.queryBegun[s.openQuery] && !s.openQueryEnded) {
        vkCmdBeginQuery(cmd, f.queries, (uint32_t)s.openQuery, s.queriesPrecise ? VK_QUERY_CONTROL_PRECISE_BIT : 0);
        f.queryBegun[s.openQuery] = true;
    }
    if (dc.indices) {
        vkCmdBindIndexBuffer(cmd, f.ring, indexOff, VK_INDEX_TYPE_UINT16);
        vkCmdDrawIndexed(cmd, dc.vertexCount, 1, 0, dc.baseVertex, 0);
    } else {
        vkCmdDraw(cmd, dc.vertexCount, 1, 0, 0);
    }
}

// ---- the post chain (gfx.h SetAntiAlias; pc-port.md "Graphics settings") ----
// Runs between the game's last draw and Present's blit, on the picture only: the supersampled back buffer is
// box-filtered down to the fitted size, then FXAA, then contrast-adaptive sharpening, then the performance overlay,
// ping-ponging between two images of the presented size. Nothing runs (and Present blits the back buffer as before)
// when everything is off. The game never sees these images, so its render targets and their read-backs are untouched.
const char *const kPostVS =
    "struct VOut { float4 pos : SV_Position; [[vk::location(0)]] float2 uv : TEXCOORD0; };\n"
    "VOut main(uint id : SV_VertexID) {\n"
    "    VOut o; float2 p = float2((id << 1) & 2, id & 2);\n"
    "    o.uv = p; o.pos = float4(p * 2.0 - 1.0, 0.0, 1.0); return o;\n"
    "}\n";
const char *const kPostCommon =
    "[[vk::binding(1, 0)]] cbuffer PSC : register(b1) { float4 p0; float4 p1; };\n"
    "[[vk::binding(2, 0)]] Texture2D tex0 : register(t0);\n"
    "[[vk::binding(6, 0)]] SamplerState smp0 : register(s0);\n";
// p0 = (k, source width - 1, source height - 1): the k x k source texels under each output pixel, averaged
const char *const kResolvePS =
    "float4 main(float4 pos : SV_Position) : SV_Target {\n"
    "    int k = (int)p0.x; int2 base = int2(pos.xy) * k; int2 hi = int2(p0.yz); float4 sum = 0;\n"
    "    for (int j = 0; j < k; j++) for (int i = 0; i < k; i++) sum += tex0.Load(int3(min(base + int2(i, j), hi), 0));\n"
    "    return float4(sum.rgb / (float)(k * k), 1.0);\n"
    "}\n";
// FXAA (after Timothy Lottes' FXAA, the compact "console" form): flat areas are left alone (local contrast below
// max(1/32, 1/8 of the brightest neighbour)); on an edge, two or four taps along the edge's direction. p0.xy = 1 / size
const char *const kFxaaPS =
    "float Luma(float3 c) { return dot(c, float3(0.299, 0.587, 0.114)); }\n"
    "float3 S(float2 uv) { return tex0.SampleLevel(smp0, uv, 0).rgb; }\n"
    "float4 main(float4 pos : SV_Position, [[vk::location(0)]] float2 uv : TEXCOORD0) : SV_Target {\n"
    "    float2 r = p0.xy;\n"
    "    float3 m = S(uv);\n"
    "    float nw = Luma(S(uv + float2(-1, -1) * r)), ne = Luma(S(uv + float2(1, -1) * r));\n"
    "    float sw = Luma(S(uv + float2(-1, 1) * r)), se = Luma(S(uv + float2(1, 1) * r)), lm = Luma(m);\n"
    "    float lo = min(lm, min(min(nw, ne), min(sw, se))), hi = max(lm, max(max(nw, ne), max(sw, se)));\n"
    "    if (hi - lo < max(0.0312, hi * 0.125)) return float4(m, 1.0);\n"
    "    float2 dir = float2(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));\n"
    "    float reduce = max((nw + ne + sw + se) * (0.25 / 8.0), 1.0 / 128.0);\n"
    "    float rcpMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + reduce);\n"
    "    dir = clamp(dir * rcpMin, -8.0, 8.0) * r;\n"
    "    float3 a = 0.5 * (S(uv + dir * (1.0 / 3.0 - 0.5)) + S(uv + dir * (2.0 / 3.0 - 0.5)));\n"
    "    float3 b = a * 0.5 + 0.25 * (S(uv - dir * 0.5) + S(uv + dir * 0.5));\n"
    "    float lb = Luma(b);\n"
    "    return float4((lb < lo || lb > hi) ? a : b, 1.0);\n"
    "}\n";
// Contrast-adaptive sharpening (the algorithm of AMD FidelityFX CAS, no scaling): a cross-shaped negative lobe whose
// weight follows the local contrast, so already sharp edges and noise are not over-sharpened. p0.x = sharpness 0..1,
// p0.yz = size - 1
const char *const kCasPS =
    "float3 L(int2 p) { return tex0.Load(int3(clamp(p, int2(0, 0), int2(p0.yz)), 0)).rgb; }\n"
    "float4 main(float4 pos : SV_Position) : SV_Target {\n"
    "    int2 q = int2(pos.xy);\n"
    "    float3 a = L(q + int2(-1, -1)), b = L(q + int2(0, -1)), c = L(q + int2(1, -1));\n"
    "    float3 d = L(q + int2(-1, 0)), e = L(q), f = L(q + int2(1, 0));\n"
    "    float3 g = L(q + int2(-1, 1)), h = L(q + int2(0, 1)), i = L(q + int2(1, 1));\n"
    "    float3 mn = min(min(min(d, e), min(f, b)), h);\n"
    "    mn += min(mn, min(min(a, c), min(g, i)));\n"
    "    float3 mx = max(max(max(d, e), max(f, b)), h);\n"
    "    mx += max(mx, max(max(a, c), max(g, i)));\n"
    "    float3 amp = saturate(min(mn, 2.0 - mx) / max(mx, 1e-5));\n"
    "    amp = sqrt(amp);\n"
    "    float peak = -1.0 / lerp(8.0, 5.0, p0.x);\n"
    "    float3 w = amp * peak;\n"
    "    float3 o = saturate(((b + d + f + h) * w + e) / (1.0 + 4.0 * w));\n"
    "    return float4(o, 1.0);\n"
    "}\n";
const char *const kOverlayVS =
    "struct VIn { [[vk::location(0)]] float4 p : TEXCOORD0; [[vk::location(1)]] float4 c : TEXCOORD1; };\n"
    "struct VOut { float4 pos : SV_Position; [[vk::location(0)]] float4 c : COLOR0; };\n"
    "VOut main(VIn i) { VOut o; o.pos = float4(i.p.xy, 0.0, 1.0); o.c = i.c; return o; }\n";
const char *const kOverlayPS =
    "float4 main(float4 pos : SV_Position, [[vk::location(0)]] float4 c : COLOR0) : SV_Target { return c; }\n";

bool PostShaders()
{
    if (s.postTried)
        return s.postOk;
    s.postTried = true;
    std::string common(kPostCommon);
    s.postVS = CreateShaderImpl(STAGE_VERTEX, kPostVS);
    s.postResolve = CreateShaderImpl(STAGE_PIXEL, (common + kResolvePS).c_str());
    s.postFxaa = CreateShaderImpl(STAGE_PIXEL, (common + kFxaaPS).c_str());
    s.postCas = CreateShaderImpl(STAGE_PIXEL, (common + kCasPS).c_str());
    s.overlayVS = CreateShaderImpl(STAGE_VERTEX, kOverlayVS);
    s.overlayPS = CreateShaderImpl(STAGE_PIXEL, kOverlayPS);
    s.postOk = s.postVS && s.postResolve && s.postFxaa && s.postCas && s.overlayVS && s.overlayPS;
    if (!s.postOk)
        fprintf(stderr, "deburn3: vulkan: the post-processing shaders did not compile: anti-aliasing, sharpening and "
                        "the overlay are off\n");
    return s.postOk;
}

// One of the two images of the presented size (re-created when the size changes)
Texture PostTarget(int i, uint32_t w, uint32_t h)
{
    Image *im = Get(s.post[i]);
    if (im && im->desc.width == w && im->desc.height == h)
        return s.post[i];
    if (im)
        DestroyTextureImpl(s.post[i]);
    TextureDesc d = {w, h, 1, FMT_BGRA8, TEX_SAMPLED | TEX_RENDER_TARGET | TEX_NOSCALE};
    s.post[i] = CreateTextureImpl(d);
    return s.post[i];
}

void PostState(DrawCall &dc, Shader vs, Shader ps)
{
    memset(&dc, 0, sizeof dc);
    dc.state.vs = vs;
    dc.state.ps = ps;
    dc.state.topology = TOPO_TRIANGLES;
    dc.state.colorWriteMask = 0xF;
    dc.state.cull = CULL_NONE;
    dc.state.depthFunc = CMP_ALWAYS;
    for (int t = 0; t < kMaxTextures; t++) {
        dc.samplers[t].minFilter = dc.samplers[t].magFilter = FILTER_LINEAR;
        dc.samplers[t].u = dc.samplers[t].v = dc.samplers[t].w = ADDR_CLAMP;
    }
    dc.scissor = {0, 0, 1 << 20, 1 << 20};   // clipped to the target (ClipRect)
}

// A full-screen pass of `ps` reading `src` into `dst`
void PostPass(Shader ps, Texture src, Texture dst, const float *p0)
{
    DrawCall dc;
    PostState(dc, s.postVS, ps);
    dc.vertexCount = 3;
    float consts[8] = {p0[0], p0[1], p0[2], p0[3], 0, 0, 0, 0};
    dc.psConstants = consts;
    dc.psConstantBytes = sizeof consts;
    dc.textures[0] = src;
    SetRenderTargetImpl(dst, 0);
    DrawImpl(dc);
}

// 5 x 7 glyphs of the overlay's characters (rows top-down, bit 4 = the left column)
struct Glyph { char c; uint8_t rows[7]; };
const Glyph kGlyphs[] = {
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}}, {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}}, {'3', {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}}, {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}}, {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}}, {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}}, {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}},
    {'/', {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}}, {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}}, {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}}, {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}}, {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}}, {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}}, {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
};

// The overlay's text in the top-right corner of `dst` (w x h; pc-port.md "Performance overlay levels"), each glyph
// pixel a small quad. Kept quiet on purpose: a glyph pixel of 1/360 of the picture's height (7-pixel-high text at
// 480 lines, 21 at 1080), right-aligned in the picture's top-right corner inside the game's own black top band
// (above the race HUD's LAP panel in every widescreen / Fill / HUD layout), soft grey figures with dimmer units, a
// one-pixel shadow for bright skies, on a faint dark plate. Drawn after supersampling's box filter, at the size
// presented, so it is equally crisp with SSAA.
void DrawOverlay(Texture dst, uint32_t w, uint32_t h, const char *text)
{
    struct V { float x, y; uint32_t c; };
    std::vector<V> v;
    float px = floorf((float)h / 360.0f + 0.5f);   // one glyph pixel: 1 at 480, 2 at 720, 3 at 1080, 6 at 2160
    if (px < 1.0f) px = 1.0f;
    size_t n = strlen(text);
    const uint32_t kPlate = 0x50000000u;      // 0xAARRGGBB: black at 31 %
    const uint32_t kShadow = 0x90000000u;
    const uint32_t kFigure = 0xE0DCE0E4u;     // light grey, faintly cool
    const uint32_t kUnit = 0xD0939AA3u;       // the units and labels, dimmer
    float textW = ((float)n * 6.0f - 1.0f) * px;
    // centred in the black band the game itself keeps at the top of its picture (16 of 480 lines: h / 30, in every
    // race and menu screen), so the plate never straddles the band's edge; the right margin a little wider
    float pad = px;
    float plateH = 7.0f * px + 2.0f * pad;
    float top = floorf(((float)h / 30.0f - plateH) * 0.5f);
    if (top < 1.0f) top = 1.0f;
    float x0 = (float)w - (top + 2.0f * px) - pad - textW, y0 = top + pad;
    auto quad = [&](float ax, float ay, float bx, float by, uint32_t c) {
        float l = ax / (float)w * 2.0f - 1.0f, r = bx / (float)w * 2.0f - 1.0f;
        float t = ay / (float)h * 2.0f - 1.0f, b = by / (float)h * 2.0f - 1.0f;
        V q[6] = {{l, t, c}, {r, t, c}, {r, b, c}, {l, t, c}, {r, b, c}, {l, b, c}};
        v.insert(v.end(), q, q + 6);
    };
    quad(x0 - pad, y0 - pad, x0 + textW + pad, y0 + 7.0f * px + pad, kPlate);
    for (int pass = 0; pass < 2; pass++) {   // the shadow, then the text
        float off = pass ? 0.0f : px;
        for (size_t i = 0; i < n; i++) {
            char ch = text[i] >= 'a' && text[i] <= 'z' ? (char)(text[i] - 32) : text[i];
            const Glyph *g = NULL;
            for (const Glyph &k : kGlyphs)
                if (k.c == ch)
                    g = &k;
            if (!g)
                continue;
            bool figure = (ch >= '0' && ch <= '9') || ch == '.' || ch == '-';
            uint32_t col = pass ? (figure ? kFigure : kUnit) : kShadow;
            for (int r = 0; r < 7; r++)
                for (int c = 0; c < 5; c++)
                    if (g->rows[r] & (0x10 >> c)) {
                        float gx = x0 + ((float)i * 6.0f + (float)c) * px + off, gy = y0 + (float)r * px + off;
                        quad(gx, gy, gx + px, gy + px, col);
                    }
        }
    }
    DrawCall dc;
    PostState(dc, s.overlayVS, s.overlayPS);
    dc.state.blendEnable = 1;
    dc.state.srcBlend = BF_SRC_ALPHA;
    dc.state.dstBlend = BF_INV_SRC_ALPHA;
    dc.state.blendOp = BO_ADD;
    dc.state.streamStride[0] = sizeof(V);
    dc.state.attributes[0] = {0, VF_FLOAT2, 0};
    dc.state.attributes[1] = {0, VF_BGRA8_UNORM, 8};
    dc.streams[0].data = v.data();
    dc.streams[0].bytes = (uint32_t)(v.size() * sizeof(V));
    dc.vertexCount = (uint32_t)v.size();
    SetRenderTargetImpl(dst, 0);
    DrawImpl(dc);
}

// The picture to show: the back buffer, or the chain's last image. *w / *h = its size
Texture RunPostChain(uint32_t *w, uint32_t *h)
{
    Image *bb = Get(s.backBuffer);
    *w = bb->desc.width;
    *h = bb->desc.height;
    const PortSettings &st = PortSettingsGet();
    int k = SupersampleFactor();
    bool fxaa = st.antiAlias == AA_FXAA;
    float sharpen = (float)st.sharpen / 100.0f;
    const char *text = OverlayText();
    bool overlay = text && *text;
    if ((k <= 1 && !fxaa && sharpen <= 0.0f && !overlay) || !PostShaders())
        return s.backBuffer;
    Texture savedColor = s.rtColor, savedDepth = s.rtDepth;
    uint32_t bw = *w, bh = *h;
    uint32_t pw = k > 1 ? (bw + (uint32_t)k / 2) / (uint32_t)k : bw, ph = k > 1 ? (bh + (uint32_t)k / 2) / (uint32_t)k : bh;
    Texture src = s.backBuffer;
    int next = 0;
    auto dst = [&]() { Texture t = PostTarget(next, pw, ph); next ^= 1; return t; };
    if (k > 1 || (!fxaa && sharpen <= 0.0f)) {   // the box filter (k = 1: a copy, so the overlay never touches the game's image)
        float p[4] = {(float)k, (float)bw - 1.0f, (float)bh - 1.0f, 0.0f};
        Texture t = dst();
        PostPass(s.postResolve, src, t, p);
        src = t;
    }
    if (fxaa) {
        float p[4] = {1.0f / (float)pw, 1.0f / (float)ph, 0.0f, 0.0f};
        Texture t = dst();
        PostPass(s.postFxaa, src, t, p);
        src = t;
    }
    if (sharpen > 0.0f) {
        float p[4] = {sharpen > 1.0f ? 1.0f : sharpen, (float)pw - 1.0f, (float)ph - 1.0f, 0.0f};
        Texture t = dst();
        PostPass(s.postCas, src, t, p);
        src = t;
    }
    if (overlay)
        DrawOverlay(src, pw, ph, text);
    EndRenderingIfActive();
    s.rtColor = savedColor;
    s.rtDepth = savedDepth;
    *w = pw;
    *h = ph;
    return src;
}

void PresentImpl()
{
    if (s.pipeNewAt >= 0.0 && PerfNowMs() - s.pipeNewAt > 5000.0)   // 5 s without a new pipeline: keep them on disk
        SavePipelineCache();
    BeginFrameIfNeeded();
    uint32_t picW = 0, picH = 0;
    Texture picture = RunPostChain(&picW, &picH);
    (void)picW;
    (void)picH;
    EndRenderingIfActive();
    Frame &f = s.frames[s.frameIndex];
    VkCommandBuffer cmd = f.cmd;
    uint32_t imageIndex = 0xFFFFFFFFu;
    int ww = 0, wh = 0;
    SDL_GetWindowSizeInPixels(s.window, &ww, &wh);
    if (s.swapchain && ((uint32_t)ww != s.swapExtent.width || (uint32_t)wh != s.swapExtent.height))
        s.swapDirty = true;
    if (s.swapDirty || !s.swapchain) {
        // recreate outside this frame's recording: finish it first
        SubmitAndWait();
        if (!CreateSwapchain())
            s.swapDirty = true;
    }
    Frame &f2 = s.frames[s.frameIndex];
    cmd = f2.cmd;
    bool acquired = false;
    if (s.swapchain && !s.swapDirty) {
        VkResult r = vkAcquireNextImageKHR(s.device, s.swapchain, 1000ull * 1000 * 1000, f2.acquired, VK_NULL_HANDLE,
                                           &imageIndex);
        if (r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR)
            acquired = true;
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR)
            s.swapDirty = true;
    }
    if (acquired) {
        VkImage dst = s.swapImages[imageIndex];
        Transition(cmd, dst, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   0, VK_ACCESS_TRANSFER_WRITE_BIT);
        VkClearColorValue black = {{0, 0, 0, 1}};
        VkImageSubresourceRange range = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdClearColorImage(cmd, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &range);
        Transition(cmd, dst, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
        Image *bb = Get(picture);   // the back buffer, or the post chain's result (RunPostChain)
        // aspect-correct fit of the game's picture (4:3, or 16:9 in widescreen: gfx.h DisplayAspect)
        uint32_t sw = s.swapExtent.width, sh = s.swapExtent.height;
        float aspect = DisplayAspect();
        uint32_t dw = sw, dh = (uint32_t)((float)sw / aspect + 0.5f);
        if (dh > sh) {
            dh = sh;
            dw = (uint32_t)((float)sh * aspect + 0.5f);
        }
        int32_t dx = (int32_t)(sw - dw) / 2, dy = (int32_t)(sh - dh) / 2;
        VkImageBlit blit = {};
        blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        blit.srcOffsets[1] = {(int32_t)bb->desc.width, (int32_t)bb->desc.height, 1};
        blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        blit.dstOffsets[0] = {dx, dy, 0};
        blit.dstOffsets[1] = {dx + (int32_t)dw, dy + (int32_t)dh, 1};
        vkCmdBlitImage(cmd, bb->image, VK_IMAGE_LAYOUT_GENERAL, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit,
                       VK_FILTER_LINEAR);
        Transition(cmd, dst, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_TRANSFER_WRITE_BIT, 0);
    }
    if (f2.timestamps && s.tsStarted) {
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, f2.timestamps, 1);
        f2.tsPending = true;
        s.tsStarted = false;
    }
    Check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");
    VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    if (acquired) {
        si.waitSemaphoreCount = 1;
        si.pWaitSemaphores = &f2.acquired;
        si.pWaitDstStageMask = &waitStage;
        si.signalSemaphoreCount = 1;
        si.pSignalSemaphores = &s.swapPresentSem[imageIndex];
    }
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;
    Check(vkQueueSubmit(s.queue, 1, &si, f2.fence), "vkQueueSubmit");
    s.recording = false;
    if (acquired) {
        VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &s.swapPresentSem[imageIndex];
        pi.swapchainCount = 1;
        pi.pSwapchains = &s.swapchain;
        pi.pImageIndices = &imageIndex;
        VkResult r = vkQueuePresentKHR(s.queue, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR)
            s.swapDirty = true;
    }
    s.frameIndex = (s.frameIndex + 1) % kFrames;
    PortWindowPump();
}

bool ReadImage(Image *bb, void *out, uint32_t width, uint32_t height);

bool ReadBackBufferImpl(void *out, uint32_t width, uint32_t height)
{
    return ReadImage(Get(s.backBuffer), out, width, height);
}

bool ReadTextureImpl(Texture t, void *out, uint32_t width, uint32_t height)
{
    Image *im = Get(t);
    if (!im || im->desc.format != FMT_BGRA8)
        return false;
    return ReadImage(im, out, width, height);
}

bool ReadImage(Image *bb, void *out, uint32_t width, uint32_t height)
{
    if (!bb || width != bb->desc.width || height != bb->desc.height)
        return false;
    if (s.recording)
        SubmitAndWait();
    VkDeviceSize bytes = (VkDeviceSize)width * height * 4;
    VkBufferCreateInfo bci = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bci.size = bytes;
    bci.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkBuffer buf;
    Check(vkCreateBuffer(s.device, &bci, NULL, &buf), "vkCreateBuffer (read-back)");
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(s.device, buf, &req);
    VkMemoryAllocateInfo mai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    mai.allocationSize = req.size;
    mai.memoryTypeIndex = MemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                                             VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDeviceMemory mem;
    Check(vkAllocateMemory(s.device, &mai, NULL, &mem), "vkAllocateMemory (read-back)");
    vkBindBufferMemory(s.device, buf, mem, 0);
    VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = s.oneShotPool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1;
    VkCommandBuffer cmd;
    Check(vkAllocateCommandBuffers(s.device, &cai, &cmd), "vkAllocateCommandBuffers");
    VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &bi);
    FullBarrier(cmd);
    VkBufferImageCopy c = {};
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    c.imageExtent = {width, height, 1};
    vkCmdCopyImageToBuffer(cmd, bb->image, VK_IMAGE_LAYOUT_GENERAL, buf, 1, &c);
    FullBarrier(cmd);
    vkEndCommandBuffer(cmd);
    VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;
    vkQueueSubmit(s.queue, 1, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(s.queue);
    void *p;
    vkMapMemory(s.device, mem, 0, bytes, 0, &p);
    memcpy(out, p, (size_t)bytes);
    vkUnmapMemory(s.device, mem);
    vkFreeCommandBuffers(s.device, s.oneShotPool, 1, &cmd);
    vkDestroyBuffer(s.device, buf, NULL);
    vkFreeMemory(s.device, mem, NULL);
    return true;
}

} // namespace

namespace {

// Occlusion queries: one per gfx slot use, recorded in the current frame's pool, begun lazily by the first draw
// (DrawImpl) and ended by EndQuery or by the end of the rendering instance; results are collected when the frame
// slot comes round again (BeginFrameIfNeeded), so a result is ready two frames later.
void BeginQueryImpl(uint32_t slot)
{
    BeginFrameIfNeeded();
    Frame &f = s.frames[s.frameIndex];
    if (s.openQuery >= 0 || f.numQueries >= kMaxQueries)
        return;
    s.openQuery = (int)f.numQueries++;
    s.openQueryEnded = false;
    f.querySlot[s.openQuery] = slot;
    f.queryBegun[s.openQuery] = false;
    s.queryReady[slot] = 0;
}

void EndQueryImpl(uint32_t slot)
{
    (void)slot;
    if (s.openQuery < 0)
        return;
    Frame &f = s.frames[s.frameIndex];
    if (f.queryBegun[s.openQuery] && !s.openQueryEnded && s.rendering)
        vkCmdEndQuery(f.cmd, f.queries, (uint32_t)s.openQuery);
    s.openQuery = -1;
}

int QueryResultImpl(uint32_t slot, uint64_t *samples)
{
    if (!s.queryReady[slot])
        return 0;
    *samples = s.queryResults[slot];
    return 1;
}

// VSync changed (PC settings): the next Present re-creates the swapchain with the new mode.
void SetVsyncImpl(bool on)
{
    VkPresentModeKHR m = PresentModeFor(on);
    if (m != s.presentMode) {
        s.presentMode = m;
        s.swapDirty = true;
    }
}

// The internal resolution or the widescreen shape changed (gfx::SetDisplay, already holding the new RenderScaleX/Y):
// every render target and depth buffer is re-created at its new size under the same handle, so port/xd3d's surface
// -> texture map stays valid. Colour contents are carried over with a linear blit (targets the game renders once,
// such as a cube or a gradient, keep their picture); depth is left cleared (every frame clears it). Commands already
// recorded this frame keep using the old images, which are destroyed when the frame slot comes round again.
void RescaleTargetsImpl()
{
    BeginFrameIfNeeded();
    EndRenderingIfActive();
    for (uint32_t t = 1; t < (uint32_t)s.images.size(); t++) {
        if (!s.images[t].live || !(s.images[t].base.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) ||
            (s.images[t].base.flags & TEX_NOSCALE))
            continue;
        TextureDesc base = s.images[t].base;
        if (ScaledW(base.width) == s.images[t].desc.width && ScaledH(base.height) == s.images[t].desc.height)
            continue;
        Texture fresh = CreateTextureImpl(base);   // may grow s.images: no references held across it
        if (!fresh)
            continue;
        Image &o = s.images[t], &n = s.images[fresh];
        bool cube = (base.flags & TEX_CUBE) != 0;
        if (!(base.flags & TEX_DEPTH) && o.format == n.format) {
            VkCommandBuffer cmd = s.frames[s.frameIndex].cmd;
            VkImageBlit blit = {};
            blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, cube ? 6u : 1u};
            blit.srcOffsets[1] = {(int32_t)o.desc.width, (int32_t)(cube ? o.desc.width : o.desc.height), 1};
            blit.dstSubresource = blit.srcSubresource;
            blit.dstOffsets[1] = {(int32_t)n.desc.width, (int32_t)(cube ? n.desc.width : n.desc.height), 1};
            vkCmdBlitImage(cmd, o.image, VK_IMAGE_LAYOUT_GENERAL, n.image, VK_IMAGE_LAYOUT_GENERAL, 1, &blit,
                           VK_FILTER_LINEAR);
            FullBarrier(cmd);
        }
        Image old = o;
        o = n;          // handle t: the new image
        n = old;        // handle `fresh`: the old one, retired below
        s.frames[s.frameIndex].deadImages.push_back(n);
        n = Image();
        s.freeImages.push_back(fresh);
    }
}

// The window's picture as Present composes it (the game's image fitted by DisplayAspect, black bars), read into a
// `w` x `h` BGRA8 buffer: screenshots of what the player sees ($B3_SHOTOUTPUT, port/xd3d/device.cpp)
bool ReadOutputImpl(void *out, uint32_t w, uint32_t h)
{
    TextureDesc d = {w, h, 1, FMT_BGRA8, TEX_SAMPLED};
    Texture t = CreateTextureImpl(d);   // cleared to black
    if (!t)
        return false;
    BeginFrameIfNeeded();
    uint32_t picW = 0, picH = 0;
    Texture picture = RunPostChain(&picW, &picH);   // what Present shows (anti-aliasing, sharpening, the overlay)
    EndRenderingIfActive();
    Image *bb = Get(picture), *o = Get(t);
    float aspect = DisplayAspect();
    uint32_t dw = w, dh = (uint32_t)((float)w / aspect + 0.5f);
    if (dh > h) {
        dh = h;
        dw = (uint32_t)((float)h * aspect + 0.5f);
    }
    int32_t dx = (int32_t)(w - dw) / 2, dy = (int32_t)(h - dh) / 2;
    VkImageBlit blit = {};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    blit.srcOffsets[1] = {(int32_t)bb->desc.width, (int32_t)bb->desc.height, 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    blit.dstOffsets[0] = {dx, dy, 0};
    blit.dstOffsets[1] = {dx + (int32_t)dw, dy + (int32_t)dh, 1};
    VkCommandBuffer cmd = s.frames[s.frameIndex].cmd;
    vkCmdBlitImage(cmd, bb->image, VK_IMAGE_LAYOUT_GENERAL, o->image, VK_IMAGE_LAYOUT_GENERAL, 1, &blit,
                   VK_FILTER_LINEAR);
    FullBarrier(cmd);
    bool ok = ReadImage(Get(t), out, w, h);
    DestroyTextureImpl(t);
    return ok;
}

// Render-to-cube (gfx.h CopyToLayer): one face target into one layer of a cube. A copy at equal sizes, else a linear
// blit (an anamorphic widescreen Fill makes the face targets wider than tall; the cube is square). Both images live in
// GENERAL; the barrier orders it after the face's draws and before the draws that sample the cube.
void CopyToLayerImpl(Texture src, Texture dst, uint32_t layer)
{
    Image *a = Get(src), *b = Get(dst);
    if (!a || !b || a->format != b->format || a->aspect != VK_IMAGE_ASPECT_COLOR_BIT)
        return;
    bool cube = (b->desc.flags & TEX_CUBE) != 0;
    if (layer >= (cube ? 6u : 1u))
        return;
    uint32_t dw = b->desc.width, dh = cube ? b->desc.width : b->desc.height;
    BeginFrameIfNeeded();
    EndRenderingIfActive();
    VkCommandBuffer cmd = s.frames[s.frameIndex].cmd;
    if (a->desc.width == dw && a->desc.height == dh) {
        VkImageCopy c = {};
        c.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        c.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, layer, 1};
        c.extent = {dw, dh, 1};
        vkCmdCopyImage(cmd, a->image, VK_IMAGE_LAYOUT_GENERAL, b->image, VK_IMAGE_LAYOUT_GENERAL, 1, &c);
    } else {
        VkImageBlit blit = {};
        blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        blit.srcOffsets[1] = {(int32_t)a->desc.width, (int32_t)a->desc.height, 1};
        blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, layer, 1};
        blit.dstOffsets[1] = {(int32_t)dw, (int32_t)dh, 1};
        vkCmdBlitImage(cmd, a->image, VK_IMAGE_LAYOUT_GENERAL, b->image, VK_IMAGE_LAYOUT_GENERAL, 1, &blit,
                       VK_FILTER_LINEAR);
    }
    FullBarrier(cmd);
}

// The output's size: the window's client area in pixels (what the swapchain follows)
bool OutputSizeImpl(uint32_t *w, uint32_t *h)
{
    int ww = 0, wh = 0;
    if (!s.window || !SDL_GetWindowSizeInPixels(s.window, &ww, &wh) || ww <= 0 || wh <= 0)
        return false;
    *w = (uint32_t)ww;
    *h = (uint32_t)wh;
    return true;
}

} // namespace

const Backend kVulkanBackend = {
    "vulkan", InitImpl, ShutdownImpl, CreateTextureImpl, DestroyTextureImpl, UploadImpl, BackBufferImpl,
    CreateShaderImpl, SetRenderTargetImpl, ClearImpl, DrawImpl, PresentImpl, ReadBackBufferImpl, ReadTextureImpl,
    BeginQueryImpl, EndQueryImpl, QueryResultImpl, SetVsyncImpl, RescaleTargetsImpl, OutputSizeImpl,
    ReadOutputImpl, CopyToLayerImpl,
};

} // namespace gfx

/* PC port: b3xmv.dll glue: reads the XDK's XMV movie container and decodes its video with FFmpeg's WMV2 decoder
 * through the public libavcodec API (the decoder and the libavcodec core it needs are compiled from the pinned
 * FFmpeg release by tools/portdeps.py build_xmv, configuration in port/audio/ffmpeg/video/). Licence: LGPL 2.1 or
 * later, as the FFmpeg code it links with. API in b3xmv.h.
 *
 * Container (little-endian; docs/research/xbox-platform.md "XMV movies"):
 *   file header: +0x00 next packet size, +0x04 this packet size, +0x08 largest packet size, +0x0C "xobX",
 *     +0x10 version (4), +0x14 width, +0x18 height, +0x1C duration (ms), +0x20 audio tracks (u16), +0x22 pad,
 *     then 12 bytes per audio track (u16 format tag, u16 channels, u32 rate, u16 bits, u16 flags); the first
 *     packet's body follows the header inside the first packet.
 *   packet: u32 size of the next packet (0 = last), u32 video header (bits 0-22 video bytes including the 4-byte
 *     header of each audio track, bits 23-30 frames in the packet, bit 31 a 4-byte video configuration first),
 *     u32 unknown, u32 per audio track (bits 0-22 its bytes), the video data, the audio data.
 *   video configuration: bit 0 mspel, 1 loop filter, 2 abt, 3 j-type, 4 top-left mv, 5 per-mb rl, 6-8 slices:
 *     the WMV2 extradata fields, rewritten into WMV2's big-endian layout (bits 15, 14, 13, 12, 11, 10, 7-9).
 *   video frame: u32 (bits 0-16 size / 4 - 1, bits 17-31 time since the previous frame in ms), then the frame's
 *     WMV2 bitstream with every 32-bit word stored little-endian (byte-swapped before decoding). */
#define B3XMV_BUILD
#include "b3xmv.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libavcodec/avcodec.h"
#include "libavutil/frame.h"
#include "libavutil/log.h"
#include "libavutil/mem.h"

#ifndef B3XMV_FFMPEG_VERSION
#define B3XMV_FFMPEG_VERSION "?"
#endif


struct B3Xmv {
    FILE *f;
    B3XmvInfo info;
    uint32_t first_offset, first_size;   /* the first packet's body */
    uint32_t next_offset, next_size;     /* the packet to read next */
    uint8_t *pkt;                        /* the current packet */
    uint32_t pkt_cap, pkt_size;
    uint32_t video_pos, video_end;       /* the current packet's remaining video data */
    uint32_t frames_left;
    uint32_t pts;                        /* time of the last frame (ms) */
    uint8_t extradata[4];
    int have_extradata;
    AVCodecContext *ctx;
    AVPacket *avpkt;
    AVFrame *frame;
    uint8_t *swap;                       /* the byte-swapped frame (+ padding) */
    uint32_t swap_cap;
};

static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static int s_log = -1;
static void log_cb(void *avcl, int level, const char *fmt, va_list vl)
{
    (void)avcl;
    if (s_log < 0)
        s_log = getenv("B3_XMVLOG") != NULL;
    if (s_log && level <= AV_LOG_WARNING) {
        fputs("b3xmv: ", stderr);
        vfprintf(stderr, fmt, vl);
    }
}

/* Reads the next packet; 0 at the end of the file. */
static int read_packet(B3Xmv *x)
{
    uint32_t vhdr, vsize, n, at;
    if (!x->next_size)
        return 0;
    if (x->next_size > x->pkt_cap) {
        uint8_t *p = (uint8_t *)realloc(x->pkt, x->next_size);
        if (!p)
            return -1;
        x->pkt = p;
        x->pkt_cap = x->next_size;
    }
    if (fseek(x->f, (long)x->next_offset, SEEK_SET) || fread(x->pkt, 1, x->next_size, x->f) != x->next_size)
        return -1;
    x->pkt_size = x->next_size;
    x->next_offset += x->next_size;
    n = (uint32_t)x->info.audio_tracks;
    if (x->pkt_size < 12 + 4 * n)
        return -1;
    x->next_size = rd32(x->pkt);
    vhdr = rd32(x->pkt + 4);
    vsize = vhdr & 0x7FFFFF;
    x->frames_left = (vhdr >> 23) & 0xFF;
    at = 12 + 4 * n;
    if (vsize < 4 * n)
        return -1;
    vsize -= 4 * n;   /* the video size counts the audio tracks' headers */
    if (at + vsize > x->pkt_size)
        vsize = x->pkt_size - at;
    if (vsize && (vhdr & 0x80000000u)) {
        uint32_t d = rd32(x->pkt + at), e = 0;
        e |= (d & 0x01) << 15;           /* mspel */
        e |= ((d >> 1) & 1) << 14;       /* loop filter */
        e |= ((d >> 2) & 1) << 13;       /* abt */
        e |= ((d >> 3) & 1) << 12;       /* j-type */
        e |= ((d >> 4) & 1) << 11;       /* top-left mv */
        e |= ((d >> 5) & 1) << 10;       /* per-mb rl */
        e |= ((d >> 6) & 7) << 7;        /* slices */
        x->extradata[0] = (uint8_t)(e >> 24);
        x->extradata[1] = (uint8_t)(e >> 16);
        x->extradata[2] = (uint8_t)(e >> 8);
        x->extradata[3] = (uint8_t)e;
        x->have_extradata = 1;
        at += 4;
        vsize -= 4;
    }
    x->video_pos = at;
    x->video_end = at + vsize;
    if (!x->frames_left && vsize)
        x->frames_left = 1;
    return 1;
}

static int open_codec(B3Xmv *x)
{
    const AVCodec *codec = avcodec_find_decoder(AV_CODEC_ID_WMV2);   /* the only one in the list */
    AVCodecContext *c = codec ? avcodec_alloc_context3(codec) : NULL;
    if (!c)
        return -1;
    c->width = x->info.width;
    c->height = x->info.height;
    c->codec_tag = ('W' << 24) | ('M' << 16) | ('V' << 8) | '2';
    c->extradata = (uint8_t *)av_mallocz(4 + AV_INPUT_BUFFER_PADDING_SIZE);
    if (!c->extradata) {
        avcodec_free_context(&c);
        return -1;
    }
    memcpy(c->extradata, x->extradata, 4);
    c->extradata_size = 4;
    c->thread_count = 1;
    if (avcodec_open2(c, codec, NULL) < 0) {
        avcodec_free_context(&c);
        return -1;
    }
    x->ctx = c;
    return 0;
}

static inline uint8_t clamp8(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

/* YUV 4:2:0 (BT.601, limited range: what WMV2 codes) to 32-bit B G R A. */
static void convert(const AVFrame *fr, uint8_t *dst, int pitch, int w, int h)
{
    for (int y = 0; y < h; y++) {
        const uint8_t *py = fr->data[0] + (ptrdiff_t)y * fr->linesize[0];
        const uint8_t *pu = fr->data[1] + (ptrdiff_t)(y >> 1) * fr->linesize[1];
        const uint8_t *pv = fr->data[2] + (ptrdiff_t)(y >> 1) * fr->linesize[2];
        uint8_t *o = dst + (ptrdiff_t)y * pitch;
        for (int i = 0; i < w; i++) {
            int c = (py[i] - 16) * 298, d = pu[i >> 1] - 128, e = pv[i >> 1] - 128;
            o[4 * i + 0] = clamp8((c + 516 * d + 128) >> 8);
            o[4 * i + 1] = clamp8((c - 100 * d - 208 * e + 128) >> 8);
            o[4 * i + 2] = clamp8((c + 409 * e + 128) >> 8);
            o[4 * i + 3] = 255;
        }
    }
}

B3Xmv *b3xmv_open(const char *path)
{
    uint8_t h[0x24 + 12 * 8];
    B3Xmv *x;
    FILE *f = fopen(path, "rb");
    size_t got;
    uint32_t this_size, hdr_end;
    if (!f)
        return NULL;
    got = fread(h, 1, sizeof h, f);
    if (got < 0x24 || memcmp(h + 0xC, "xobX", 4)) {
        fclose(f);
        return NULL;
    }
    av_log_set_callback(log_cb);
    x = (B3Xmv *)calloc(1, sizeof *x);
    x->f = f;
    this_size = rd32(h + 4);
    x->info.width = (int)rd32(h + 0x14);
    x->info.height = (int)rd32(h + 0x18);
    x->info.duration_ms = (int)rd32(h + 0x1C);
    x->info.audio_tracks = h[0x20] | h[0x21] << 8;
    x->info.fps = 30;
    if (x->info.audio_tracks > 8 || x->info.width <= 0 || x->info.height <= 0 || x->info.width > 4096 ||
        x->info.height > 4096) {
        b3xmv_close(x);
        return NULL;
    }
    hdr_end = 0x24 + 12 * (uint32_t)x->info.audio_tracks;
    if (this_size <= hdr_end) {
        b3xmv_close(x);
        return NULL;
    }
    x->first_offset = x->next_offset = hdr_end;
    x->first_size = x->next_size = this_size - hdr_end;
    if (read_packet(x) <= 0 || !x->have_extradata || open_codec(x) < 0) {
        b3xmv_close(x);
        return NULL;
    }
    /* the frame rate from the first packet's second frame (its time since the first) */
    if (x->video_pos + 4 <= x->video_end) {
        uint32_t f0 = rd32(x->pkt + x->video_pos), s0 = (f0 & 0x1FFFF) * 4 + 4;
        if (x->video_pos + 4 + s0 + 4 <= x->video_end) {
            uint32_t dt = rd32(x->pkt + x->video_pos + 4 + s0) >> 17;
            if (dt >= 10 && dt <= 100)
                x->info.fps = (int)((1000 + dt / 2) / dt);
        }
    }
    x->avpkt = av_packet_alloc();
    x->frame = av_frame_alloc();
    if (!x->avpkt || !x->frame) {
        b3xmv_close(x);
        return NULL;
    }
    return x;
}

void b3xmv_info(B3Xmv *x, B3XmvInfo *info)
{
    if (x && info)
        *info = x->info;
}

int b3xmv_decode(B3Xmv *x, unsigned char *bgra, int pitch, unsigned *time_ms)
{
    if (!x)
        return -1;
    for (;;) {
        uint32_t fh, size;
        int r;
        while (!x->frames_left || x->video_pos + 4 > x->video_end) {
            r = read_packet(x);
            if (r <= 0)
                return r;
        }
        fh = rd32(x->pkt + x->video_pos);
        size = (fh & 0x1FFFF) * 4 + 4;
        if (x->video_pos + 4 + size > x->video_end) {
            x->frames_left = 0;   /* a damaged packet: go on with the next one */
            continue;
        }
        if (size + AV_INPUT_BUFFER_PADDING_SIZE > x->swap_cap) {
            av_free(x->swap);
            x->swap_cap = size + AV_INPUT_BUFFER_PADDING_SIZE;
            x->swap = (uint8_t *)av_mallocz(x->swap_cap);
            if (!x->swap)
                return -1;
        }
        {
            const uint8_t *s = x->pkt + x->video_pos + 4;
            for (uint32_t i = 0; i < size; i += 4) {
                x->swap[i] = s[i + 3];
                x->swap[i + 1] = s[i + 2];
                x->swap[i + 2] = s[i + 1];
                x->swap[i + 3] = s[i];
            }
            memset(x->swap + size, 0, AV_INPUT_BUFFER_PADDING_SIZE);
        }
        x->video_pos += 4 + size;
        x->frames_left--;
        x->pts += fh >> 17;
        av_packet_unref(x->avpkt);
        x->avpkt->data = x->swap;
        x->avpkt->size = (int)size;
        x->avpkt->pts = x->pts;
        r = avcodec_send_packet(x->ctx, x->avpkt);
        x->avpkt->data = NULL;
        x->avpkt->size = 0;
        if (r < 0 && r != AVERROR(EAGAIN))
            continue;   /* skip an undecodable frame, as the Xbox decoder would show the last good one */
        r = avcodec_receive_frame(x->ctx, x->frame);
        if (r == AVERROR(EAGAIN))
            continue;
        if (r < 0)
            continue;
        {
            int w = x->frame->width < x->info.width ? x->frame->width : x->info.width;
            int hh = x->frame->height < x->info.height ? x->frame->height : x->info.height;
            if (bgra)
                convert(x->frame, bgra, pitch, w, hh);
        }
        av_frame_unref(x->frame);
        if (time_ms)
            *time_ms = x->pts;
        return 1;
    }
}

void b3xmv_rewind(B3Xmv *x)
{
    if (!x)
        return;
    x->next_offset = x->first_offset;
    x->next_size = x->first_size;
    x->frames_left = 0;
    x->video_pos = x->video_end = 0;
    x->pts = 0;
    if (x->ctx)
        avcodec_flush_buffers(x->ctx);
}

void b3xmv_close(B3Xmv *x)
{
    if (!x)
        return;
    if (x->ctx)
        avcodec_free_context(&x->ctx);
    av_packet_free(&x->avpkt);
    av_frame_free(&x->frame);
    av_free(x->swap);
    free(x->pkt);
    if (x->f)
        fclose(x->f);
    free(x);
}

const char *b3xmv_version(void) { return "FFmpeg " B3XMV_FFMPEG_VERSION " wmv2 (LGPL 2.1+)"; }

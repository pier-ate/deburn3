/* PC port: b3wma.dll glue: drives FFmpeg's wmav2 decoder (libavcodec/wmadec.c) directly through its FFCodec
 * callbacks, without the rest of libavcodec (no codec registry, options, threads, bitstream filters or packet
 * queue). This file stands in for the few libavcodec / libavutil pieces the decoder calls: ff_get_buffer (the
 * output planes), av_log and av_get_cpu_flags. Licence: LGPL 2.1 or later, as the FFmpeg code it links with.
 *
 * Built by tools/portdeps.py (build_wma) with port/audio/ffmpeg/config.h; API in b3wma.h. */
#define B3WMA_BUILD
#include "b3wma.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libavcodec/avcodec.h"
#include "libavcodec/codec_internal.h"
#include "libavcodec/decode.h"
#include "libavcodec/internal.h"
#include "libavutil/cpu.h"
#include "libavutil/frame.h"
#include "libavutil/log.h"
#include "libavutil/mem.h"

#ifndef B3WMA_FFMPEG_VERSION
#define B3WMA_FFMPEG_VERSION "?"
#endif

extern const FFCodec ff_wmav2_decoder;

#define MAX_CH 2

struct B3Wma {
    AVCodecContext ctx;
    AVCodecInternal internal;
    AVFrame frame;
    float *planes[MAX_CH];
    int plane_cap;          /* samples per plane allocated */
    short *pcm;
    int pcm_cap;            /* sample frames allocated */
    uint8_t *pkt;           /* one block + AV_INPUT_BUFFER_PADDING_SIZE zero bytes */
    int pkt_cap;
    int skip;               /* sample frames still to drop at the start (the decoder delay) */
    int opened;
};

/* ---- the libavcodec / libavutil functions the decoder calls */

static int s_log = -1;

void av_vlog(void *avcl, int level, const char *fmt, va_list vl)
{
    (void)avcl;
    if (s_log < 0)
        s_log = getenv("B3_AUDIOLOG") != NULL;
    if (s_log && level <= AV_LOG_WARNING) {
        fputs("b3wma: ", stderr);
        vfprintf(stderr, fmt, vl);
    }
}

void av_log(void *avcl, int level, const char *fmt, ...)
{
    va_list vl;
    va_start(vl, fmt);
    av_vlog(avcl, level, fmt, vl);
    va_end(vl);
}

void avpriv_request_sample(void *avc, const char *msg, ...)
{
    va_list vl;
    va_start(vl, msg);
    av_vlog(avc, AV_LOG_WARNING, msg, vl);
    va_end(vl);
    av_log(avc, AV_LOG_WARNING, " (not supported)\n");
}

int av_get_cpu_flags(void) { return 0; }   /* portable C only (config.h: no architecture paths) */

int ff_get_buffer(AVCodecContext *avctx, AVFrame *frame, int flags)
{
    B3Wma *d = (B3Wma *)avctx->opaque;
    int ch = avctx->ch_layout.nb_channels;
    (void)flags;
    if (frame->nb_samples <= 0 || ch < 1 || ch > MAX_CH)
        return AVERROR(EINVAL);
    if (frame->nb_samples > d->plane_cap) {
        for (int i = 0; i < MAX_CH; i++) {
            av_freep(&d->planes[i]);
            d->planes[i] = av_mallocz((frame->nb_samples + 64) * sizeof(float));
            if (!d->planes[i])
                return AVERROR(ENOMEM);
        }
        d->plane_cap = frame->nb_samples;
    }
    frame->format = AV_SAMPLE_FMT_FLTP;
    frame->sample_rate = avctx->sample_rate;
    for (int i = 0; i < ch; i++) {
        frame->data[i] = (uint8_t *)d->planes[i];
        frame->linesize[i] = frame->nb_samples * (int)sizeof(float);
    }
    frame->extended_data = frame->data;
    return 0;
}

/* ---- API */

B3Wma *b3wma_open(int channels, int sample_rate, int avg_bytes_per_sec, int block_align, const unsigned char *extra,
                  int extra_size)
{
    const FFCodec *c = &ff_wmav2_decoder;
    B3Wma *d;
    if (channels < 1 || channels > MAX_CH || sample_rate <= 0 || block_align <= 0 || extra_size < 0)
        return NULL;
    d = (B3Wma *)calloc(1, sizeof *d);
    if (!d)
        return NULL;
    d->ctx.codec = &c->p;
    d->ctx.codec_type = AVMEDIA_TYPE_AUDIO;
    d->ctx.codec_id = c->p.id;
    d->ctx.opaque = d;
    d->ctx.internal = &d->internal;
    d->ctx.sample_rate = sample_rate;
    d->ctx.bit_rate = (int64_t)avg_bytes_per_sec * 8;
    d->ctx.block_align = block_align;
    d->ctx.ch_layout.order = AV_CHANNEL_ORDER_UNSPEC;
    d->ctx.ch_layout.nb_channels = channels;
    d->ctx.extradata = av_mallocz(extra_size + AV_INPUT_BUFFER_PADDING_SIZE);
    d->ctx.extradata_size = extra_size;
    d->ctx.priv_data = av_mallocz(c->priv_data_size);
    d->pkt_cap = block_align;
    d->pkt = av_mallocz(block_align + AV_INPUT_BUFFER_PADDING_SIZE);
    if (!d->ctx.extradata || !d->ctx.priv_data || !d->pkt) {
        b3wma_close(d);
        return NULL;
    }
    if (extra_size)
        memcpy(d->ctx.extradata, extra, extra_size);
    if (c->init(&d->ctx) < 0) {
        b3wma_close(d);   /* FF_CODEC_CAP_INIT_CLEANUP: close frees what init allocated */
        return NULL;
    }
    d->opened = 1;
    d->skip = d->ctx.delay;   /* wmadec sets it to 2 * frame_len */
    return d;
}

static int append(B3Wma *d, int at)
{
    int n = d->frame.nb_samples, ch = d->ctx.ch_layout.nb_channels, skip = 0;
    if (d->skip > 0) {   /* the decoder delay (2 frames of overlap) at the start, as the Windows decoder drops */
        skip = d->skip < n ? d->skip : n;
        d->skip -= skip;
        n -= skip;
        if (!n)
            return at;
    }
    if (at + n > d->pcm_cap) {
        int cap = (at + n) * 2;
        short *p = (short *)realloc(d->pcm, (size_t)cap * ch * sizeof(short));
        if (!p)
            return at;
        d->pcm = p;
        d->pcm_cap = cap;
    }
    for (int c = 0; c < ch; c++) {
        const float *src = d->planes[c] + skip;
        short *dst = d->pcm + (size_t)at * ch + c;
        for (int i = 0; i < n; i++, dst += ch) {
            float s = src[i] * 32768.0f;
            *dst = (short)(s >= 32767.0f ? 32767 : s <= -32768.0f ? -32768 : lrintf(s));
        }
    }
    return at + n;
}

int b3wma_decode(B3Wma *d, const unsigned char *data, int size, const short **pcm)
{
    const FFCodec *c = &ff_wmav2_decoder;
    int frames = 0, err = 0, ba;
    AVPacket pkt;
    if (!d || !d->opened)
        return -1;
    ba = d->ctx.block_align;
    memset(&pkt, 0, sizeof pkt);
    if (!data || size <= 0) {
        int got = 0;
        d->frame.nb_samples = 0;
        if (c->cb.decode(&d->ctx, &d->frame, &got, &pkt) >= 0 && got)
            frames = append(d, frames);
    }
    while (data && size >= ba) {
        int got = 0, r;
        memcpy(d->pkt, data, ba);
        memset(d->pkt + ba, 0, AV_INPUT_BUFFER_PADDING_SIZE);
        pkt.data = d->pkt;
        pkt.size = ba;
        d->frame.nb_samples = 0;
        r = c->cb.decode(&d->ctx, &d->frame, &got, &pkt);
        if (r < 0) {
            err = r;
            break;
        }
        if (got)
            frames = append(d, frames);
        data += ba;
        size -= ba;
    }
    *pcm = d->pcm;
    return frames ? frames : err;
}

void b3wma_close(B3Wma *d)
{
    if (!d)
        return;
    if (d->ctx.priv_data && ff_wmav2_decoder.close)
        ff_wmav2_decoder.close(&d->ctx);
    av_freep(&d->ctx.priv_data);
    av_freep(&d->ctx.extradata);
    for (int i = 0; i < MAX_CH; i++)
        av_freep(&d->planes[i]);
    av_freep(&d->pkt);
    free(d->pcm);
    free(d);
}

const char *b3wma_version(void) { return "FFmpeg " B3WMA_FFMPEG_VERSION " wmav2 (LGPL 2.1+)"; }

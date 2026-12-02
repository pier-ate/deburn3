// PC port, browser build: BC1 / BC2 / BC3 (DXT1 / DXT3 / DXT5) -> BGRA8 on the CPU, for GPUs / browsers without the
// `texture-compression-bc` feature (docs/research/pc-port-web.md "WebGPU backend"). The decoded level has the
// level's own size (not rounded up to 4); the result is what a GPU's BC sampler returns for the texel.
#pragma once

#include "../gfx.h"

#include <stdint.h>
#include <string.h>

namespace gfx {
namespace webgpu {

namespace bc_detail {

inline void Rgb565(uint16_t c, uint8_t out[3])   // out: r, g, b
{
    uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    out[0] = (uint8_t)((r << 3) | (r >> 2));
    out[1] = (uint8_t)((g << 2) | (g >> 4));
    out[2] = (uint8_t)((b << 3) | (b >> 2));
}

// The 4 colours of a BC1 colour block (the 8 bytes at `b`); `alpha1` = BC1's 3-colour + transparent mode is allowed
inline void Bc1Palette(const uint8_t *b, uint8_t pal[4][4], bool alpha1)
{
    uint16_t c0 = (uint16_t)(b[0] | b[1] << 8), c1 = (uint16_t)(b[2] | b[3] << 8);
    uint8_t a[3], c[3];
    Rgb565(c0, a);
    Rgb565(c1, c);
    for (int k = 0; k < 3; k++) {
        pal[0][k] = a[k];
        pal[1][k] = c[k];
    }
    if (c0 > c1 || !alpha1) {
        for (int k = 0; k < 3; k++) {
            pal[2][k] = (uint8_t)((2 * a[k] + c[k]) / 3);
            pal[3][k] = (uint8_t)((a[k] + 2 * c[k]) / 3);
        }
        pal[0][3] = pal[1][3] = pal[2][3] = pal[3][3] = 255;
    } else {
        for (int k = 0; k < 3; k++) {
            pal[2][k] = (uint8_t)((a[k] + c[k]) / 2);
            pal[3][k] = 0;
        }
        pal[0][3] = pal[1][3] = pal[2][3] = 255;
        pal[3][3] = 0;   // transparent black
    }
}

inline void Bc3AlphaPalette(const uint8_t *b, uint8_t pal[8])
{
    uint32_t a0 = b[0], a1 = b[1];
    pal[0] = (uint8_t)a0;
    pal[1] = (uint8_t)a1;
    if (a0 > a1) {
        for (uint32_t k = 1; k <= 6; k++)
            pal[1 + k] = (uint8_t)(((7 - k) * a0 + k * a1) / 7);
    } else {
        for (uint32_t k = 1; k <= 4; k++)
            pal[1 + k] = (uint8_t)(((5 - k) * a0 + k * a1) / 5);
        pal[6] = 0;
        pal[7] = 255;
    }
}

} // namespace bc_detail

// Decodes a w x h level of `format` (FMT_BC1/2/3) from `src` (rows of 4x4 blocks, `rowBytes` per block row) into
// `dst` (w * h * 4 bytes, B G R A).
inline void DecodeBcToBgra(Format format, const uint8_t *src, uint32_t rowBytes, uint32_t w, uint32_t h, uint8_t *dst)
{
    uint32_t blockBytes = format == FMT_BC1 ? 8 : 16;
    uint32_t bx = (w + 3) / 4, by = (h + 3) / 4;
    for (uint32_t y = 0; y < by; y++) {
        for (uint32_t x = 0; x < bx; x++) {
            const uint8_t *b = src + (size_t)y * rowBytes + (size_t)x * blockBytes;
            const uint8_t *cb = format == FMT_BC1 ? b : b + 8;
            uint8_t pal[4][4];
            bc_detail::Bc1Palette(cb, pal, format == FMT_BC1);
            uint32_t idx = (uint32_t)cb[4] | (uint32_t)cb[5] << 8 | (uint32_t)cb[6] << 16 | (uint32_t)cb[7] << 24;
            uint8_t alpha[16];
            if (format == FMT_BC2) {
                for (int i = 0; i < 16; i++) {
                    uint32_t n = (b[i >> 1] >> ((i & 1) * 4)) & 15;
                    alpha[i] = (uint8_t)(n * 17);
                }
            } else if (format == FMT_BC3) {
                uint8_t ap[8];
                bc_detail::Bc3AlphaPalette(b, ap);
                uint64_t bits = 0;
                for (int i = 0; i < 6; i++)
                    bits |= (uint64_t)b[2 + i] << (8 * i);
                for (int i = 0; i < 16; i++)
                    alpha[i] = ap[(bits >> (3 * i)) & 7];
            }
            for (uint32_t j = 0; j < 4; j++) {
                for (uint32_t i = 0; i < 4; i++) {
                    uint32_t px = x * 4 + i, py = y * 4 + j;
                    if (px >= w || py >= h)
                        continue;
                    const uint8_t *c = pal[(idx >> (2 * (j * 4 + i))) & 3];
                    uint8_t *d = dst + ((size_t)py * w + px) * 4;
                    d[0] = c[2];
                    d[1] = c[1];
                    d[2] = c[0];
                    d[3] = format == FMT_BC1 ? c[3] : alpha[j * 4 + i];
                }
            }
        }
    }
}

} // namespace webgpu
} // namespace gfx

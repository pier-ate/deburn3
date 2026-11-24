/* PC port: b3wma.dll, FFmpeg's WMA v2 decoder (libavcodec wmadec.c, LGPL 2.1+) behind a four-function C API.
 * Built by tools/portdeps.py from a pinned FFmpeg release (docs/research/pc-port.md "Audio"); port/audio/wma.cpp
 * demultiplexes the ASF and hands each media object to b3wma_decode. The DLL holds every LGPL line, so it can be
 * rebuilt or replaced on its own. */
#ifndef B3WMA_H
#define B3WMA_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(B3WMA_BUILD)
#define B3WMA_API __declspec(dllexport)
#elif defined(_WIN32)
#define B3WMA_API __declspec(dllimport)
#else
#define B3WMA_API __attribute__((visibility("default")))
#endif

typedef struct B3Wma B3Wma;

/* A decoder for one WMA v2 stream (format tag 0x161), from its WAVEFORMATEX fields and the extra bytes after it.
 * NULL if the format is not one the decoder takes. */
B3WMA_API B3Wma *b3wma_open(int channels, int sample_rate, int avg_bytes_per_sec, int block_align,
                            const unsigned char *extra, int extra_size);

/* Decodes one ASF media object (one or more whole blocks of block_align bytes). Returns the number of sample frames
 * written to *pcm (16-bit, interleaved, valid until the next call), 0 when the decoder holds the data back (the bit
 * reservoir), or < 0 on a damaged block (the rest of the object is skipped; decoding goes on with the next).
 * data == NULL (size 0) at the end of the stream returns the final, delayed frame. */
B3WMA_API int b3wma_decode(B3Wma *d, const unsigned char *data, int size, const short **pcm);

B3WMA_API void b3wma_close(B3Wma *d);

/* "FFmpeg <version> wmav2 (LGPL 2.1+)" */
B3WMA_API const char *b3wma_version(void);

#ifdef __cplusplus
}
#endif

#endif /* B3WMA_H */

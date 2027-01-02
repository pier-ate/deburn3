/* PC port: b3xmv.dll, the XMV movie decoder (the XDK's .xmv container with WMV2 video, decoded by FFmpeg's
 * wmv2 decoder; port/audio/ffmpeg/b3xmv.c, built by tools/portdeps.py build_xmv). LGPL 2.1 or later, as the FFmpeg
 * code inside. The port (port/platform/xmv.cpp) loads it on first use. */
#ifndef B3XMV_H
#define B3XMV_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(B3XMV_BUILD)
#define B3XMV_API __declspec(dllexport)
#elif defined(_WIN32)
#define B3XMV_API __declspec(dllimport)
#else
#define B3XMV_API __attribute__((visibility("default")))
#endif

typedef struct B3Xmv B3Xmv;

typedef struct B3XmvInfo {
    int width, height;        /* video size (0 = no video) */
    int duration_ms;          /* from the file header */
    int fps;                  /* from the first frames' time stamps (30 if unknown) */
    int audio_tracks;         /* audio streams in the file (not decoded: the game never enables them) */
} B3XmvInfo;

/* Opens an .xmv file (a host path); NULL if it is not one or the decoder fails. */
B3XMV_API B3Xmv *b3xmv_open(const char *path);
B3XMV_API void b3xmv_info(B3Xmv *x, B3XmvInfo *info);
/* Decodes the next video frame into `bgra` (width x height 32-bit pixels, B G R A in memory, A = 255; `pitch`
 * bytes per row). Returns 1 with *time_ms = the frame's time from the start of the file, 0 at the end of the file,
 * < 0 on an error. */
B3XMV_API int b3xmv_decode(B3Xmv *x, unsigned char *bgra, int pitch, unsigned *time_ms);
/* Back to the first frame (looping playback). */
B3XMV_API void b3xmv_rewind(B3Xmv *x);
B3XMV_API void b3xmv_close(B3Xmv *x);
B3XMV_API const char *b3xmv_version(void);

#ifdef __cplusplus
}
#endif
#endif /* B3XMV_H */

// PC port: reading the game disc straight from an Xbox disc image (docs/research/pc-port.md "Game folder").
//
// A read-only XDVDFS reader (port/platform/disc.cpp): the image is opened once, its directory tree is read once, and
// every read is a positioned read of the one shared handle. D: paths of the game are served from it when the disc is an
// image (port/include/port/gamefolder.h PortDiscSource); with an extracted folder everything stays plain files.
//
// Three views of one file: Win32 handles (the game's file code: CreateFile / ReadFile / SetFilePointer / GetFileSize /
// CloseHandle go through the Port* functions of xkernel.h, which pass real handles through), stdio-like
// PortVf* (the RenderWare audio and file code), and a memory read (the XBE).
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// 1 when D: is an image. Opens it (and logs) on the first call; 0 for a folder or no disc.
int PortDiscIsImage(void);

// An Xbox path ("d:\data\x.bin", "data/x.bin"; a drive other than D: is not a disc path) -> size, or -1 if the image has no such file.
long long PortDiscFileSize(const char *xboxPath);

// The whole file, malloc'ed (free()), *size set; NULL if missing. Used for default.xbe.
void *PortDiscReadAll(const char *xboxPath, size_t *size);

// Copy of a disc file under the cache folder (for readers that need a real path, the XMV decoder); the copy is kept
// and reused when its size matches. Returns the path (valid for the process) or NULL.
const char *PortDiscExtract(const char *xboxPath);

// stdio-like reads of D: files; other paths (and write modes) are plain fopen of PortMapPath. NULL if missing.
void *PortVfopen(const char *xboxPath, const char *mode);
size_t PortVfread(void *buf, size_t size, size_t n, void *f);
int PortVfseek(void *f, long off, int whence);
long PortVftell(void *f);
int PortVfclose(void *f);
char *PortVfgets(char *buf, int n, void *f);
int PortVfeof(void *f);
size_t PortVfwrite(const void *buf, size_t size, size_t n, void *f);   // plain files only
int PortVfputs(const char *s, void *f);
int PortVfflush(void *f);

#ifdef __cplusplus
}
#endif

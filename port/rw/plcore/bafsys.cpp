// PC port: RenderWare src/plcore/bafsys.c -- the engine's file function table (RwOsGetFileInterface), on the C
// runtime's stdio. Port: paths go through PortMapPath (port/platform/xapi.cpp) so the game's Xbox paths
// ("d:\data\..") reach the extracted disc, as the Xbox CRT's fopen did.
#include "../rwport.h"

#include <port/disc.h>

#include <stdio.h>
#include <windows.h>

extern "C" const char *PortMapPath(const char *in, char *out);

// the file handles are PortVf handles (port/platform/disc.cpp): plain files, or files read from a disc image
static void *PortFopen(const char *name, const char *mode) { return PortVfopen(name, mode); }
static int PortFclose(void *f) { return PortVfclose(f); }
static size_t PortFread(void *a, size_t s, size_t n, void *f) { return PortVfread(a, s, n, f); }
static size_t PortFwrite(const void *a, size_t s, size_t n, void *f) { return PortVfwrite(a, s, n, f); }
static char *PortFgets(char *b, int n, void *f) { return PortVfgets(b, n, f); }
static int PortFputs(const char *b, void *f) { return PortVfputs(b, f); }
static int PortFeof(void *f) { return PortVfeof(f); }
static int PortFseek(void *f, long o, int w) { return PortVfseek(f, o, w); }
static int PortFflush(void *f) { return PortVfflush(f); }
static long PortFtell(void *f) { return PortVftell(f); }

// RW 0x001DEEC0: does the file exist (open it for reading through the table)
static RwBool RwFexist(const char *name)
{
    void *f = RWSRCGLOBAL(fileFuncs).rwfopen(name, "rb");
    if (f)
        RWSRCGLOBAL(fileFuncs).rwfclose(f);
    return f != 0;
}

// RW 0x001DEEF0 _rwFileSystemOpen
RwBool _rwFileSystemOpen()
{
    RwFileFunctions &f = RWSRCGLOBAL(fileFuncs);
    f.rwfexist = RwFexist;
    f.rwfopen = PortFopen;
    f.rwfclose = PortFclose;
    f.rwfread = PortFread;
    f.rwfwrite = PortFwrite;
    f.rwfgets = PortFgets;
    f.rwfputs = PortFputs;
    f.rwfeof = PortFeof;
    f.rwfseek = PortFseek;
    f.rwfflush = PortFflush;
    f.rwftell = PortFtell;
    return 1;
}

// RW 0x001DEEB0 RwOsGetFileInterface (the game installs its own file device through it: InstallRwFileSystem)
extern "C" RwFileFunctions *RwOsGetFileInterface(void) { return &RWSRCGLOBAL(fileFuncs); }

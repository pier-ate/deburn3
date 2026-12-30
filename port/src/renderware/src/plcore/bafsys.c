/*
 * PC port: RenderWare's file functions (partial override: the original with one function replaced).
 */
#include <port/disc.h>

#define _rwFileSystemOpen _rwFileSystemOpen_original
#include PORT_ORIGINAL_TU
#undef _rwFileSystemOpen

/*
 * Replaced: the original hands out the C library's functions, which on the Xbox open the console's paths ("d:\data\..") on the
 * disc. Here a path leads into the game folder or into a disc image (port/platform/disc.cpp).
 */
RwBool _rwFileSystemOpen(void)
{
    _rwFileSystemOpen_original();
    RWSRCGLOBAL(fileFuncs).rwfopen = PortVfopen;
    RWSRCGLOBAL(fileFuncs).rwfclose = PortVfclose;
    RWSRCGLOBAL(fileFuncs).rwfread = PortVfread;
    RWSRCGLOBAL(fileFuncs).rwfwrite = PortVfwrite;
    RWSRCGLOBAL(fileFuncs).rwfgets = PortVfgets;
    RWSRCGLOBAL(fileFuncs).rwfputs = PortVfputs;
    RWSRCGLOBAL(fileFuncs).rwfeof = PortVfeof;
    RWSRCGLOBAL(fileFuncs).rwfseek = PortVfseek;
    RWSRCGLOBAL(fileFuncs).rwfflush = PortVfflush;
    RWSRCGLOBAL(fileFuncs).rwftell = (int (*)(void *))PortVftell;
    return TRUE;
}

/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/bafsys.c: the file functions the library calls through the engine.
 * Written from the game's code.
 */
#include "renderware/rwcore.h"
#include <stdio.h>

// GLOBAL: 0x0036C8A0
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/bafsys.c#1 $";

/* fread and fwrite are the same code but for what they call, so the library match cannot tell them apart */
// EXTERN: 0x002459A5
size_t __cdecl fread(void *addr, size_t size, size_t count, FILE *file);
// EXTERN: 0x00245861
size_t __cdecl fwrite(const void *addr, size_t size, size_t count, FILE *file);

// FUNCTION: 0x001DEEB0
RwFileFunctions *RwOsGetFileInterface(void)
{
    return &RWSRCGLOBAL(fileFuncs);
}

// FUNCTION: 0x001DEEC0
static RwBool _rwFileFExist(const RwChar *name)
{
    void  *file = RwFopen(name, "rb");
    RwBool exists = (file != NULL);

    if (file) {
        RwFclose(file);
    }
    return exists;
}

/* the C library's functions; the game then puts its own in their place (InstallRwFileSystem 0x001B3190) */
// FUNCTION: 0x001DEEF0
RwBool _rwFileSystemOpen(void)
{
    RWSRCGLOBAL(fileFuncs).rwfexist = _rwFileFExist;
    RWSRCGLOBAL(fileFuncs).rwfopen = (void *(*)(const RwChar *, const RwChar *))fopen;
    RWSRCGLOBAL(fileFuncs).rwfclose = (int (*)(void *))fclose;
    RWSRCGLOBAL(fileFuncs).rwfread = (size_t (*)(void *, size_t, size_t, void *))fread;
    RWSRCGLOBAL(fileFuncs).rwfwrite = (size_t (*)(const void *, size_t, size_t, void *))fwrite;
    RWSRCGLOBAL(fileFuncs).rwfgets = (RwChar *(*)(RwChar *, int, void *))fgets;
    RWSRCGLOBAL(fileFuncs).rwfputs = (int (*)(const RwChar *, void *))fputs;
    RWSRCGLOBAL(fileFuncs).rwfeof = (int (*)(void *))(feof);
    RWSRCGLOBAL(fileFuncs).rwfseek = (int (*)(void *, long, int))fseek;
    RWSRCGLOBAL(fileFuncs).rwfflush = (int (*)(void *))fflush;
    RWSRCGLOBAL(fileFuncs).rwftell = (int (*)(void *))ftell;
    return TRUE;
}

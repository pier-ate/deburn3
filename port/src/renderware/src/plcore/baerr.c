/*
 * PC port: RenderWare's errors (partial override: the original with one function replaced).
 */
#include <stdio.h>

#define RwErrorSet RwErrorSet_original
#include PORT_ORIGINAL_TU
#undef RwErrorSet

/* Replaced: the original keeps the error silently; the PC version also writes it to its log. */
RwError *RwErrorSet(RwError *code)
{
    fprintf(stderr, "deburn3: RenderWare error 0x%08X (plugin %d)\n", (unsigned)code->errorCode, (int)code->pluginID);
    return RwErrorSet_original(code);
}

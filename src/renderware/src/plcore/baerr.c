/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/baerr.c: the engine keeps the first error nobody has fetched yet.
 *
 * The function that fetches the error and clears it (RwErrorGet) is not in the game: the first error stays until the engine is started
 * again, and nobody reads it.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036CB20
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/baerr.c#1 $";

#define rwERRORCORE 0x80000000                  /* set in the codes of the core plugin */

// GLOBAL: 0x0041AC64
static RwModuleInfo errorModule;

#define RWERRORGLOBAL (RWPLUGINOFFSET(RwError, RwEngineInstance, errorModule.globalsOffset))

// FUNCTION: 0x001E16D0
void *_rwErrorOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    errorModule.globalsOffset = offset;
    errorModule.numInstances++;
    RWERRORGLOBAL->pluginID = 0;
    RWERRORGLOBAL->errorCode = E_RW_NOERROR;
    return instance;
}

// FUNCTION: 0x001E1700
void *_rwErrorClose(void *instance, RwInt32 offset, RwInt32 size)
{
    errorModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001E1710
RwError *RwErrorSet(RwError *code)
{
    if (RWERRORGLOBAL->pluginID == 0 && RWERRORGLOBAL->errorCode == E_RW_NOERROR) {
        if (code->errorCode & rwERRORCORE) {
            RWERRORGLOBAL->pluginID = 0;
        } else {
            RWERRORGLOBAL->pluginID = code->pluginID;
        }
        RWERRORGLOBAL->errorCode = code->errorCode;
    }
    return code;
}

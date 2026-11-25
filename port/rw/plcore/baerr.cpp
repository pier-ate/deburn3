// PC port: RenderWare src/plcore/baerr.c -- the engine's last-error slot (an engine module, plugin id 0x40F).
#include "../rwport.h"

#include <stdio.h>

extern RwModuleInfo errorModule;   // RW 0x0041AC64 (offset), 0x0041AC68 (instances)

static RwError *CurrentError() { return RwEngineGlobal<RwError>(errorModule.globalsOffset); }

// RW 0x001E16D0 _rwErrorOpen (engine plugin constructor)
void *_rwErrorOpen(void *instance, RwInt32 offset, RwInt32)
{
    errorModule.globalsOffset = offset;
    RwError *err = (RwError *)((RwUInt8 *)instance + offset);
    err->pluginID = 0;
    err->errorCode = E_RW_NOERROR;
    errorModule.numInstances++;
    return instance;
}

// RW 0x001E1700 _rwErrorClose
void *_rwErrorClose(void *instance, RwInt32, RwInt32)
{
    errorModule.numInstances--;
    return instance;
}

// RW 0x001E1710 RwErrorSet: keeps the first error since the last RwErrorGet. Codes with the top bit set are
// core errors, stored without the plugin id.
extern "C" RwError *RwErrorSet(RwError *code)
{
    if (errorModule.numInstances == 0)
        return code;   // port: before the error module is open there is no slot (the Xbox wrote into zeroes)
    RwError *err = CurrentError();
    if (err->pluginID == 0 && err->errorCode == E_RW_NOERROR) {
        if (!(code->errorCode & 0x80000000)) {
            *err = *code;
        } else {
            err->pluginID = 0;
            err->errorCode = code->errorCode;
        }
    }
    // port: RenderWare's release build is silent; report errors so start-up failures are visible
    fprintf(stderr, "deburn3: RenderWare error 0x%08X (plugin %d)\n", (unsigned)code->errorCode,
            (int)code->pluginID);
    return code;
}

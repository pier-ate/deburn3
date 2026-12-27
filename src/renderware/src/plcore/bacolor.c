/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/bacolor.c: of the colour module only its engine plugin is left.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036CC88
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/bacolor.c#1 $";

// GLOBAL: 0x0041AD20
static RwModuleInfo colorModule;

// FUNCTION: 0x001E3980
void *_rwColorOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    colorModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001E3990
void *_rwColorClose(void *instance, RwInt32 offset, RwInt32 size)
{
    colorModule.numInstances--;
    return instance;
}

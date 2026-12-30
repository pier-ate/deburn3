/*
 * RenderWare Audio, core: the start of the library, and the start and the end of each frame. The function that closes the library again
 * is not in the game; the modules' closers run only when one of them fails to open.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwacore.h"
#include "renderware/audio/rwafile.h"
#include "renderware/audio/rwalistener.h"
#include "renderware/audio/rwasound.h"
#include "renderware/audio/rwawave.h"
#include "renderware/rwcore.h"

#define NUMMODULES 17

typedef RwBool (*ClassCloseFn)(void);

/* also in rwawavesource.h, which needs the Xbox's headers */
// EXTERN: 0x001FEEB0
void   _rwaWaveQueueSetSilenceSize(RwUInt32 size);

/* does nothing; one of the game's functions, because the linker keeps one copy of equal ones */
// EXTERN: 0x00020CD0
void   _rwaMemoryClose(void);

static RwBool GraphicsStart(void);
static void   GraphicsStop(void);

// GLOBAL: 0x0041B404
RwaFileIsReadyCallBack _rwaFileIsReady = 0;
// GLOBAL: 0x0041B408
RwaFileCancelCallBack _rwaFileCancel = 0;
// GLOBAL: 0x0041B40C
static RwBool rwaOpen = 0;
/* used by nobody */
// GLOBAL: 0x0041B410
RwUInt32 _rwaUnknown41B410 = 0;
// GLOBAL: 0x0041B414
static RwMemoryFunctions *memoryFunctions = 0;
// GLOBAL: 0x0041B418
static RwUInt32 frameCount = 0;
// GLOBAL: 0x0041B41C
static RwBool inFrame = 0;
// GLOBAL: 0x0041B420
static RwBool graphicsAlreadyStarted = 0;

// GLOBAL: 0x00764170
RwUInt32 _rwaMemoryAlignment;

/* What RwaOpen returned: the program stores it here (0x14A4E0), nothing reads it. That it belongs to this file shows only in its place: behind the
   last variable of graphics (0x3C1064) and in front of the modules, the first object of this file's data, which is aligned to 8. */
// GLOBAL: 0x003C1068
RwBool _rwaOpenResult = TRUE;

// GLOBAL: 0x003C1070
RwaModule _rwaModules[NUMMODULES] = {
    {GraphicsStart, GraphicsStop},
    {_rwaFreeListOpen, _rwaFreeListClose},
    {_rwaHeapOpen, _rwaHeapClose},
    {_rwaUniqueIDOpen, _rwaUniqueIDClose},
    {_rwaListOpen, _rwaListClose},
    {_rwaTypeOpen, _rwaTypeClose},
    {_rwaClassOpen, _rwaClassClose},
    {_rwaObjectOpen, _rwaObjectClose},
    {_rwaInterfaceModuleOpen, _rwaInterfaceModuleClose},
    {_rwaWaveClassOpen, _rwaWaveClassClose},
    /* these two closers stand in each other's place */
    {_rwaWaveDictOpen, _rwaWaveClose},
    {_rwaWaveOpen, _rwaWaveDictClose},
    {_rwaSoundManagerOpen, _rwaSoundManagerClose},
    {_rwaListenerManagerOpen, _rwaListenerManagerClose},
    {_rwaFileModuleOpen, _rwaFileModuleClose},
    {_rwaObjectRefOpen, _rwaObjectRefClose},
    {_rwaTimerOpen, _rwaTimerClose},
};

// GLOBAL: 0x003C10F8
RwaOpenFn _rwaClassOpeners[1] = {(RwaOpenFn)_rwaPhysListenerClassOpen};
// GLOBAL: 0x003C10FC
RwaOpenFn _rwaInterfaceOpeners[3] = {
    (RwaOpenFn)_rwaDeviceInterfaceOpen,
    (RwaOpenFn)_rwaVoiceInterfaceOpen,
    (RwaOpenFn)_rwa3DVoiceInterfaceOpen,
};
// GLOBAL: 0x003C1108
RwaOpenFn _rwaWaveClassOpeners[1] = {(RwaOpenFn)_rwaNullWaveClassOpen};

/* The function that used these is not in the game. */
// GLOBAL: 0x003C110C
ClassCloseFn _rwaClassClosers[1] = {_rwaPhysListenerClassClose};
// GLOBAL: 0x003C1110
ClassCloseFn _rwaInterfaceClosers[3] = {_rwaDeviceInterfaceClose, _rwaVoiceInterfaceClose, _rwa3DVoiceInterfaceClose};
// GLOBAL: 0x003C111C
ClassCloseFn _rwaWaveClassClosers[1] = {_rwaNullWaveClassClose};

/* used by nobody */
// GLOBAL: 0x003C1120
RwChar _rwaNotImplemented[] = "Function %s not implemented";

// FUNCTION: 0x001F56A0
void RwaSetFileIsReadyCallBack(RwaFileIsReadyCallBack callBack)
{
    _rwaFileIsReady = callBack;
}

// FUNCTION: 0x001F56B0
void RwaSetFileCancelCallBack(RwaFileCancelCallBack callBack)
{
    _rwaFileCancel = callBack;
}

// FUNCTION: 0x001F56C0
static RwBool GraphicsStart(void)
{
    if (!graphicsAlreadyStarted) {
        void *displayID;

        if (!RwEngineInit(memoryFunctions, 0, 0x400)) {
            return FALSE;
        }
        displayID = (void *)1;
        if (!RwEngineOpen(&displayID)) {
            RwEngineTerm();
            return FALSE;
        }
        if (!RwEngineStart()) {
            RwEngineClose();
            RwEngineTerm();
            return FALSE;
        }
    }
    return TRUE;
}

// FUNCTION: 0x001F5720
static void GraphicsStop(void)
{
    if (!graphicsAlreadyStarted) {
        RwEngineStop();
        RwEngineClose();
        RwEngineTerm();
    }
}

/* after a failure the modules opened so far are closed, the last one first */
// FUNCTION: 0x001F5740
static RwBool ModulesOpen(RwaModule *modules, RwUInt32 num, RwBool (*onOpen)(RwaModule *module, RwUInt32 index),
                          void (*onClose)(RwaModule *module, RwUInt32 index))
{
    RwBool   opened;
    RwUInt32 i = 0;

    while (i < num) {
        opened = modules[i].open();
        if (!opened) {
            goto failed;
        }
        if (onOpen) {
            opened = onOpen(&modules[i], i);
        }
        i++;
        if (!opened) {
            goto failed;
        }
    }
    return TRUE;

failed:
    for (; i > 0; i--) {
        modules[i - 1].close();
        if (onClose) {
            onClose(&modules[i - 1], i - 1);
        }
    }
    return FALSE;
}

/* the memory comes after the graphics: only then RenderWare has its functions */
// FUNCTION: 0x001F57B0
static RwBool ModuleOpened(RwaModule *module, RwUInt32 index)
{
    if (module->open == GraphicsStart) {
        if (!memoryFunctions) {
            memoryFunctions = RwOsGetMemoryInterface();
        }
        return _rwaMemoryOpen(memoryFunctions) == TRUE;
    }
    return TRUE;
}

// FUNCTION: 0x001F57F0
static void ModuleClosed(RwaModule *module, RwUInt32 index)
{
    if (module->close == GraphicsStop) {
        _rwaMemoryClose();
    }
}

// FUNCTION: 0x001F5810
void RwaBeginFrame(void)
{
    inFrame = TRUE;
    _rwaSoundManagerTick();
    _rwaObjectForAllBeginFrame(_rwaObjectGetRoot(), FALSE);
    _rwaSoundManagerUpdate();
}

// FUNCTION: 0x001F5840
void RwaEndFrame(void)
{
    _rwaObjectForAllEndFrame(_rwaObjectGetRoot(), FALSE);
    inFrame = FALSE;
    frameCount++;
}

// FUNCTION: 0x001F5870
RwUInt32 _rwaGetFrameCount(void)
{
    return frameCount;
}

// FUNCTION: 0x001F5880
RwBool RwaRegisterClasses(void)
{
    if (_rwaInterfaceOpenAll(_rwaInterfaceOpeners, 3) == TRUE && _rwaInterfaceOpenAll(_rwaClassOpeners, 1) == TRUE
        && _rwaInterfaceOpenAll(_rwaWaveClassOpeners, 1) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

/* bytes of a value; 0 = not known. Kind 0x800 stands where a double is to be expected, but has 4 like the float. */
// FUNCTION: 0x001F58C0
RwUInt32 _rwaTypeValueGetSize(RwUInt32 kind)
{
    switch ((RwInt32)kind) {
    case rwaTYPEKINDUINT8:
    case rwaTYPEKINDINT8:
        return 1;
    case rwaTYPEKINDUINT16:
    case rwaTYPEKINDINT16:
        return 2;
    case rwaTYPEKINDUINT32:
    case rwaTYPEKINDINT32:
        return 4;
    case rwaTYPEKINDUINT64:
    case rwaTYPEKINDINT64:
        return 8;
    case rwaTYPEKINDUINT128:
    case rwaTYPEKINDINT128:
        return 16;
    case rwaTYPEKINDREAL:
        return 4;
    case rwaTYPEKIND800:
        return 4;
    case rwaTYPEKINDPOINTER:
        return 4;
    case rwaTYPEKINDSTRUCT:
        return 4;
    default:
        return 0;
    }
}

// FUNCTION: 0x001F5990
RwBool RwaOpen(RwMemoryFunctions *memFuncs, RwBool graphicsStarted)
{
    _rwaMemoryAlignment = 16;
    graphicsAlreadyStarted = graphicsStarted;
    memoryFunctions = memFuncs;
    if (ModulesOpen(_rwaModules, NUMMODULES, ModuleOpened, ModuleClosed) == TRUE) {
        inFrame = FALSE;
        frameCount = 0;
        rwaOpen = TRUE;
        _rwaWaveQueueSetSilenceSize(0x10000);
        return TRUE;
    }
    return FALSE;
}

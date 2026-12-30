/*
 * RenderWare Audio: the start of the library (the function that closes it is not in the game), and the start and the end of each frame.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 */
#ifndef RENDERWARE_AUDIO_RWACORE_H
#define RENDERWARE_AUDIO_RWACORE_H

#include "renderware/audio/rwaobject.h"

/* RenderWare's file functions (RwOsGetFileInterface) may work in the background. These two complete them; the application must set
   both before it reads a file, they are called without a check. */
/* TRUE = nothing is going on for the file any more. The game's function gives the state of its file: 1 open, 2 busy, 3 error (EFileState,
   cg1/hddfile.h). The second argument, 0 everywhere, says there whether to wait. */
typedef RwBool (*RwaFileIsReadyCallBack)(void *file, RwUInt32 unknown);
#define rwaFILEISBUSY    2
#define rwaFILEISINERROR 3
/* gives up what is going on */
typedef void   (*RwaFileCancelCallBack)(void *file);

/* one part of the library */
typedef struct RwaModule {
    RwBool (*open)(void);               /* FALSE = failed */
    void   (*close)(void);
} RwaModule;

/* opens a class or an interface; the real ones give a pointer, NULL = failed */
typedef RwBool (*RwaOpenFn)(void);

/* the part "interfaces" of the library (core/rwainterface.c) */
// EXTERN: 0x001FD2C0
RwBool _rwaInterfaceModuleOpen(void);
// EXTERN: 0x001FD710
void   _rwaInterfaceModuleClose(void);
/* calls the functions of a list, open or close; FALSE as soon as one of them gives FALSE, and those before it are not undone */
// EXTERN: 0x001FD300
RwBool _rwaInterfaceOpenAll(const RwaOpenFn *functions, RwUInt32 num);

/* 16, a power of two: what stands behind another in a block of memory begins at a multiple of it. W RwaOpen, R _rwaStreamHeaderParse */
// GLOBAL: 0x00764170
extern RwUInt32 _rwaMemoryAlignment;

/* R rwawavedictread.c, rwafile.c, 0x201CA0 */
// GLOBAL: 0x0041B404
extern RwaFileIsReadyCallBack _rwaFileIsReady;
/* R rwafile.c */
// GLOBAL: 0x0041B408
extern RwaFileCancelCallBack  _rwaFileCancel;

// EXTERN: 0x001F56A0
void     RwaSetFileIsReadyCallBack(RwaFileIsReadyCallBack callBack);
// EXTERN: 0x001F56B0
void     RwaSetFileCancelCallBack(RwaFileCancelCallBack callBack);
/* memFuncs NULL: RenderWare's. graphicsStarted FALSE: the library starts RenderWare's graphics itself */
// EXTERN: 0x001F5990
RwBool   RwaOpen(RwMemoryFunctions *memFuncs, RwBool graphicsStarted);
/* the classes that are not part of RwaOpen: the listener of the hardware (RwaPhysListener), the interfaces, the null waves */
// EXTERN: 0x001F5880
RwBool   RwaRegisterClasses(void);
// EXTERN: 0x001F5810
void     RwaBeginFrame(void);
// EXTERN: 0x001F5840
void     RwaEndFrame(void);
// EXTERN: 0x001F5870
RwUInt32 _rwaGetFrameCount(void);

#endif /* RENDERWARE_AUDIO_RWACORE_H */

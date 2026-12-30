/*
 * RenderWare Audio: reading files in the background, for streams.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 *
 * One request is served at a time; the others wait in a list. A request is taken further by _rwaFileRequestPoll, which asks
 * _rwaFileIsReady (rwacore.h) whether RenderWare's file function has finished. Data comes in whole sectors: straight to its place, or by
 * way of one buffer of a sector, whose content is remembered for the next request.
 */
#ifndef RENDERWARE_AUDIO_RWAFILE_H
#define RENDERWARE_AUDIO_RWAFILE_H

#include "renderware/audio/rwabase.h"

#define rwaFILESECTORSIZE 2048

typedef struct RwaFile {
    RwUInt32 type;                      /* +0x00, rwaFILETYPENAME */
    RwUInt32 access;                    /* +0x04, from the caller, never read here. The name is a guess */
    RwUInt32 pad08;                     /* +0x08, W 0 */
    void    *handle;                    /* +0x0C, of RenderWare's file functions */
} RwaFile;                              /* 0x10 */

#define rwaFILETYPENAME 2               /* a file given by its name, the only type that _rwaFileOpen opens */

/* size: bytes; status: rwaFILESTATUS*; event: rwaFILEEVENTSTART, or the rwaFILEPENDING* that has just been done */
typedef void (*RwaFileCallBack)(void *handle, RwUInt32 size, RwUInt32 status, RwUInt32 event, void *data);

#define rwaFILESTATUSOK     2
#define rwaFILESTATUSFAILED 4

#define rwaFILEEVENTSTART   1
#define rwaFILEEVENTOPENED  2           /* = rwaFILEPENDINGOPEN: the file is open */
#define rwaFILEEVENTREAD    5           /* = rwaFILEPENDINGREAD: a read is done; 4 (a seek) has no name here. W _rwaFileRequestPoll */

/* the start of every piece of a RenderWare stream */
typedef struct RwaFileChunkHeader {
    RwUInt32 type;                      /* +0x00 */
    RwUInt32 size;                      /* +0x04 */
    RwUInt32 version;                   /* +0x08 */
} RwaFileChunkHeader;                   /* 0x0C */

typedef struct RwaFileJob {
    RwLLLink                link;       /* +0x00, in the list of those that wait */
    RwUInt32                state;      /* +0x08, rwaFILEJOB* */
    RwUInt32                position;   /* +0x0C, in the file */
    RwUInt32                size;       /* +0x10 */
    RwUInt32                bytesLeft;  /* +0x14 */
    RwUInt8                *dst;        /* +0x18 */
    void                   *handle;     /* +0x1C */
    RwUInt32                pad20;      /* +0x20, W 0 */
    RwUInt32                bytesRead;  /* +0x24, W the size with rwaFILEEVENTOPENED, which is always 0; never read */
    RwUInt32                readPosition;   /* +0x28, the read that is going on */
    RwUInt32                readSize;       /* +0x2C */
    RwUInt8                *readDst;        /* +0x30 */
    struct RwaFileRequest  *request;    /* +0x34, whose job it is */
    RwaFileCallBack         callBack;   /* +0x38 */
    void                   *data;       /* +0x3C */
} RwaFileJob;                           /* 0x40 */

#define rwaFILEJOBIDLE    1
#define rwaFILEJOBWAITING 2
#define rwaFILEJOBACTIVE  3
#define rwaFILEJOBREADING 4
#define rwaFILEJOBSEEKING 5

typedef struct RwaFileRequest {
    RwaFile            *file;           /* +0x00 */
    RwaFileJob          job;            /* +0x04 */
    RwUInt32            kind;           /* +0x44, rwaFILEREQUEST* */
    RwaFileCallBack     callBack;       /* +0x48 */
    void               *data;           /* +0x4C */
    RwUInt32            chunkType;      /* +0x50, the wanted one */
    RwaFileChunkHeader *chunkHeader;    /* +0x54 */
    RwBool              skipping;       /* +0x58, a chunk of another type is being passed */
    RwUInt32            pending;        /* +0x5C, rwaFILEPENDING*: the function of RenderWare that is going on */
    RwUInt32            pendingSize;    /* +0x60, what it returned; for a read the size asked for, whatever came */
} RwaFileRequest;                       /* 0x64 */

#define rwaFILEREQUESTNONE  0
#define rwaFILEREQUESTOPEN  1
#define rwaFILEREQUESTCHUNK 2
#define rwaFILEREQUESTREAD  3

#define rwaFILEPENDINGNONE 1
#define rwaFILEPENDINGOPEN 2
#define rwaFILEPENDINGSEEK 4
#define rwaFILEPENDINGREAD 5

// EXTERN: 0x001FCD90
RwBool   _rwaFileModuleOpen(void);
// EXTERN: 0x001FCA00
void     _rwaFileModuleClose(void);
/* the callback comes with the next _rwaFileRequestPoll */
// EXTERN: 0x001FD130
RwaFile *_rwaFileOpen(RwaFile *file, RwaFileRequest *request, RwUInt32 type, RwUInt32 access, const RwChar *name, RwaFileCallBack callBack,
                      void *data);
/* closes the file of the request */
// EXTERN: 0x001FD1D0
void     _rwaFileClose(RwaFileRequest *request);
// EXTERN: 0x001FC9A0
void     _rwaFileSeek(RwaFileRequest *request, RwUInt32 position, RwaFileCallBack callBack, void *data);
/* where the next read begins */
// EXTERN: 0x001FC9F0
RwUInt32 _rwaFileGetPosition(const RwaFileRequest *request);
/* size bytes from where the last read or seek ended */
// EXTERN: 0x001FCFB0
void     _rwaFileRead(RwaFileRequest *request, void *dst, RwUInt32 size, RwaFileCallBack callBack, void *data);
/* reads the header of a chunk */
// EXTERN: 0x001FD280
void     _rwaFileReadChunkHeader(RwaFileRequest *request, RwaFileChunkHeader *header, RwaFileCallBack callBack, void *data);
/* passes over chunks up to one of the given type and reads its header */
// EXTERN: 0x001FD230
void     _rwaFileFindChunk(RwaFile *file, RwaFileRequest *request, RwUInt32 type, RwaFileChunkHeader *header, RwaFileCallBack callBack,
                           void *data);
// EXTERN: 0x001FCFA0
void     _rwaFileRequestCancel(RwaFileRequest *request);
/* calls the callback of what has just been finished. TRUE = nothing was going on, or it is finished now; but a request of several reads may
   have begun its next one */
// EXTERN: 0x001FCD40
RwBool   _rwaFileRequestPoll(RwaFileRequest *request);

#endif /* RENDERWARE_AUDIO_RWAFILE_H */

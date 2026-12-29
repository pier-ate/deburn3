/*
 * RenderWare Audio: streams.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 *
 * The object (stream/rwastream.c) only posts commands, under the semaphore 0x76411C. The engine (stream/rwastreameng.c), a member of the
 * object at 0xEC, carries them out at the end of each frame with a graph of nodes (rwanode.h): stream source -> (fan-out, if there are
 * several substreams) -> (a converter, if the voices cannot play the format) -> a wave source for each substream. The stream source's
 * file (stream/rwafilestream.c) is read in the background. docs/research/xbox-platform.md describes the .rws file.
 *
 * A stream file has segments, one behind the other, each with an own name and length. All have the same substreams (the game calls them
 * layers), which play at the same time; their data takes turns, one buffer of each. A stereo stream of the game has two, the left and the
 * right side (CStreamVoice::AttachVoices, cg1/audio/audioengine.cpp, asks for the voice of each).
 */
#ifndef RENDERWARE_AUDIO_RWASTREAM_H
#define RENDERWARE_AUDIO_RWASTREAM_H

#include "renderware/audio/rwafile.h"
#include "renderware/audio/rwanode.h"
#include "renderware/audio/rwamix.h"
#include "renderware/audio/rwawave.h"

/* ---- the header of a stream file (chunk 0x80E), as _rwaStreamHeaderParse leaves it: all pointers go into the same block -------------- */

typedef struct RwaStreamCue {
    RwaUniqueID id;                     /* +0x00 */
    RwUInt32    pad0C[2];               /* +0x0C */
} RwaStreamCue;                         /* 0x14 */

typedef struct RwaStreamSegment {
    RwaUniqueID   id;                   /* +0x00 */
    RwUInt32     *substreamSizes;       /* +0x0C, bytes of each substream's data without what fills up the last buffer */
    RwUInt32      numCues;              /* +0x10 */
    RwaStreamCue *cues;                 /* +0x14 */
    RwUInt32      size;                 /* +0x18, bytes of all substreams, whole buffers */
    RwUInt32      offset;               /* +0x1C, from the beginning of the data */
} RwaStreamSegment;                     /* 0x20 */

typedef struct RwaSubstream {
    RwaUniqueID    id;                  /* +0x00 */
    RwUInt32       samplesPerBlock;     /* +0x0C, 64 for ADPCM */
    RwUInt32       pad10;               /* +0x10 */
    RwaWaveFormat *format;              /* +0x14 */
    RwUInt16       pieceSize;           /* +0x18, bytes of one channel before the next one's follow, 4 for ADPCM; FileStreamCopy reads it */
    RwUInt16       bytesPerBlock;       /* +0x1A, of one channel, 36 for ADPCM */
    RwUInt16       interleave;          /* +0x1C, how many such pieces of a channel are in a buffer */
    RwUInt16       pad1E;               /* +0x1E */
    RwUInt32       bufferSize;          /* +0x20, bytes of all channels */
    RwUInt32       bufferOffset;        /* +0x24, of its part in a buffer of the stream source; the fan-out reads it */
} RwaSubstream;                         /* 0x28 */

typedef struct RwaStreamHeader {
    RwaUniqueID       id;               /* +0x00 */
    RwUInt32          numSegments;      /* +0x0C */
    RwaStreamSegment *segments;         /* +0x10 */
    RwUInt32          numSubstreams;    /* +0x14 */
    RwaSubstream     *substreams;       /* +0x18 */
    RwUInt32          pad1C;            /* +0x1C */
    RwUInt32          bufferSize;       /* +0x20, bytes of one buffer with all substreams */
    RwUInt32          dataOffset;       /* +0x24, in the file */
    RwUInt32          pad28;            /* +0x28 */
} RwaStreamHeader;                      /* 0x2C, the rest of the block follows */

/* sets the pointers of a header that has just been read (in the file they only say whether something is there); NULL if a substream's codec is
   unknown */
// EXTERN: 0x00209BF0
RwaStreamHeader *_rwaStreamHeaderParse(RwaStreamHeader *header);
/* empty ones (stream/rwastreaminit.c) */
// EXTERN: 0x00209F70
void             _rwaStreamSegmentInitialize(RwaStreamSegment *segment);
// EXTERN: 0x00209F90
void             _rwaSubstreamInitialize(RwaSubstream *substream);
// EXTERN: 0x00209FC0
void             _rwaStreamHeaderInitialize(RwaStreamHeader *header);

/* ---- a ring of what is to be read (stream/rwaringbuffer.c) -------------------------------------------------------------------------- */

/* It has a lock because the library allows for a second thread that takes the requests out. In this game there is none: the file's callbacks
   come from _rwaFileRequestPoll, in the thread that calls RwaBeginFrame and RwaEndFrame. The game's own disc thread only fills the buffers. */

typedef union RwaRingEntry {
    RwUInt32 words[5];                  /* stream/rwaringbuffer.c copies them by their numbers */
    struct {
        RwUInt32 unused;                /* +0x00, always 0 */
        void    *volatile dst;          /* +0x04, of a read */
        volatile RwUInt32 size;         /* +0x08, of a read */
        volatile RwUInt32 position;     /* +0x0C, of a seek */
        volatile RwUInt32 kind;         /* +0x10, bits rwaFILESTREAMREQUEST*, 0 = none or done */
    };
} RwaRingEntry;                         /* 0x14 */

#define rwaFILESTREAMREQUESTSEEK 1
#define rwaFILESTREAMREQUESTREAD 4

typedef struct RwaRing {
    RwaRingEntry *entries;              /* +0x00 */
    RwUInt16      size;                 /* +0x04 */
    RwUInt16      write;                /* +0x06, index of the next free entry */
    RwUInt16      read;                 /* +0x08, index of the oldest entry */
    RwUInt16      full;                 /* +0x0A, tells full from empty when both indices are the same */
    void         *lock;                 /* +0x0C, HANDLE of a semaphore */
} RwaRing;                              /* 0x10 */

#define RwaRingIsEmpty(ring) ((ring)->write == (ring)->read && !(ring)->full)

/* NULL if there is no semaphore */
// EXTERN: 0x00209A40
RwaRing *_rwaRingInitialize(RwaRing *ring, RwaRingEntry *entries, RwUInt16 size);
// EXTERN: 0x00209A80
void     _rwaRingDeinitialize(RwaRing *ring);
/* FALSE if it is full; the arguments are the words 1, 2, 3, 0 and 4 of the entry */
// EXTERN: 0x00209A90
RwBool   _rwaRingPut(RwaRing *ring, RwUInt32 word1, RwUInt32 word2, RwUInt32 word3, RwUInt32 word0, RwUInt32 word4);
/* FALSE if it is empty */
// EXTERN: 0x00209B30
RwBool   _rwaRingGet(RwaRing *ring, RwaRingEntry *entry);
// EXTERN: 0x00209BC0
void     _rwaRingFlush(RwaRing *ring);

/* ---- the reader of a stream file (stream/rwafilestream.c) as the stream source uses it ------------------------------------------------- */

struct RwaFileStream;

/* one buffer of the stream; the array of them is a ring */
typedef struct RwaFileStreamEntry {
    RwaStreamSegment *segment;          /* +0x00 */
    RwUInt32          buffer;           /* +0x04, how many buffers of the segment are in front of it */
    RwUInt32          start;            /* +0x08, where in the buffer the wanted data begins, as a part of it: 0x80000000 = the middle */
    RwUInt32          position;         /* +0x0C, how much of it has been given on or copied, in the same way */
    volatile RwUInt32 flags;            /* +0x10, rwaFILESTREAMENTRY* */
} RwaFileStreamEntry;                   /* 0x14 */

#define rwaFILESTREAMENTRYFREE    0x01
#define rwaFILESTREAMENTRYFULL    0x02
#define rwaFILESTREAMENTRYUSED    0x04  /* somebody has it; in the first ring also: it must be copied to the second */
#define rwaFILESTREAMENTRYREADING 0x08
#define rwaFILESTREAMENTRYLAST    0x10  /* the last one of its segment, and not whole; only set for a looped stream */

/* the padXX are what stream/rwastreamsource.c calls the members; it copies them all as numbers */
typedef struct RwaFileStreamParams {
    union {
        RwUInt32            pad00;
        void             *(*mallocFn)(size_t size, void *data);
    };                                  /* +0x00, for the header */
    union {
        RwUInt32            pad04;
        void              (*freeFn)(void *mem, void *data);
    };                                  /* +0x04 */
    union {
        RwUInt32            pad08;
        void               *memoryData;
    };                                  /* +0x08, second argument of both */
    union {
        RwUInt32            pad0C;
        RwaWaveFormat      *format;
    };                                  /* +0x0C, of rwaSTREAMFILEFORMAT; not read */
    union {
        RwUInt32            pad10;
        RwChar             *fileName;
    };                                  /* +0x10, its slashes are changed */
    union {
        RwUInt32            pad14;
        RwUInt32            kind;
    };                                  /* +0x14, rwaSTREAMFILE*: only a name is possible */
    union {
        RwUInt32            pad18;
        const RwUUID       *uuid;
    };                                  /* +0x18, the stream in the file, NULL = the first */
    union {
        RwUInt32            pad1C;
        RwChar             *name;
    };                                  /* +0x1C, the same by its name */
    union {
        RwUInt32            pad20;
        RwUInt32            refillLevel;
    };                                  /* +0x20, more are read when no more than this many buffers are in use,
                                           0 = half of them */
    union {
        RwUInt32            pad24;
        RwUInt32            maxRead;
    };                                  /* +0x24, how many buffers are read at once, 0 = half of them */
    union {
        RwUInt32            pad28;
        RwUInt32            memorySize;
    };                                  /* +0x28, bytes for the buffers, 0 = room for maxRead of them, or two */
    union {
        RwUInt32            pad2C;
        void               *memory;
    };                                  /* +0x2C, the buffers, NULL = from the library */
    union {
        RwUInt32            pad30;
        RwaFileStreamEntry *entries;
    };                                  /* +0x30, their descriptions, NULL = behind the buffers. The caller's own have room for the
                                           positions and buffer descriptions behind them. StreamSourceDefaultParams does not set it */
    union {
        RwUInt32            pad34;
        RwUInt32            numBuffers2;
    };                                  /* +0x34, the number of buffers in the second ring, 0 = none. Nor this */
    union {
        RwUInt32            pad38;
        RwUInt32            memorySize2;
    };                                  /* +0x38, bytes for them */
    union {
        RwUInt32            pad3C;
        void               *memory2;
    };                                  /* +0x3C, they themselves, NULL = from the library */
    union {
        RwUInt32            pad40;
        RwUInt32            memoryKind;
    };                                  /* +0x40, rwaFILESTREAMMEMORYBUFFERSONLY or anything else. Nor this */
    /* called when the file is open: failed != 0 if it could not be */
    void   (*openCallBack)(struct RwaFileStream *stream, RwUInt32 failed, void *data);  /* +0x44 */
    void    *openCallBackData;          /* +0x48 */
} RwaFileStreamParams;                  /* 0x4C */

/* memoryKind: memorySize and memorySize2 are for the buffers alone. With any other value (the game's streams have 1) they include the
   descriptions of the buffers. */
#define rwaFILESTREAMMEMORYBUFFERSONLY 2

/* failed: 0 = the stream is open, 5 = a read failed, 6 = the file or the next stream in it is not there, else the status with bit 0 set */
typedef void (*RwaFileStreamOpenCallBack)(struct RwaFileStream *stream, RwUInt32 failed, void *data);

/* the first bytes of the header chunk */
typedef struct RwaStreamHeaderSizes {
    RwUInt32 headerSize;                /* +0x00, of what follows these five words */
    RwUInt32 pad04;                     /* +0x04 */
    RwUInt32 uuidSize;                  /* +0x08 */
    RwUInt32 pad0C;                     /* +0x0C */
    RwUInt32 nameSize;                  /* +0x10 */
} RwaStreamHeaderSizes;                 /* 0x14 */

typedef struct RwaFileStream {
    RwUInt32              pad000;       /* +0x000, W 0 */
    RwaFile               file;         /* +0x004 */
    RwUInt32              pad014[5];    /* +0x014 */
    RwaFileRequest        request;      /* +0x028 */
    RwUInt32              pad08C[2];    /* +0x08C */
    RwaFileChunkHeader    chunk;        /* +0x094 */
    RwaRing               requests;     /* +0x0A0, what is to be read next */
    RwaRingEntry          requestEntries[3];    /* +0x0B0 */
    RwaRingEntry          next;         /* +0x0EC, the oldest of them, taken out of the ring */
    RwUInt32              end;          /* +0x100, how much of the segment's last buffer is data (as RwaFileStreamEntry.position), or
                                           rwaFILESTREAMWHOLEBUFFER */
    RwUInt32              lastStart;    /* +0x104, start, as the buffers asked for so far have it */
    RwUInt32              start;        /* +0x108, where in the first buffer the wanted data begins */
    RwUInt32              buffersLeft;  /* +0x10C, not yet asked for, of the segment */
    RwUInt32              segmentBuffersLeft;   /* +0x110 (0x16C of the stream source), buffers of the segment that are not yet given on;
                                           0 = the segment's last has been. A looped stream sets it anew as soon as the last has been asked
                                           for, so there it is too low */
    RwUInt32              numSegmentBuffers;    /* +0x114 */
    void               *(*mallocFn)(size_t size, void *data);   /* +0x118 */
    void                (*freeFn)(void *mem, void *data);       /* +0x11C */
    void                 *memoryData;   /* +0x120 */
    RwaFileStreamOpenCallBack openCallBack;     /* +0x124 */
    void                 *openCallBackData;     /* +0x128 */
    RwaStreamHeader      *header;       /* +0x12C (0x188), from mallocFn */
    RwaStreamHeaderSizes  sizes;        /* +0x130 */
    RwaUniqueID           wanted;       /* +0x144, the stream to look for */
    RwaStreamSegment     *segment;      /* +0x150, that is being read */
    RwaStreamSegment     *nextSegment;  /* +0x154 (0x1B0) */
    RwUInt8              *memory;       /* +0x158, the buffers */
    RwaFileStreamEntry   *entries;      /* +0x15C (0x1B8), a ring; the names of the indices are guesses: */
    RwUInt32              nextAsked;    /* +0x160, the next buffer to be asked for */
    volatile RwUInt32     current;      /* +0x164 (0x1C0), the next that the file fills */
    volatile RwUInt32     oldestUsed;   /* +0x168, the oldest that is not free */
    volatile RwUInt32     nextGiven;    /* +0x16C, the next to be given on */
    volatile RwUInt32     nextCopied;   /* +0x170, the next to be copied to the second ring */
    RwUInt32              memorySize;   /* +0x174, bytes of the buffers */
    RwUInt32              numBuffers;   /* +0x178 (0x1D4) */
    RwUInt8              *memory2;      /* +0x17C, the second ring: buffers without a gap between the segments' ends and beginnings */
    RwaFileStreamEntry   *entries2;     /* +0x180, used with rwaFILESTREAMFLAGCOPYING */
    RwUInt32              memorySize2;  /* +0x184 */
    volatile RwUInt32     nextFilled2;  /* +0x188 */
    volatile RwUInt32     current2;     /* +0x18C, index in it; volatile, as the other indices and flags: the library allows for a second
                                           thread that writes them, and its code reads them again each time (0x202D5D, 0x2035A0, 0x208F64) */
    RwUInt32              numBuffers2;  /* +0x190 */
    RwUInt32              memoryKind;   /* +0x194 */
    RwUInt32              maxRead;      /* +0x198, buffers at once */
    RwUInt32              refillLevel;  /* +0x19C, more are read when no more than this many buffers are in use */
    volatile RwUInt32     flags;        /* +0x1A0 (0x1FC), rwaFILESTREAMFLAG* */
    void                 *lock;         /* +0x1A4, HANDLE of a semaphore for the indices and entries */
    RwUInt32              closeResult;  /* +0x1A8 */
    RwaBufferPosition    *positions;    /* +0x1AC (0x208), one for each buffer */
    RwaBufferDesc        *buffers;      /* +0x1B0 (0x20C) */
} RwaFileStream;                        /* 0x1B4 */

#define rwaFILESTREAMWHOLEBUFFER         0xFFFFFFFF

#define rwaFILESTREAMFLAGUSERMEMORY      0x000001   /* memory is the caller's */
#define rwaFILESTREAMFLAGUSERMEMORY2     0x000002
#define rwaFILESTREAMFLAGFOUND           0x000008   /* the file is open */
/* one of these while the file does something, set before the request and taken away in its callback */
#define rwaFILESTREAMFLAGREADING         0x000010
#define rwaFILESTREAMFLAGOPENING         0x000020   /* also: looking for the next stream */
#define rwaFILESTREAMFLAGSEEKING         0x000040
#define rwaFILESTREAMFLAGFINDINGSTREAM   0x000080
#define rwaFILESTREAMFLAGREADINGSIZES    0x000100
#define rwaFILESTREAMFLAGREADINGHEADER   0x000200
#define rwaFILESTREAMFLAGFINDINGDATA     0x000400
#define rwaFILESTREAMFLAGREADINGDATA     0x000800
#define rwaFILESTREAMFLAGREADINGID       0x001000
#define rwaFILESTREAMFLAGCLOSED          0x002000
#define rwaFILESTREAMFLAGFLUSHING        0x004000
#define rwaFILESTREAMFLAGLOOPED          0x008000
#define rwaFILESTREAMFLAGOPEN            0x010000
#define rwaFILESTREAMFLAGCOPYING         0x020000   /* the second ring is in use */
#define rwaFILESTREAMFLAGCLOSING         0x040000
#define rwaFILESTREAMFLAGPREPARED        0x100000   /* the header is there; the next callback begins the reading */
#define rwaFILESTREAMFLAGUSERENTRIES     0x200000
#define rwaFILESTREAMFLAGSBUSY           0x005FF0

// EXTERN: 0x002023D0
void     *_rwaStreamHeaderMalloc(size_t size, void *data);
// EXTERN: 0x00202410
void      _rwaStreamHeaderFree(void *mem, void *data);
// EXTERN: 0x00202450
void      RwaFileStreamDefaultParams(RwaFileStreamParams *params);
// EXTERN: 0x002025A0
void      RwaFileStreamClose(RwaFileStream *stream);
/* the index of a segment; 0 also if there is none of that name */
// EXTERN: 0x002025B0
RwUInt32  _rwaFileStreamFindSegmentByUUID(RwaFileStream *stream, const RwUUID *uuid);
// EXTERN: 0x00202610
RwUInt32  _rwaFileStreamFindSegmentByName(RwaFileStream *stream, RwChar *name);
/* a buffer with the next data, or NULL if none is ready */
// EXTERN: 0x00202CF0
void     *RwaFileStreamGetBuffer(RwaFileStream *stream, RwaFileStreamEntry **entry);
// EXTERN: 0x00202EA0
void      RwaFileStreamFreeBuffer(RwaFileStream *stream, void *data);
/* reads on from offset (bytes of the substream's data) of nextSegment; FALSE = there is no room for one more request */
// EXTERN: 0x00203080
RwBool    RwaFileStreamSeek(RwaFileStream *stream, RwUInt32 substream, RwUInt32 offset);
// EXTERN: 0x00203290
void      RwaFileStreamFlush(RwaFileStream *stream);
/* the number of the entry's first sample in the segment */
// EXTERN: 0x00203410
RwUInt32  RwaFileStreamGetOffset(RwaFileStream *stream, RwaFileStreamEntry *entry, RwUInt32 substream);
/* what RwaFileStreamSeek goes to */
// EXTERN: 0x00203490
void      RwaFileStreamSetSegmentByUUID(RwaFileStream *stream, const RwUUID *uuid);
// EXTERN: 0x002034C0
void      RwaFileStreamSetSegmentByName(RwaFileStream *stream, RwChar *name);
/* reads on; called every frame */
// EXTERN: 0x002034F0
void      RwaFileStreamUpdate(RwaFileStream *stream);
/* asks for more buffers if enough are free: rwaFILESTREAMSTATUS* */
// EXTERN: 0x00203610
RwUInt32  RwaFileStreamGetStatus(RwaFileStream *stream);
// EXTERN: 0x002043F0
RwBool    RwaFileStreamOpen(RwaFileStream *stream, const RwaFileStreamParams *params);
/* what the file calls when a request is done; the stream engine calls it once more to begin the reading */
// EXTERN: 0x00203910
void      _rwaFileStreamCallBack(void *handle, RwUInt32 size, RwUInt32 status, RwUInt32 event, void *data);

#define rwaFILESTREAMSTATUSSEEKFAILED 0
#define rwaFILESTREAMSTATUSREADING    1
#define rwaFILESTREAMSTATUSFULL       2     /* no room for the request */
#define rwaFILESTREAMSTATUSWAITING    3     /* too few buffers are free */
#define rwaFILESTREAMSTATUSEND        4     /* all of the segment has been asked for, and the stream is not looped */

/* ---- the engine (stream/rwastreameng.c) ------------------------------------------------------------------------------------------------ */

/* what to play, the value of rwaUUIDStreamOpen. Most members go to the stream source (RwaFileStreamParams). */
typedef struct RwaStreamFile {
    RwChar        *file;                /* +0x00 */
    RwUInt32       kind;                /* +0x04, rwaSTREAMFILE* */
    RwaWaveFormat *format;              /* +0x08, for rwaSTREAMFILEFORMAT; copied, also with the other kinds if it is given */
    const RwUUID  *uuid;                /* +0x0C */
    RwChar        *name;                /* +0x10 */
    void          *memory;              /* +0x14 */
    RwaFileStreamEntry *entries;        /* +0x18 */
    RwUInt32       memorySize;          /* +0x1C */
    RwUInt32       maxRead;             /* +0x20 */
    RwUInt32       memoryKind;          /* +0x24 */
    RwUInt32       numBuffers;          /* +0x28, of the wave sources and of the second ring */
    RwBool         secondRing;          /* +0x2C */
} RwaStreamFile;                        /* 0x30 */

#define rwaSTREAMFILENAME   1           /* the class that takes files with this extension */
#define rwaSTREAMFILEFORMAT 2           /* the class that makes this format */
#define rwaSTREAMFILE3      3           /* the library's own stream source, whatever the name; but its file reader opens only rwaSTREAMFILENAME */

/* a new position, the value of rwaUUIDStreamSetPosition; stream/rwastreamsource.c has the same structure */
typedef struct RwaStreamSeek {
    RwaBufferPosition *position;        /* +0x00 */
    RwBool             flush;           /* +0x04, throw away what has been read */
} RwaStreamSeek;                        /* 0x08 */

#define rwaSTREAMMAXSUBSTREAMS 48       /* as many as there is room for; nobody checks it */

/* what the graph looks like */
typedef struct RwaStreamGraphInfo {
    RwUInt32 flags;                     /* +0x00, rwaSTREAMGRAPH* */
    RwUInt32 numSubstreams;             /* +0x04 */
} RwaStreamGraphInfo;                   /* 0x08 */

/* A voice class cannot change its rate, or the substreams' rates differ: the stream's pitch, a factor for the rate, cannot be set then. Both
   bits are only ever set: after one such file they stay for all later files of the stream. */
#define rwaSTREAMGRAPHFIXEDRATE  1
#define rwaSTREAMGRAPHMIXEDRATES 2      /* the substreams have different sample rates */

/* what the object asks of the engine */
typedef struct RwaStreamCommand {
    RwUInt32       flags;               /* +0x00, rwaSTREAMCOMMAND*: what is to be done, taken away when it is */
    RwUInt32       playState;           /* +0x04, RwaNodeRequest */
    RwaStreamFile *file;                /* +0x08 */
    RwaStreamSeek *seek;                /* +0x0C */
    RwReal         pitch;               /* +0x10, a factor for the sample rate of all substreams (EngineSetPitch, 0x200680) */
    RwBool         looped;              /* +0x14 */
    RwReal         substreamVolumes[rwaSTREAMMAXSUBSTREAMS];    /* +0x18 (0x174 of the stream) */
} RwaStreamCommand;                     /* 0xD8 */

#define rwaSTREAMCOMMANDOPEN             0x04
#define rwaSTREAMCOMMANDSEEK             0x08
#define rwaSTREAMCOMMANDSUBSTREAMVOLUMES 0x10
#define rwaSTREAMCOMMANDPITCH           0x20
#define rwaSTREAMCOMMANDLOOPED           0x40
#define rwaSTREAMCOMMANDPLAYSTATE        0x80

/* what the object tells the application, as it was at the end of the last frame: rwaNODESTATE* or rwaSTREAMSTATE* */
typedef struct RwaStreamStatus {
    RwUInt32 state;                     /* +0x00, both together */
    RwUInt32 sourceState;               /* +0x04, RwaNodeState of the stream source, 0 = none */
    RwUInt32 voiceState;                /* +0x08, of the wave sources */
} RwaStreamStatus;                      /* 0x0C */

/* RwaNodeState's numbers, with two more meanings */
#define rwaSTREAMSTATEOPENING 2
#define rwaSTREAMSTATEIDLE    9         /* no file */

typedef enum RwaStreamStage {
    rwaSTREAMSTAGEOPEN = 2,             /* a file is to be opened */
    rwaSTREAMSTAGESOURCE = 3,           /* the stream source reads its header */
    rwaSTREAMSTAGEGRAPH = 4,            /* the other nodes get ready */
    rwaSTREAMSTAGEREADY = 5,
    rwaSTREAMSTAGEIDLE = 6              /* nothing there */
} RwaStreamStage;

typedef struct RwaStreamEngine {
    volatile RwInt32   failed;          /* +0x00, nodes that are dead; several threads change this and pending */
    volatile RwInt32   pending;         /* +0x04, nodes that have not called back yet */
    RwaStreamStage     stage;           /* +0x08 (0xF4 of the stream) */
    RwaStreamHeader   *header;          /* +0x0C (0xF8) */
    RwUInt32           numBuffers;      /* +0x10 (0xFC), for the wave sources */
    RwaObject         *source;          /* +0x14 (0x100), the stream source, also in nodes */
    RwLinkList         nodes;           /* +0x18, all but the wave sources; RwaNodeData.link */
    RwLinkList         voices;          /* +0x20, the wave sources in the order of the substreams */
    RwaNodeCallBack    callBack;        /* +0x28, of all nodes */
    RwBool             looped;          /* +0x30 */
    RwReal             pitch;           /* +0x34 (0x120), the last RwaStreamCommand.pitch */
    RwUInt32           playState;       /* +0x38 (0x124), RwaNodeRequest: what the nodes were told */
    volatile RwInt32   numPlaying;      /* +0x3C, wave sources that were started; nobody counts it down in this build (EngineVoiceEnded, 0x200BB0) */
    RwUInt32           maxRate;         /* +0x40, the highest sample rate of a substream whose voice can change it */
    RwUInt32           rateBits;        /* +0x44, the precision such a voice has for its rate, 32 = exact */
    RwaObject         *device;          /* +0x48, parent of the wave sources */
    RwUInt32           rateUnit;        /* +0x4C, of rateBits: 48,000 */
    RwaObjectAllocFn   allocFn;         /* +0x50, of the nodes */
    RwaObjectFreeFn    freeFn;          /* +0x54 */
    void              *memoryData;      /* +0x58, second argument of both */
    RwUInt32           flags;           /* +0x5C, rwaSTREAMENGINEFLAG* */
    RwLinkList         group;           /* +0x60, the wave sources, for starting together (RwaWaveSource.group) */
    RwaStreamGraphInfo graph;           /* +0x68 (0x154) */
    RwaStreamCommand   command;         /* +0x70 (0x15C) */
    RwaStreamStatus    status;          /* +0x148 (0x234) */
} RwaStreamEngine;                      /* 0x154 */

#define rwaSTREAMENGINEFLAGWAITING 1    /* the old file cannot be closed yet */

#define rwaSTREAMRATEUNIT 48000

/* the functions that a counter has as calls; stream/rwacounter.c */
// EXTERN: 0x00204710
RwInt32         *_rwaCounterInitialize(volatile RwInt32 *counter, RwInt32 value);

/* NULL if it is not ready */
// EXTERN: 0x00200C70
RwaBufferPosition *_rwaStreamEngineGetPosition(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph);
struct RwaStreamGetVoiceParams;
/* only when the stream is ready and has the substream: neither is checked */
// EXTERN: 0x00200CD0
void             _rwaStreamEngineGetVoice(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph, struct RwaStreamGetVoiceParams *params);
/* destroys all nodes; graph is not used */
// EXTERN: 0x00200E00
void             _rwaStreamEngineClose(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph);
/* NULL = failed */
// EXTERN: 0x00201C50
RwaStreamEngine *_rwaStreamEngineInitialize(RwaStreamEngine *engine, RwaObject *device, RwUInt32 rateUnit, RwaObjectAllocFn allocFn,
                                            RwaObjectFreeFn freeFn, void *memoryData);
/* does what is asked for; TRUE when a new file has just become ready, could not be opened, or was closed */
// EXTERN: 0x00201DF0
RwBool           _rwaStreamEngineUpdate(RwaStreamEngine *engine);

/* the commands; whoever calls them has the semaphore */
// EXTERN: 0x00201E70
void   _rwaStreamCommandInitialize(RwaStreamCommand *command);
/* 1 for every substream; the engine calls it when a new file is ready */
// EXTERN: 0x00201E90
void   _rwaStreamCommandResetVolumes(RwaStreamCommand *command, const RwaStreamGraphInfo *graph);
// EXTERN: 0x00201EC0
void   _rwaStreamCommandOpen(RwaStreamCommand *command, RwaStreamFile *file);
// EXTERN: 0x00201EF0
void   _rwaStreamCommandSeek(RwaStreamCommand *command, RwaStreamSeek *seek);
/* FALSE if the voices' rate cannot be changed (rwaSTREAMGRAPHFIXEDRATE): the pitch is a factor for it */
// EXTERN: 0x00201F00
RwBool _rwaStreamCommandSetPitch(RwaStreamCommand *command, RwReal pitch, const RwaStreamGraphInfo *graph);
/* -1 = all */
// EXTERN: 0x00201F20
void   _rwaStreamCommandSetSubstreamVolume(RwaStreamCommand *command, const RwaStreamGraphInfo *graph, RwInt32 substream, RwReal volume);
// EXTERN: 0x00201F80
void   _rwaStreamCommandSetLooped(RwaStreamCommand *command, RwBool looped);
// EXTERN: 0x00201F90
void   _rwaStreamCommandSetPlayState(RwaStreamCommand *command, RwUInt32 playState);

/* ---- the object (stream/rwastream.c) --------------------------------------------------------------------------------------------------- */

/* a stream's private data. That it is a structure of its own shows in the destructor, which goes through a pointer to it. */
typedef struct RwaStreamData {
    RwaStreamSeek     seek;             /* +0x000 (0x028 of the stream), a copy of the last RwaStreamSetPosition with everything it points
                                           to: */
    RwaBufferPosition position;         /* +0x008 (0x030) */
    RwChar            segmentName[128]; /* +0x018 (0x040) */
    RwaWaveFormat     format;           /* +0x098 (0x0C0), the same for file.format */
    RwUUID            segmentUUID;      /* +0x0B4 (0x0DC) */
    RwaStreamEngine   engine;           /* +0x0C4 (0x0EC) */
    RwaStreamFile     file;             /* +0x218 (0x240) */
    RwUInt32          pad270;           /* +0x248 (0x270), W 0 by the constructor */
} RwaStreamData;                        /* 0x24C */

typedef struct RwaStream {
    RwaObject     object;               /* +0x000 */
    RwaStreamData data;                 /* +0x028 */
} RwaStream;                            /* 0x274 */

/* where the memory of the nodes comes from; NULLs = from their classes */
typedef struct RwaStreamParams {
    RwaObjectAllocFn allocFn;           /* +0x00 */
    RwaObjectFreeFn  freeFn;            /* +0x04 */
    void            *memoryData;        /* +0x08 */
} RwaStreamParams;                      /* 0x0C */

/* the values of attributes */
typedef struct RwaStreamSubstreamVolume {
    RwInt32 substream;                  /* +0x00, -1 = all (only to set) */
    RwReal  volume;                     /* +0x04 */
} RwaStreamSubstreamVolume;             /* 0x08 */

typedef struct RwaStreamSegmentInfo {
    RwaBufferPosition position;         /* +0x00, in: the segment. Out: its number, and its length as offset (offsetKind says in what) */
    RwUInt32          numSubstreams;    /* +0x10, 0 = the file has none. An unknown name or UUID gives the first segment; a number is
                                           not checked */
} RwaStreamSegmentInfo;                 /* 0x14 */

typedef struct RwaStreamSubstreamInfo {
    RwUInt32 pad00[2];                  /* +0x00 */
    RwUInt32 substream;                 /* +0x08 */
    RwUInt32 numChannels;               /* +0x0C, 1 if they are not apart; 0 = there is no such substream */
} RwaStreamSubstreamInfo;               /* 0x10 */

/* the value of rwaUUIDWaveSourceGetVoice too: the engine hands it on to the wave source of the substream */
typedef struct RwaStreamGetVoiceParams {
    struct RwaVoice *voice;             /* +0x00, the result */
    RwUInt32         substream;         /* +0x04, for the engine; the wave source does not read it */
    RwUInt32         channel;           /* +0x08 */
} RwaStreamGetVoiceParams;              /* 0x0C */

/* the semaphore (HANDLE) that object and engine share */
// GLOBAL: 0x0076411C
extern void *_rwaStreamSemaphore;

// EXTERN: 0x001F9050
RwaStream *RwaStreamCreate(RwaObject *parent, RwaStreamParams *params, RwUInt32 flags, RwaObjectAllocFn alloc, void *data);
// EXTERN: 0x001F9170
void       RwaStreamSetPosition(RwaStream *stream, const RwaStreamSeek *seek);
/* position says in what the answer is wanted; (0, 0) if nothing plays */
// EXTERN: 0x001F9220
void       RwaStreamGetPosition(RwaStream *stream, RwaBufferPosition *position);
// EXTERN: 0x001F9310
void       RwaStreamSetLooped(RwaStream *stream, RwBool looped);
/* NULL closes the old one only */
// EXTERN: 0x001F9350
void       RwaStreamOpen(RwaStream *stream, RwaStreamFile *file);
// EXTERN: 0x001F93C0
void       RwaStreamSetPlayState(RwaStream *stream, RwUInt32 playState);
// EXTERN: 0x001F9400
RwUInt32   RwaStreamGetState(const RwaStream *stream);
// EXTERN: 0x001F9410
void       RwaStreamSetSubstreamVolume(RwaStream *stream, const RwaStreamSubstreamVolume *volume);
// EXTERN: 0x001F9460
void       RwaStreamSetPitch(RwaStream *stream, RwReal pitch);
// EXTERN: 0x001F94A0
void       RwaStreamGetSegmentInfo(RwaStream *stream, RwaStreamSegmentInfo *info);
// EXTERN: 0x001F95D0
void       RwaStreamGetSubstreamInfo(RwaStream *stream, RwaStreamSubstreamInfo *info);
// EXTERN: 0x001F9670
void       RwaStreamGetVoice(RwaStream *stream, RwaStreamGetVoiceParams *params);
// EXTERN: 0x001F9080
RwBool     _rwaStreamClassClose(void);
/* the class with and without its attributes */
// EXTERN: 0x001F9C40
RwaClass  *_rwaStreamClassOpen(void);
// EXTERN: 0x001F9C00
RwaClass  *_rwaStreamClassRegister(void);

// GLOBAL: 0x0036DBC8
extern const RwUUID rwaUUIDStreamClass;

/* the interface of streams (stream/rwaifstream.c) */
// EXTERN: 0x00200170
RwaInterface *_rwaStreamInterfaceOpen(void);
// EXTERN: 0x002001C0
RwBool        _rwaStreamInterfaceClose(void);

// GLOBAL: 0x0036E290
extern const RwUUID rwaUUIDStreamInterface;
// GLOBAL: 0x0036E2A0
extern const RwUUID rwaUUIDStreamSetPosition;           /* RwaStreamSeek */
// GLOBAL: 0x0036E2B0
extern const RwUUID rwaUUIDStreamGetPosition;           /* RwaBufferPosition */
// GLOBAL: 0x0036E2C0
extern const RwUUID rwaUUIDStreamSetLooped;
// GLOBAL: 0x0036E2D0
extern const RwUUID rwaUUIDStreamOpen;                  /* RwaStreamFile */
// GLOBAL: 0x0036E2E0
extern const RwUUID rwaUUIDStreamSetPlayState;          /* RwaNodeRequest */
// GLOBAL: 0x0036E2F0
extern const RwUUID rwaUUIDStreamGetState;
// GLOBAL: 0x0036E300
extern const RwUUID rwaUUIDStreamGetSourceState;
// GLOBAL: 0x0036E310
extern const RwUUID rwaUUIDStreamGetVoiceState;
// GLOBAL: 0x0036E320
extern const RwUUID rwaUUIDStreamSetSubstreamVolume;    /* RwaStreamSubstreamVolume */
// GLOBAL: 0x0036E330
extern const RwUUID rwaUUIDStreamGetSubstreamVolume;
// GLOBAL: 0x0036E340
extern const RwUUID rwaUUIDStreamSetPitch;
// GLOBAL: 0x0036E350
extern const RwUUID rwaUUIDStreamGetPitch;
// GLOBAL: 0x0036E360
extern const RwUUID rwaUUIDStreamGetNumSegments;
// GLOBAL: 0x0036E370
extern const RwUUID rwaUUIDStreamGetSegmentInfo;        /* RwaStreamSegmentInfo */
// GLOBAL: 0x0036E380
extern const RwUUID rwaUUIDStreamGetSubstreamInfo;      /* RwaStreamSubstreamInfo */
// GLOBAL: 0x0036E390
extern const RwUUID rwaUUIDStreamGetVoice;              /* RwaStreamGetVoiceParams */

#endif /* RENDERWARE_AUDIO_RWASTREAM_H */

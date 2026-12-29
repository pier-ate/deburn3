/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/babinary.c: chunks of binary streams.
 *
 * Streams are little-endian like the Xbox, so nothing has to be swapped here.
 */
#include "renderware/rwstream.h"

// GLOBAL: 0x0036CA20
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/babinary.c#1 $";

/* the versions of the library whose streams this one reads */
#define rwOLDESTSTREAMVERSION 0x34000
#define rwLIBRARYVERSION      0x36003

#define E_RW_READFAILED ((RwInt32)0x8000001A)
#define E_RW_BADVERSION ((RwInt32)0x80000004)

/* a head's third word: the version less 0x30000, packed (upper half), and the build (lower half). The older form, with an empty
   upper half, is the version without its last two hexadecimal digits */
#define rwVersionPack(version, build)                                                                   \
    ((((((version) - 0x30000) >> 8) & 0x3FF) << 22) | (((version) & 0x3F) << 16) | ((build) & 0xFFFF))
#define rwVersionUnpack(word) ((((((word) >> 22) & 0x3FF) << 8) + 0x30000) | (((word) >> 16) & 0x3F))

typedef struct RwChunkHead {
    RwUInt32 type;
    RwUInt32 length;
    RwUInt32 libraryID;
} RwChunkHead;

// FUNCTION: 0x001E10E0
RwBool _rwStreamReadChunkHeader(RwStream *stream, RwUInt32 *type, RwUInt32 *length, RwUInt32 *version, RwUInt32 *buildNum)
{
    RwChunkHead head;
    RwUInt32 headVersion, headBuild;

    if (RwStreamRead(stream, &head, sizeof(head)) != sizeof(head)) {
        RWERROR((E_RW_READFAILED));
        return FALSE;
    }
    if (!(head.libraryID & 0xFFFF0000)) {
        /* the older form: 0x310 is 0x31000 */
        headVersion = head.libraryID << 8;
        headBuild = 0;
    } else {
        headVersion = rwVersionUnpack(head.libraryID);
        headBuild = head.libraryID & 0xFFFF;
    }
    if (type) {
        *type = head.type;
    }
    if (length) {
        *length = head.length;
    }
    if (buildNum) {
        *buildNum = headBuild;
    }
    if (version) {
        *version = headVersion;
    }
    return TRUE;
}

// FUNCTION: 0x001E11A0
RwStream *_rwStreamWriteVersionedChunkHeader(RwStream *stream, RwInt32 type, RwInt32 size, RwUInt32 version, RwUInt32 buildNum)
{
    RwChunkHead head;

    head.type = type;
    head.length = size;
    head.libraryID = rwVersionPack(version, buildNum);
    return RwStreamWrite(stream, &head, sizeof(head));
}

/* Skips chunks up to the next one of the wanted type and leaves the stream behind its head. FALSE if there is none, or if its version is
   not one that this library reads */
// FUNCTION: 0x001E1200
RwBool RwStreamFindChunk(RwStream *stream, RwUInt32 type, RwUInt32 *lengthOut, RwUInt32 *versionOut)
{
    RwUInt32 chunkType, chunkLength, chunkVersion;

    while (_rwStreamReadChunkHeader(stream, &chunkType, &chunkLength, &chunkVersion, NULL)) {
        if (chunkType == type) {
            if (chunkVersion < rwOLDESTSTREAMVERSION) {
                RWERROR((E_RW_BADVERSION));
                return FALSE;
            }
            if (chunkVersion > rwLIBRARYVERSION) {
                RWERROR((E_RW_BADVERSION));
                return FALSE;
            }
            if (lengthOut) {
                *lengthOut = chunkLength;
            }
            if (versionOut) {
                *versionOut = chunkVersion;
            }
            return TRUE;
        }
        if (!RwStreamSkip(stream, chunkLength)) {
            return FALSE;
        }
    }
    return FALSE;
}

/* unlike the versions with swapping, this one never reports a failed write */
// FUNCTION: 0x001E1300
RwStream *RwStreamWriteInt32(RwStream *stream, const RwInt32 *ints, RwUInt32 numBytes)
{
    RwStreamWrite(stream, ints, numBytes);
    return stream;
}

/* fails only when nothing at all was read: a stream that ends in the middle counts as read */
// FUNCTION: 0x001E1320
RwStream *RwStreamReadInt32(RwStream *stream, RwInt32 *ints, RwUInt32 numBytes)
{
    if (!RwStreamRead(stream, ints, numBytes)) {
        RWERROR((E_RW_READFAILED));
        return NULL;
    }
    return stream;
}

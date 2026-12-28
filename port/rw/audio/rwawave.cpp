// PC port: RenderWare Audio wave dictionaries (.awd: sound\fe.awd, sound\generic.awd, ...), the loader the game's
// sound banks use (src/cg1/audio/audioengine.cpp BankRead / CSoundBank). Plain C++ for the port build only.
//
// File layout (little-endian, as the Xbox build wrote it):
//   +0x00 chunk id 0x809, +0x04 byte-swap flag (0 on the Xbox discs), +0x08 dictionary size (header included,
//   a multiple of 0x800), +0x0C offset of the root object, +0x14 size of the wave data, +0x18 UUID;
//   [0, dictSize) the dictionary: the root (+0x04 name, +0x0C a list head {prev, next}, +0x24 the dictionary
//   buffer, +0x28 / +0x2C the wave data and its size), list nodes {prev, next, wave} and waves; every pointer is
//   an offset from the file start, relocated in place after loading;
//   [dictSize, dictSize + waveDataSize) the wave data.
// A wave (the game's CSoundData, read directly by the game): +0x04 name, +0x0C class, +0x10 the source format
// {+0x10 rate, +0x14 codec index, +0x18 size in bytes, +0x1C bits, +0x1D channels}, +0x2C the target format (same
// layout; +0x2C rate is what a sound plays at), +0x20 data pointer, +0x4C data offset in the wave data, +0x54 flags
// (bit 1: 3D / distance-culled, bit 4: data loaded). The front-end and generic banks are 16-bit mono PCM
// (22.05 / 24 / 32 kHz).
//
// The original loads asynchronously (RwBankOpen reads the 0x800-byte header, RwBankPoll the rest of the
// dictionary, then the wave data in chunks; the game polls each frame). The port reads the whole file in
// RwBankPoll's first call and reports done (0x100) at once; the states and the owner's fields match the original.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

extern "C" const char *PortMapPath(const char *in, char *out);   // port/platform/xapi.cpp

#include <port/disc.h>
// this file's `FILE *` members are PortVf handles (a plain file or a file inside the disc image)
#define fread PortVfread
#define fclose PortVfclose

namespace {

// The load owner (0x48 bytes; RwaWaveDictReadCreate creates one).
struct RwaWaveDictLoad {
    unsigned char *root;     // +0x00 the dictionary root, once loaded
    FILE *file;              // +0x04
    int pad08, pad0c;
    unsigned char *buffer;   // +0x10 dictionary buffer
    unsigned bufferSize;     // +0x14
    int bufferKind;          // +0x18 0x10 = allocated here, 0x20 = the caller's
    void *waveData;          // +0x1C caller-provided wave data buffer (0 = allocate)
    unsigned waveDataSize;   // +0x20
    unsigned read;           // +0x24 dictionary bytes read
    unsigned remaining;      // +0x28 wave data still to read
    int state;               // +0x2C 0x30 header read, 0x100 done, 2 open failed, 0x2000 buffer too small
    int ownerKind;           // +0x30 1 = the caller's object, 2 = allocated here
    int flags;               // +0x34
    int pad38, pad3c;
    unsigned dataRead;       // +0x40
    int source;              // +0x44 3 = a file
};
static_assert(sizeof(RwaWaveDictLoad) == 0x48, "RwaWaveDictLoad layout");

inline unsigned &U32(unsigned char *p, unsigned off) { return *(unsigned *)(p + off); }

// Codec index -> codec descriptor: the table RenderWare keeps in .data (the port has the XBE's data at its Xbox
// addresses).
void *const *const kCodecTable = (void *const *)0x003C1584;   // RW 0x003C1584

void Relocate(unsigned char *p, unsigned off, unsigned char *base)
{
    if (U32(p, off))
        U32(p, off) += (unsigned)(size_t)base;
}

// RW 0x001F6B20: relocates the root, its list nodes and waves by `base` (byte swapping not supported: the
// Xbox files never set it).
void RelocateDictionary(unsigned char *root, unsigned char *base)
{
    Relocate(root, 0x04, base);
    Relocate(root, 0x0C, base);
    Relocate(root, 0x10, base);
    Relocate(root, 0x14, base);
    unsigned char *last = (unsigned char *)(size_t)U32(root, 0x0C);
    unsigned char *node = (unsigned char *)(size_t)U32(root, 0x10);
    for (;;) {
        Relocate(node, 0x08, base);
        Relocate(node, 0x04, base);
        Relocate(node, 0x00, base);
        unsigned char *next = (unsigned char *)(size_t)U32(node, 0x04);
        unsigned char *wave = (unsigned char *)(size_t)U32(node, 0x08);
        Relocate(wave, 0x00, base);
        Relocate(wave, 0x04, base);
        Relocate(wave, 0x50, base);
        Relocate(wave, 0x20, base);
        Relocate(wave, 0x3C, base);
        U32(wave, 0x14) = (unsigned)(size_t)kCodecTable[U32(wave, 0x14)];
        U32(wave, 0x30) = (unsigned)(size_t)kCodecTable[U32(wave, 0x30)];
        if (node == last)
            break;
        node = next;
    }
}

bool Trace()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIOLOG") != NULL;
    return on != 0;
}

} // namespace

extern "C" {

// RW 0x001F6C40 RwaWaveDictReadCreate
// RwaWaveDictLoadCreate.
void *RwaWaveDictReadCreate(void *arg)
{
    RwaWaveDictLoad *l = (RwaWaveDictLoad *)arg;
    if (!l)
        l = (RwaWaveDictLoad *)calloc(1, sizeof *l);
    memset(l, 0, sizeof *l);
    l->ownerKind = arg ? 1 : 2;
    l->state = 1;
    return l;
}

// RW 0x001F6D40 RwBankOpen
// RwaWaveDictLoadOpen: opens `name` and reads its 0x800-byte header into `buffer` (allocated when 0).
void RwBankOpen(const char *name, void *buffer, int size, int waveData, int waveDataSize, int, int flags, void *owner)
{
    RwaWaveDictLoad *l = (RwaWaveDictLoad *)owner;
    if (!l)
        l = (RwaWaveDictLoad *)RwaWaveDictReadCreate(NULL);
    char path[MAX_PATH];
    if (l->state != 2)
        l->file = (FILE *)PortVfopen(name, "rb");   // a PortVf handle (port/platform/disc.cpp), not a FILE
    if (!l->file) {
        fprintf(stderr, "deburn3: audio: wave dictionary %s not found\n", name);
        l->state = 2;
        return;
    }
    if (!buffer) {
        buffer = malloc(0x800);
        size = 0x800;
        l->bufferKind = 0x10;
    } else {
        if ((unsigned)size < 0x800) {
            l->state = 0x2000;
            return;
        }
        l->bufferKind = 0x20;
    }
    fread(buffer, 1, 0x800, l->file);
    l->bufferSize = (unsigned)size;
    l->state = 0x30;
    l->read = 0x800;
    l->buffer = (unsigned char *)buffer;
    l->waveData = (void *)(size_t)waveData;
    l->waveDataSize = (unsigned)waveDataSize;
    l->flags = flags;
    l->source = 3;
    if (Trace())
        fprintf(stderr, "audio: wave dictionary %s\n", name);
}

// RW 0x001F70C0 RwBankPoll
// RwaWaveDictLoadPoll: the rest of the dictionary, relocation, the wave data. Returns the state.
int RwBankPoll(void *owner)
{
    RwaWaveDictLoad *l = (RwaWaveDictLoad *)owner;
    if (l->state != 0x30)
        return l->state;
    unsigned char *h = l->buffer;
    unsigned dictSize = U32(h, 0x08);
    if (h[4]) {
        fprintf(stderr, "deburn3: audio: byte-swapped wave dictionary: not supported\n");
        l->state = 0x2000;
        return l->state;
    }
    if (l->bufferSize < dictSize) {
        if (l->bufferKind != 0x10) {
            l->state = 0x2000;
            return l->state;
        }
        unsigned char *bigger = (unsigned char *)malloc(dictSize);
        memcpy(bigger, h, l->read);
        free(h);
        l->buffer = h = bigger;
        l->bufferSize = dictSize;
    }
    fread(h + l->read, 1, dictSize - l->read, l->file);
    l->read = dictSize;
    unsigned char *root = h + U32(h, 0x0C);
    unsigned waveDataSize = U32(h, 0x14);
    l->root = root;
    RelocateDictionary(root, h);
    U32(root, 0x24) = (unsigned)(size_t)h;
    root[0x1B] = (unsigned char)l->bufferKind;
    // the wave data (RenderWare rounds the allocation up to 0x800)
    unsigned char *data = (unsigned char *)l->waveData;
    if (!data)
        data = (unsigned char *)calloc(1, (waveDataSize + 0x7FF) & ~0x7FFu);
    fread(data, 1, waveDataSize, l->file);
    U32(root, 0x28) = (unsigned)(size_t)data;
    U32(root, 0x2C) = (waveDataSize + 0x7FF) & ~0x7FFu;
    root[0x1B] |= l->waveData ? 0 : 0x40;
    // every wave gets its data (RW 0x001F6AD0: the wave class's set-data, then flag 0x10 = loaded)
    unsigned char *head = root + 0x0C;
    int count = 0;
    for (unsigned char *node = (unsigned char *)(size_t)U32(head, 4); node != head;
         node = (unsigned char *)(size_t)U32(node, 4), count++) {
        unsigned char *wave = (unsigned char *)(size_t)U32(node, 8);
        U32(wave, 0x20) = (unsigned)(size_t)(data + U32(wave, 0x4C));
        U32(wave, 0x54) |= 0x10;
    }
    fclose(l->file);
    l->file = NULL;
    l->remaining = 0;
    l->state = 0x100;
    if (Trace())
        fprintf(stderr, "audio: wave dictionary '%s': %d waves, %u bytes of wave data\n",
                (const char *)(size_t)U32(root, 0x04), count, waveDataSize);
    return l->state;
}

// RW 0x001F6890 RwBankFinish
// RwaWaveDictLoadReset.
void RwBankFinish(void *owner)
{
    RwaWaveDictLoad *l = (RwaWaveDictLoad *)owner;
    if (l->file)
        fclose(l->file);
    int kind = l->ownerKind;
    memset(l, 0, sizeof *l);
    l->ownerKind = kind;
    l->state = 1;
}

// RW 0x001F65A0 RwListCount
// RwaWaveDictGetNumWaves.
unsigned RwListCount(void *dict)
{
    if (!dict)
        return 0;
    unsigned char *head = (unsigned char *)dict + 0x0C;
    unsigned n = 0;
    for (unsigned char *node = (unsigned char *)(size_t)U32(head, 4); node != head;
         node = (unsigned char *)(size_t)U32(node, 4))
        n++;
    return n;
}

// RW 0x001F6590 RwListGet
// RwaWaveDictGetWave: the i-th wave (0 past the end).
void *RwListGet(void *dict, unsigned index)
{
    if (!dict)
        return NULL;
    unsigned char *head = (unsigned char *)dict + 0x0C;
    unsigned char *node = (unsigned char *)(size_t)U32(head, 4);
    for (unsigned i = 0; i < index; i++) {
        node = (unsigned char *)(size_t)U32(node, 4);
        if (node == head)
            return NULL;
    }
    return node ? (void *)(size_t)U32(node, 8) : NULL;
}

// RW 0x001F6720 RwListFree
// RwaWaveDictDestroy: frees the wave data the loader allocated (the dictionary buffer is the game's bank slot,
// unless the loader allocated it).
void RwListFree(void *dict)
{
    if (!dict)
        return;
    unsigned char *root = (unsigned char *)dict;
    if (root[0x1B] & 0x40)
        free((void *)(size_t)U32(root, 0x28));
    U32(root, 0x28) = 0;
    if (root[0x1B] & 0x10)
        free((void *)(size_t)U32(root, 0x24));
}

// RW 0x001F68D0 RwListDestroy
// RwaWaveDictLoadDestroy.
void RwListDestroy(void *owner)
{
    RwaWaveDictLoad *l = (RwaWaveDictLoad *)owner;
    if (l && l->ownerKind == 2)
        free(l);
}

} // extern "C"

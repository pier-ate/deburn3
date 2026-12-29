// Streamed audio (songs, the DJ, the sound of films): WMA files read from the DVD device into a 256 KB ring, decoded by the
// XDK's in-memory WMA decoder and played on a DirectSound stream. Code: src/cg1/audio/audiostream.cpp.
// A pool of two CAudioStream objects lives in the audio engine (callers 0x1CA411...).
#ifndef CG1_AUDIOSTREAM_H
#define CG1_AUDIOSTREAM_H

#include "core/inobject.h"
#include <xtl.h>
#include "cg1/hddfile.h"

enum
{
    STREAM_RING_SIZE   = 0x40000,
    STREAM_READ_CHUNK  = 0x20000,
    STREAM_HEADER_SIZE = 0x800,
    STREAM_PACKET_SIZE = 0x2000,
    STREAM_NUM_PACKETS = 32,
};

// CAudioStream::m_state.
enum EStreamState
{
    STREAM_IDLE          = 0,
    STREAM_OPENING       = 1,   // file open requested
    STREAM_READ_HEADER   = 2,
    STREAM_READ_TABLE    = 3,
    STREAM_READY         = 4,   // the bank header is in memory
    STREAM_SEEKING       = 5,
    STREAM_FILLING       = 6,
    STREAM_DECODER       = 7,   // WMA decoder created
    STREAM_STARTING      = 8,
    STREAM_PRIMING       = 9,
    STREAM_PAUSED        = 10,
    STREAM_PLAYING       = 11,
    STREAM_STOPPED       = 14,
    STREAM_CLOSING       = 15,
    STREAM_CLOSED        = 16,
};

// CAudioStream::m_flags.
enum
{
    STREAMF_FLUSHED  = 0x01,    // the packets of the DirectSound stream have been thrown away, and it may not have finished with them
    STREAMF_RESUME    = 0x02,    // play on when that flush is over (Resume sets it for a stopped song, Update does it)
    STREAMF_STOPPED  = 0x08,    // stop as soon as the song is ready to play; never set, as Stop looks for a loading song too late
    STREAMF_HELD     = 0x10,    // paused by the music player: SetPaused does nothing until Resume
};

// The beginning of a bank file.
struct SStreamBankHeader
{
    int m_pad00, m_pad04;
    int m_formatOffset;     // +0x08
    int m_pad0C;
    int m_tableOffset;      // +0x10
    int m_tableSize;        // +0x14
    int m_pad18;
    int m_pad1C;
    int m_dataOffset;       // +0x20
};
// The part of a bank's head that says how many songs it has and how large their entries are.
struct SStreamFormat
{
    int  m_pad00;
    int  m_numEntries;      // +0x04 songs in the bank
    char m_pad08[0x18 - 0x08];
    int  m_entrySize;       // +0x18
    char m_pad1c[4];
    unsigned m_sectorSize;  // +0x20
};
// Where one song lies in the bank, in bytes from the start of the bank's data.
struct SStreamEntry
{
    int m_pad00, m_pad04;
    int m_offset;           // +0x08
    unsigned m_length;      // +0x0C
};

// Group volumes owned by the audio engine (0x4A1BEC, stride 8).
struct SStreamGroupVolume
{
    float m_volume;
    int   m_pad04;
};
extern struct SStreamGroupLevel g_streamGroupLevels[];  // 0x004A1BE8
#define g_streamGroupVolumes IN_OBJECT(g_streamGroupLevels, 0x4, SStreamGroupVolume (*)[])  // 0x004A1BEC

// A song played straight from the disc: the file is read into a ring and decoded into packets, which the sound chip plays. One
// song at a time; it stays allocated while its user needs it: the music player (song, DJ), a film of the menus or the car award.
class CAudioStream                  // one stream, 0x26C bytes
{
public:
    void Init(BYTE *buffer, CFileDevice *device, int size); // 0x1CE3B0 (this=EAX, buffer=EDI; ret 8)
    bool LoadBank(const char *path);                // 0x1CE500 (this=EDI, ret 4)
    bool Play(const char *path, int song, int offset);  // 0x1CE6A0 (this=EAX, ret 0xc)
    bool Close();                                   // 0x1CE920 (this=EAX)
    void SetPaused(bool pause);                     // 0x1CE980 (this=ESI, ret 4)
    void Resume();                                  // 0x1CE9F0 (this=ESI)
    void Stop();                                    // 0x1CEA80 (this=ESI)
    int  CountFreePackets();                      // 0x1CEAD0 (this=ECX): the number of free packets
    int  Update();                                  // 0x1CEB10 (this=EAX)
    void CreateDecoder();                           // 0x1CECE0 (this=ESI)
    void Release();                                 // 0x1CED10 (this=ESI)
    bool IsLoading();                               // 0x1CED70 (this=EAX)
    bool IsNotPlaying();                            // 0x1CED90 (this=EAX)
    void SetMixVolumes(float front, float rear, float center, float lfe);   // 0x1CEDB0 (this=ESI, ret 0x10)
    void ApplyVolume();                             // 0x1CEF10 (this=ESI)
    void SetMixBins();                              // 0x1CEF70 (this=EAX)
    bool FillRing();                                // 0x1CEFC0 (this=ESI)
    void ApplyPause(bool pause);                    // inline body of SetPaused
    void ApplyStop();                               // inline body of Stop

    // WMA decoder input: the ring buffer as a byte stream.
    DWORD               m_readPos;          // +0x000 absolute position of the ring's read point
    DWORD               m_ringSize;         // +0x004 STREAM_RING_SIZE
    DWORD               m_readOffset;       // +0x008
    DWORD               m_writeOffset;      // +0x00C
    int                 m_available;        // +0x010
    BYTE               *m_ring;             // +0x014
    BYTE               *m_wrap;             // +0x018 contiguous copy of a wrapping request
    DWORD               m_wrapSize;         // +0x01C 0x800, probably the size of the buffer behind the ring; no reader found
    int                 m_packetsDone;      // +0x020
    int                 m_state;            // +0x024 EStreamState
    DWORD               m_flags;            // +0x028
    bool                m_lastPacket;       // +0x02C
    bool                m_readPending;      // +0x02D
    BYTE                m_group;            // +0x02E index into g_streamGroupVolumes
    char                m_pad2F[0x4C - 0x2F];
    int                 m_packetsQueued;    // +0x04C
    char                m_pad50[4];
    DSMIXBINVOLUMEPAIR  m_mixVolumes[8];    // +0x054
    DSMIXBINS           m_mixBins;          // +0x094
    DWORD               m_packetStatus[STREAM_NUM_PACKETS];   // +0x09C
    char                m_path[0x100];      // +0x11C
    float               m_volume;           // +0x21C
    DWORD               m_decoded;          // +0x220
    DWORD               m_headerSize;       // +0x224 0x800; written, never read
    int                 m_packetsSize;              // +0x228
    int                 m_dataStart;        // +0x22C
    int                 m_playStart;          // +0x230 where in the file Play was asked to begin; nothing reads it
    int                 m_bytesRead;          // +0x234 how many bytes of the song have been read (not played)
    int                 m_packetTime;             // +0x238 no rate: milliseconds that one packet lasts
    DWORD               m_duration;              // +0x23C milliseconds
    CFileDevice        *m_device;           // +0x240
    CFile              *m_file;             // +0x244
    LPDIRECTSOUNDSTREAM m_stream;           // +0x248
    SStreamFormat      *m_format;           // +0x24C
    SStreamBankHeader  *m_header;           // +0x250
    BYTE               *m_table;            // +0x254
    SStreamEntry       *m_entry;            // +0x258
    HANDLE              m_handle;           // +0x25C
    XWmaFileMediaObject *m_decoder;         // +0x260
    BYTE               *m_packets;          // +0x264
    bool                m_inUse;            // +0x268
};
typedef char CheckSize_CAudioStream[sizeof(CAudioStream) == 0x26C ? 1 : -1];

// The two streams there are; whoever wants to play something takes one and gives it back.
class CAudioStreamPool
{
public:
    void Init(int totalSize, int count, CFileDevice *device, BYTE *buffers);   // 0x1CE050 (size=EAX, count=ECX, this on the stack, ret 0xc)
    void Update();                                  // 0x1CE0B0 (this=EBX)
    void Shutdown();                                // 0x1CE100 (this=EBX)
    CAudioStream *Allocate();                       // 0x1CE140 (this=ESI)
    void Free(CAudioStream *stream);                // 0x1CE180 (this=ESI, stream=EDI)
    void SetPaused(bool pause);                     // 0x1CE1B0 (this=EBX, ret 4)
    void StopAll();                                 // 0x1CE1F0 (this=EBX)

    CAudioStream m_streams[2];
    int          m_count;                           // +0x4D8
};

void CALLBACK StreamPacketDone(LPVOID context, LPVOID packetContext, DWORD status);     // 0x1CE260
DWORD CALLBACK StreamReadData(LPVOID context, DWORD offset, DWORD size, LPVOID *data); // 0x1CE290

#endif

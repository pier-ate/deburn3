// Streamed audio: WMA music from the DVD through a ring buffer onto a DirectSound stream.
// config/tu_split.csv tu 560 (0x1CE050-0x1CF05E). See include/cg1/audiostream.h.
#include <math.h>
#include <string.h>
#include "cg1/audiostream.h"
#include "core/rdataconst.h"
#include "core/conv.h"

// The pause and stop logic, shared by the per-stream calls and the pool loops.
__forceinline void CAudioStream::ApplyPause(bool pause)
{
    if ((m_state == STREAM_PLAYING || m_state == STREAM_PAUSED || m_state == STREAM_STARTING ||
         m_state == STREAM_PRIMING) && !(m_flags & STREAMF_HELD)) {
        if (!(m_flags & STREAMF_FLUSHED)) {
            if (pause) {
                IDirectSoundStream_Pause(m_stream, DSSTREAMPAUSE_PAUSE);
                m_state = STREAM_PAUSED;
                m_flags &= ~STREAMF_PAUSE;
                return;
            }
            IDirectSoundStream_Pause(m_stream, DSSTREAMPAUSE_RESUME);
            m_state = STREAM_PLAYING;
        }
        m_flags &= ~STREAMF_PAUSE;
    }
}

__forceinline void CAudioStream::ApplyStop()
{
    if (m_state == STREAM_PLAYING || m_state == STREAM_PAUSED) {
        if (!(m_flags & STREAMF_FLUSHED)) {
            IDirectSoundStream_FlushEx(m_stream, 0, DSSTREAMFLUSHEX_ASYNC);
            m_flags |= STREAMF_FLUSHED;
        }
        m_flags &= ~(STREAMF_PAUSE | STREAMF_HELD);
        if (m_state >= STREAM_OPENING && m_state <= STREAM_DECODER)
            m_flags |= STREAMF_STOPPED;
        else
            m_state = STREAM_STOPPED;
    }
}

// FUNCTION: 0x001ce050
// esc37: device/buffers pinned to the stack; `buffers + i * size` (not a walked pointer) lets the compiler load
// buffers only inside the count>0 guard (push edi after the jle), as the game does.
void CAudioStreamPool::Init(int totalSize, int count, CFileDevice *device, BYTE *buffers)
{
    CONV_STACK_THIS();
    CONV_STACK(device);
    CONV_STACK(buffers);
    int size = totalSize / count;
    m_count = count;
    for (int i = 0; i < m_count; i++) {
        m_streams[i].Init(buffers + i * size, device, size);
        m_streams[i].m_inUse = false;
    }
}

// FUNCTION: 0x001ce0b0
void CAudioStreamPool::Update()
{
    for (int i = 0; i < m_count; i++) {
        CAudioStream *stream = &m_streams[i];
        if (stream->m_state >= STREAM_PAUSED && stream->m_state <= STREAM_PLAYING) {
            if (stream->m_available)
                stream->Update();
            stream->FillRing();
            stream->ApplyVolume();
        }
    }
}

// FUNCTION: 0x001ce100
void CAudioStreamPool::Shutdown()
{
    for (int i = 0; i < m_count; i++) {
        if (m_streams[i].m_stream)
            m_streams[i].m_stream->Release();
    }
    m_count = 0;
}

// FUNCTION: 0x001ce140
CAudioStream *CAudioStreamPool::Allocate()
{
    for (int i = 0; i < m_count; i++) {
        if (!m_streams[i].m_inUse) {
            m_streams[i].m_inUse = true;
            return &m_streams[i];
        }
    }
    return NULL;
}

// FUNCTION: 0x001ce180
void CAudioStreamPool::Free(CAudioStream *stream)
{
    for (int i = 0; i < m_count; i++) {
        if (&m_streams[i] == stream) {
            m_streams[i].m_inUse = false;
            return;
        }
    }
}

// FUNCTION: 0x001ce1b0
void CAudioStreamPool::SetPaused(bool pause)
{
    for (int i = 0; i < m_count; i++)
        m_streams[i].SetPaused(pause);
}

// FUNCTION: 0x001ce1f0
void CAudioStreamPool::StopAll()
{
    for (int i = 0; i < m_count; i++)
        m_streams[i].ApplyStop();
}

// FUNCTION: 0x001ce260
// DirectSound packet completion; the last packet of a song carries a non-zero context.
void CALLBACK StreamPacketDone(LPVOID context, LPVOID packet, DWORD status)
{
    CAudioStream *stream = (CAudioStream *)context;
    stream->m_packetsQueued--;
    if (packet && stream->m_state != STREAM_CLOSED && stream->m_state != STREAM_CLOSING)
        stream->Stop();
    stream->m_packetsDone++;
}

// FUNCTION: 0x001ce290  (NONMATCHING the available update after the first wrap memcpy: game loads m_wrap before sub/store of m_available, ECX vs EDI; tried: if/else instead of early return 60->8, dst local, Consume-helper shape, statement reorders; esc274: dst local after the memcpy, int first/rest, readPos before available (11), one copy helper for both chunks (89), dead `wrap` local removed; esc324 (all 8, identical code): `BYTE *dst = m_wrap + first` right after the first memcpy, avail/pos/wrap read into locals before the stores, dst += first after the stores; class: regalloc tie (game gives the m_available temp ECX, the freed rep count; ours EDI, so the m_wrap reload waits); esc574: permuter 600 s mix 8; esc664: one function-wide `int avail` (assigned in the range test, reused in the skip block and after the first memcpy: 9; in the range test and the arm only: 8), the `m_readOffset + size` end local reused for the available temp (8), `m_available = m_available - first` / `+= -(int)first` (8), readPos updated before available (23); f7c (24 forms, none below 8): 8 = rest as `size; rest -= first` with a dst local, m_readOffset = 0 right after the memcpy, a dst local assigned twice, `&m_wrap[first]`, the second source as m_ring + m_readOffset after the zero, a dead `m_readOffset += first`, the range test's sum swapped, an unsigned available subtract, a `wrap` local for the second copy, driver object first; worse: rest before the first memcpy 63, rest right after it 24, rest between the two updates 19, `size - first` spelled out three times 63, size reduced in place 69, dst from STREAM_RING_SIZE - m_readOffset 29, *data stored before the first copy 42, `first` hoisted with `size > first` as the test 40, a return in the wrap arm 60; f38i (build/agent_f38i/p9.py): the second destination from the first memcpy's return value 34 (`+ first` at the call) / 51 (`+ first` on the result), `&stream->m_wrap[first]` with `&stream->m_ring[stream->m_readOffset]` 8; best score 8)
// WMA decoder input: hands out `size` bytes at `offset` from the ring (copying a wrapping request
// into the scratch area after the ring); 0 if the data isn't buffered.
DWORD CALLBACK StreamReadData(LPVOID context, DWORD offset, DWORD size, LPVOID *data)
{
    CAudioStream *stream = (CAudioStream *)context;
    if (offset < stream->m_readPos || offset > stream->m_available + stream->m_readPos)
        return 0;
    if (offset != stream->m_readPos) {
        DWORD skip = offset - stream->m_readPos;
        stream->m_readOffset += skip;
        stream->m_available -= skip;
        stream->m_readPos = offset;
        if ((int)stream->m_readOffset >= STREAM_RING_SIZE)
            stream->m_readOffset -= STREAM_RING_SIZE;
    }
    if (stream->m_readOffset + size > STREAM_RING_SIZE) {
        DWORD first = STREAM_RING_SIZE - stream->m_readOffset;
        memcpy(stream->m_wrap, stream->m_ring + stream->m_readOffset, first);
        stream->m_available -= first;
        stream->m_readPos += first;
        DWORD rest = size - first;
        stream->m_readOffset = 0;
        memcpy(stream->m_wrap + first, stream->m_ring, rest);
        stream->m_readOffset += rest;
        stream->m_readPos += rest;
        stream->m_available -= rest;
        *data = stream->m_wrap;
    } else {
        *data = stream->m_ring + stream->m_readOffset;
        stream->m_readOffset += size;
        stream->m_readPos += size;
        stream->m_available -= size;
        if (stream->m_readOffset == STREAM_RING_SIZE)
            stream->m_readOffset = 0;
    }
    return size;
}

// FUNCTION: 0x001ce3b0
// Creates the DirectSound stream (stereo 16-bit 44.1 kHz PCM), sets its mix volumes, and carves the
// caller's buffer into the bank header (0x800), the decoded packets and the ring at its end.
void CAudioStream::Init(BYTE *buffer, CFileDevice *fileDevice, int bufferSize)
{
    CONV_STACK(fileDevice);
    CONV_STACK(bufferSize);
    DSSTREAMDESC streamDesc = { 0 };
    WAVEFORMATEX pcmFormat = { 0 };
    pcmFormat.wFormatTag = WAVE_FORMAT_PCM;
    pcmFormat.nChannels = 2;
    pcmFormat.nSamplesPerSec = 44100;
    pcmFormat.wBitsPerSample = 16;
    pcmFormat.nBlockAlign = 4;
    pcmFormat.nAvgBytesPerSec = 44100 * 4;
    streamDesc.dwMaxAttachedPackets = STREAM_NUM_PACKETS;
    streamDesc.lpwfxFormat = &pcmFormat;
    streamDesc.lpfnCallback = StreamPacketDone;
    streamDesc.lpvContext = this;
    DirectSoundCreateStream(&streamDesc, &m_stream);
    SetMixBins();
    m_volume = 1.0f;
    SetMixVolumes(1.0f, 0.708f, 0.0f, 0.125f);
    m_packets = buffer + STREAM_HEADER_SIZE;
    int dataSize = bufferSize - STREAM_RING_SIZE - STREAM_HEADER_SIZE;
    m_224 = STREAM_HEADER_SIZE;
    m_ring = m_packets + dataSize;
    m_1C = STREAM_HEADER_SIZE;
    m_available = 0;
    m_writeOffset = 0;
    m_readOffset = 0;
    m_readPos = 0;
    m_readPending = false;
    m_flags = 0;
    m_group = 0;
    m_dataEnd = 0;
    m_dataStart = 0;
    m_rate = 0;
    m_state = STREAM_IDLE;
    m_file = NULL;
    m_decoder = NULL;
    m_header = (SStreamBankHeader *)buffer;
    m_228 = dataSize;
    m_ringSize = STREAM_RING_SIZE;
    m_wrap = m_ring + STREAM_RING_SIZE;
    m_device = fileDevice;
    m_handle = INVALID_HANDLE_VALUE;
}

// FUNCTION: 0x001ce500
// Opens a music bank and reads its header and song table (one step per call; returns true once ready).
bool CAudioStream::LoadBank(const char *path)
{
    switch (m_state) {
    case STREAM_CLOSING: {
        DWORD status;
        if (m_decoder) {
            m_decoder->GetStatus(&status);
            if (!(status & XMO_STATUSF_ACCEPT_OUTPUT_DATA))
                return false;
        }
        if (m_file && m_file->Poll() == FILESTATE_BUSY)
            return false;
        Release();
        m_state = STREAM_CLOSED;
    }
    case STREAM_IDLE:
    case STREAM_CLOSED:
        strcpy(m_path, path);
        m_file = (CFile *)m_device->OpenFile(m_path, FILEOPEN_READ | FILEOPEN_ASYNC);
        m_state = STREAM_OPENING;
    case STREAM_OPENING:
        if (m_file->Poll() == FILESTATE_BUSY)
            return false;
        m_file->Read(m_header, STREAM_HEADER_SIZE);
        m_state = STREAM_READ_HEADER;
    case STREAM_READ_HEADER: {
        if (m_file->Poll() == FILESTATE_BUSY)
            return false;
        SStreamBankHeader *header = m_header;
        m_format = (SStreamFormat *)((BYTE *)header + header->m_formatOffset);
        unsigned int sectorSize = m_format->m_sectorSize;
        int headerAndTableSize = (header->m_tableSize + header->m_tableOffset - 1 + sectorSize) / sectorSize * sectorSize;
        if (headerAndTableSize > STREAM_HEADER_SIZE)
            m_file->Read((BYTE *)header + STREAM_HEADER_SIZE, headerAndTableSize - STREAM_HEADER_SIZE);
        m_state = STREAM_READ_TABLE;
    }
    case STREAM_READ_TABLE:
        if (m_file->Poll() == FILESTATE_BUSY)
            return false;
        m_table = (BYTE *)m_header + m_header->m_tableOffset;
        m_handle = m_file->m_handle;
        m_state = STREAM_READY;
    case STREAM_READY:
        return true;
    }
    return false;
}

// FUNCTION: 0x001ce6a0
// f7c 21 -> MATCH: the entry is read through the member m_entry, never through a local. The value VC forwards
// from the m_entry store keeps its register (EAX) to the end of the block, so m_table and the two sum operands
// are loaded into registers of their own (`mov ecx,[esi+0x254]; add eax,ecx`, `mov edx,[eax+8]; add ecx,edx`)
// and the sum is one statement; a local `entry` gave `add eax,[mem]` and reused EAX (21-107 in every form).
// Starts song `song` of the bank at `path`, `offset` bytes in (one step per call; true once the
// stream is primed).
bool CAudioStream::Play(const char *path, int song, int offset)
{
    switch (m_state) {
    case STREAM_IDLE:
    case STREAM_OPENING:
    case STREAM_READ_HEADER:
    case STREAM_CLOSING:
    case STREAM_CLOSED:
        if (!LoadBank(path))
            return false;
    case STREAM_READY:
        m_entry = (SStreamEntry *)(m_table + m_format->m_entrySize * song);
        if (offset >= (int)m_entry->m_length)
            offset = m_entry->m_length - 0x2800;
        if (offset < 0)
            offset = 0;
        m_dataStart = m_header->m_dataOffset + m_entry->m_offset;
        m_dataEnd = (offset + 0x7ff) / 0x800 * 0x800 + m_dataStart;
        m_file->Seek(m_dataStart, FILE_BEGIN);
        m_state = STREAM_SEEKING;
    case STREAM_SEEKING:
        if (m_file->Poll() == FILESTATE_BUSY)
            return false;
        m_state = STREAM_FILLING;
        m_available = 0;
        m_writeOffset = 0;
        m_readOffset = 0;
        m_readPos = 0;
        m_readPending = false;
    case STREAM_FILLING:
        if (!FillRing())
            return false;
        CreateDecoder();
    case STREAM_DECODER: {
        WAVEFORMATEX format = { 0 };
        m_decoder->DoWork();
        DWORD status;
        m_decoder->GetStatus(&status);
        if (!(status & XMO_STATUSF_ACCEPT_OUTPUT_DATA))
            return false;
        m_state = STREAM_STARTING;
        memset(m_packetStatus, 0, sizeof(m_packetStatus));
        m_packetsDone = 0;
        m_playPos = 0;
        SetPaused(true);
        WMAXMOFileHeader header;
        m_decoder->GetFileHeader(&header);
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.wBitsPerSample = 16;
        m_rate = 0x1f4000 / header.dwSampleRate;
        m_23C = header.dwDuration;
        format.nSamplesPerSec = header.dwSampleRate;
        format.nChannels = (WORD)header.dwNumChannels;
        format.nBlockAlign = format.nChannels * 16 / 8;
        format.nAvgBytesPerSec = format.nBlockAlign * header.dwSampleRate;
        IDirectSoundStream_SetFormat(m_stream, &format);
        SetMixBins();
        SetMixVolumes(1.0f, 0.708f, 0.0f, 0.125f);
        IDirectSoundStream_SetHeadroom(m_stream, 0);
        m_lastPacket = false;
        if (m_flags & STREAMF_STOPPED) {
            Stop();
            return true;
        }
        m_state = STREAM_PRIMING;
    }
    case STREAM_PRIMING:
        m_packetsQueued = 0;
        if (Update() != 0)
            return false;
        m_state = STREAM_PAUSED;
    case STREAM_PAUSED:
        return true;
    }
    return false;
}

// FUNCTION: 0x001ce920
bool CAudioStream::Close()
{
    if (m_state != STREAM_STOPPED)
        Stop();
    m_format = NULL;
    m_entry = NULL;
    m_rate = 0;
    if (m_state == STREAM_DECODER)
        goto closing;
    if (m_file != NULL && m_file->Poll() == FILESTATE_BUSY)
        goto closing;
    Release();
    m_state = STREAM_CLOSED;
    return true;
closing:
    m_state = STREAM_CLOSING;
    return true;
}

// FUNCTION: 0x001ce980
void CAudioStream::SetPaused(bool pause)
{
    CONV_STACK(pause);
    ApplyPause(pause);
}

// FUNCTION: 0x001ce9f0
// ApplyPause written out per arm: both arms' flushed tests share one `clear:` block (the game's
// `and [mem]`), and a stream not in a pausable state skips straight to the final state store.
void CAudioStream::Resume()
{
    if (m_flags & STREAMF_FLUSHED) {
        m_flags |= STREAMF_PAUSE;
        if (!(m_state == STREAM_PLAYING || m_state == STREAM_PAUSED || m_state == STREAM_STARTING ||
              m_state == STREAM_PRIMING) || (m_flags & STREAMF_HELD))
            goto done;
        if (m_flags & STREAMF_FLUSHED)
            goto clear;
        IDirectSoundStream_Pause(m_stream, DSSTREAMPAUSE_PAUSE);
        m_state = STREAM_PAUSED;
        m_flags &= ~STREAMF_PAUSE;
        goto done;
    }
    m_flags &= ~STREAMF_HELD;
    if (!(m_state == STREAM_PLAYING || m_state == STREAM_PAUSED || m_state == STREAM_STARTING ||
          m_state == STREAM_PRIMING) || (m_flags & STREAMF_HELD))
        goto done;
    if (!(m_flags & STREAMF_FLUSHED)) {
        IDirectSoundStream_Pause(m_stream, DSSTREAMPAUSE_RESUME);
        m_state = STREAM_PLAYING;
    }
clear:
    m_flags &= ~STREAMF_PAUSE;
done:
    m_state = STREAM_PLAYING;
}

// FUNCTION: 0x001cea80
void CAudioStream::Stop()
{
    ApplyStop();
}

// FUNCTION: 0x001cead0
int CAudioStream::CountQueuedPackets()
{
    int count = 0;
    for (int i = 0; i < STREAM_NUM_PACKETS; i++) {
        if (m_packetStatus[i] != XMEDIAPACKET_STATUS_PENDING)
            count++;
    }
    return count;
}

// FUNCTION: 0x001ceb10
// (esc292: MATCH with three changes: a `found` flag for the free-packet search (a constant flag lets cl thread
// the not-found exit straight out; `if (i >= N) break` left a re-test on the found path, 18 -> 10); pContext
// cleared before dwMaxSize = m_decoded (10 -> 8); memset instead of `= { 0 }`, which keeps the dead zero store
// to pvBuffer the game has (8 -> 0).)
// Decodes into free packets and queues them on the stream (at most eight per call).
int CAudioStream::Update()
{
    m_decoder->DoWork();
    DWORD status;
    m_decoder->GetStatus(&status);
    if (status & XMO_STATUSF_ACCEPT_OUTPUT_DATA) {
        DWORD streamStatus;
        m_stream->GetStatus(&streamStatus);
        if (STREAMF_FLUSHED & m_flags) {
            if (streamStatus & 0x10000) {
                return CountQueuedPackets();
            }
            m_flags &= ~STREAMF_FLUSHED;
            if (m_flags & STREAMF_PAUSE) {
                m_flags &= ~STREAMF_PAUSE;
                Resume();
            } else {
                SetPaused(true);
            }
        }
        {
            long count = 0;
            while (true) {
                bool found = false;
                int i = 0;
                while (STREAM_NUM_PACKETS > i) {
                    if (m_packetStatus[i] != XMEDIAPACKET_STATUS_PENDING) {
                        found = true;
                        break;
                    }
                    i++;
                }
                if (!found) {
                    break;
                }
                if (!(streamStatus & XMO_STATUSF_ACCEPT_INPUT_DATA)) {
                    break;
                }
                if (m_lastPacket) {
                    break;
                } else if (m_readPending || count >= 8) {
                    break;
                }
                XMEDIAPACKET packet;
                memset(&packet, 0, sizeof(packet));
                packet.pvBuffer = m_packets + i * STREAM_PACKET_SIZE;
                packet.dwMaxSize = STREAM_PACKET_SIZE;
                packet.pdwCompletedSize = &m_decoded;
                m_decoder->Process(NULL, &packet);
                packet.pdwStatus = &m_packetStatus[i];
                packet.pdwCompletedSize = NULL;
                packet.pContext = NULL;
                packet.dwMaxSize = m_decoded;
                if (m_decoded != STREAM_PACKET_SIZE || m_entry->m_length <= m_readPos) {
                    m_lastPacket = true;
                    packet.pContext = (LPVOID) 1;
                }
                if (m_decoded == 0) {
                    memset(packet.pvBuffer, 0, STREAM_PACKET_SIZE);
                    packet.dwMaxSize = STREAM_PACKET_SIZE;
                }
                if (!(m_flags & STREAMF_FLUSHED)) {
                    m_stream->Process(&packet, NULL);
                    m_packetsQueued++;
                }
                m_playPos = SetFilePointer(m_handle, 0, NULL, FILE_CURRENT) - m_dataStart;
                m_stream->GetStatus(&streamStatus);
                ++count;
            }
        }
        if (m_lastPacket) {
            if (!(m_flags & STREAMF_FLUSHED)) {
                m_stream->Discontinuity();
            }
        }
    }
    return CountQueuedPackets();
}

// FUNCTION: 0x001cece0
void CAudioStream::CreateDecoder()
{
    WAVEFORMATEX format;
    WmaCreateInMemoryDecoderEx(StreamReadData, this, 4, &format, &m_decoder);
    m_state = STREAM_DECODER;
}

// FUNCTION: 0x001ced10
void CAudioStream::Release()
{
    if (m_decoder) {
        m_decoder->Release();
        m_decoder = NULL;
    }
    if (m_file) {
        m_file->Close();
        m_file = NULL;
    }
    m_available = 0;
    m_writeOffset = 0;
    m_readOffset = 0;
    m_readPos = 0;
    m_readPending = false;
    m_state = STREAM_IDLE;
    m_flags &= ~STREAMF_STOPPED;
    m_handle = INVALID_HANDLE_VALUE;
}

// FUNCTION: 0x001ced70
bool CAudioStream::IsLoading()
{
    if (m_state <= STREAM_PRIMING && m_state != STREAM_IDLE)
        return true;
    return false;
}

// FUNCTION: 0x001ced90
bool CAudioStream::IsNotPlaying()
{
    if (m_state != STREAM_PLAYING && m_state != STREAM_PAUSED)
        return true;
    return false;
}

// Linear volume to DirectSound hundredths of a decibel.
static inline LONG VolumeToMillibels(float volume)
{
    if (volume > 1e-5) {
        float decibels = log10(volume) * g_k3A7950;
        return (LONG)(decibels * g_k3A2928);
    }
    return DSBVOLUME_MIN;
}

// FUNCTION: 0x001cedb0
// Sets the stream's per-speaker mix bin volumes (front L/R, rear L/R, center, LFE) and applies them to DirectSound.
void CAudioStream::SetMixVolumes(float front, float rear, float center, float lfe)
{
    m_mixVolumes[0].lVolume = VolumeToMillibels(front);
    m_mixVolumes[1].lVolume = VolumeToMillibels(front);
    m_mixVolumes[2].lVolume = VolumeToMillibels(rear);
    m_mixVolumes[3].lVolume = VolumeToMillibels(rear);
    m_mixVolumes[4].lVolume = VolumeToMillibels(center);
    m_mixVolumes[5].lVolume = VolumeToMillibels(lfe);
    IDirectSoundStream_SetMixBinVolumes(m_stream, &m_mixBins);
}

// FUNCTION: 0x001cef10
void CAudioStream::ApplyVolume()
{
    LONG volume = VolumeToMillibels(g_streamGroupVolumes[m_group].m_volume * m_volume);
    if (!(m_flags & STREAMF_FLUSHED))
        IDirectSoundStream_SetVolume(m_stream, volume);
}

// FUNCTION: 0x001cef70
void CAudioStream::SetMixBins()
{
    (((DSMIXBINVOLUMEPAIR *) m_mixVolumes)[1]).dwMixBin = DSMIXBIN_FRONT_RIGHT;
    ((DSMIXBINVOLUMEPAIR *) m_mixVolumes)[2].dwMixBin = DSMIXBIN_BACK_LEFT;
    (((DSMIXBINVOLUMEPAIR *) m_mixVolumes)[3]).dwMixBin = DSMIXBIN_BACK_RIGHT;
    ((DSMIXBINVOLUMEPAIR *) m_mixVolumes)[4].dwMixBin = DSMIXBIN_FRONT_CENTER;
    ((DSMIXBINVOLUMEPAIR *) m_mixVolumes)[5].dwMixBin = DSMIXBIN_LOW_FREQUENCY;
    ((DSMIXBINVOLUMEPAIR *) m_mixVolumes)[0].dwMixBin = DSMIXBIN_FRONT_LEFT;
    m_mixBins.dwMixBinCount = 6;
    m_mixBins.lpMixBinVolumePairs = ((DSMIXBINVOLUMEPAIR *) m_mixVolumes);
    IDirectSoundStream_SetMixBins(m_stream, &m_mixBins);
}

// FUNCTION: 0x001cefc0
// Keeps a 128 KB read in flight into the ring; true when the ring is full enough.
bool CAudioStream::FillRing()
{
    if (m_readPending) {
        if (m_file->Poll() == FILESTATE_BUSY)
            return false;
        m_available += STREAM_READ_CHUNK;
        m_writeOffset += STREAM_READ_CHUNK;
        if (m_writeOffset == STREAM_RING_SIZE)
            m_writeOffset = 0;
        m_readPending = false;
    }
    if (STREAM_RING_SIZE - m_available >= STREAM_READ_CHUNK) {
        if (m_readPos == 0 && m_readOffset == 0 && m_available == 0)
            m_readPos = (DWORD)m_file->m_pos - m_dataStart;
        m_file->Read(m_ring + m_writeOffset, STREAM_READ_CHUNK);
        m_readPending = true;
        return false;
    }
    return true;
}

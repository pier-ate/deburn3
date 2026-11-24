// PC port: the XDK's WMA decoder media objects (WmaCreateInMemoryDecoderEx, XWmaDecoderCreateMediaObject), used
// for the EA Trax music, the movie soundtracks (ovid\movie.xwb) and user soundtracks. The game's XACT wave banks
// (.xwb, format tag 2 = WMA) hold complete ASF files, WMA version 2 (format tag 0x161): EA Trax 160 kbit/s 44.1 kHz
// stereo, 7468-byte ASF packets, one 7431-byte block per packet (docs/research/pc-port.md "Audio").
//
// This file demultiplexes the ASF itself (header, file / stream properties, fixed-size data packets, payloads
// reassembled into media objects) and decodes the media objects with the WMA decoder that ships with Windows
// (Media Foundation's CLSID_CWMADecMediaObject transform, 32-bit in SysWOW64): nothing to download or
// redistribute. A cross-platform build would swap the transform for another WMA v2 decoder behind DecodeObject().
//
// Reading follows the XDK's contract: the data callback hands out bytes at increasing offsets from the game's ring
// buffer (src/cg1/audio/audiostream.cpp StreamReadData: a read consumes, so nothing is read twice) and returns 0
// when they are not buffered yet; the decoder then waits and reports no output until the data arrives. Requests
// are 1 KB blocks aligned to the song start, so none crosses the ring's end (0x40000) and the ring's wrap copy
// (placed right after the stream's buffer) is never used. DoWork / GetStatus / Process decode ahead into a PCM FIFO;
// GetStatus reports output only when a whole 8 KB packet (or the end of the song) is ready, because the game takes
// a short packet as the song's last.
#include <xtl.h>

#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mftransform.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")

namespace {

// {2EEB4ADF-4578-4D10-BCA7-BB955F56320A} CLSID_CWMADecMediaObject (wmcodecdsp.h)
const GUID kClsidWmaDecoder = {0x2eeb4adf, 0x4578, 0x4d10, {0xbc, 0xa7, 0xbb, 0x95, 0x5f, 0x56, 0x32, 0x0a}};

// ASF object GUIDs (as stored: little-endian fields)
const GUID kAsfHeader = {0x75b22630, 0x668e, 0x11cf, {0xa6, 0xd9, 0x00, 0xaa, 0x00, 0x62, 0xce, 0x6c}};
const GUID kAsfData = {0x75b22636, 0x668e, 0x11cf, {0xa6, 0xd9, 0x00, 0xaa, 0x00, 0x62, 0xce, 0x6c}};
const GUID kAsfFileProps = {0x8cabdca1, 0xa947, 0x11cf, {0x8e, 0xe4, 0x00, 0xc0, 0x0c, 0x20, 0x53, 0x65}};
const GUID kAsfStreamProps = {0xb7dc0791, 0xa9b7, 0x11cf, {0x8e, 0xe6, 0x00, 0xc0, 0x0c, 0x20, 0x53, 0x65}};
const GUID kAsfAudioMedia = {0xf8699e40, 0x5b4d, 0x11cf, {0xa8, 0xfd, 0x00, 0x80, 0x5f, 0x5c, 0x44, 0x2b}};

bool Trace()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIOLOG") != NULL;
    return on != 0;
}

uint32_t Rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
uint64_t Rd64(const uint8_t *p) { return Rd32(p) | (uint64_t)Rd32(p + 4) << 32; }
uint16_t Rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

// An ASF variable-size field (length type 0..3 = none / byte / word / dword).
uint32_t RdVar(const uint8_t *&p, int type)
{
    uint32_t v = 0;
    switch (type & 3) {
    case 1: v = p[0]; p += 1; break;
    case 2: v = Rd16(p); p += 2; break;
    case 3: v = Rd32(p); p += 4; break;
    }
    return v;
}

bool InitMf()
{
    static int s_ok = -1;
    if (s_ok < 0) {
        HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
        (void)hr;   // RPC_E_CHANGED_MODE: the thread already has COM
        s_ok = SUCCEEDED(MFStartup(MF_VERSION, MFSTARTUP_LITE));
        if (!s_ok)
            fprintf(stderr, "b3port: audio: Media Foundation did not start: WMA music stays silent\n");
    }
    return s_ok == 1;
}

class WmaDecoder : public XWmaFileMediaObject {
public:
    WmaDecoder(LPFNWMAXMODATACALLBACK cb, void *ctx) : m_cb(cb), m_ctx(ctx) {}
    WmaDecoder(HANDLE file, DWORD base) : m_file(file), m_fileBase(base) {}
    ~WmaDecoder()
    {
        if (m_mft)
            m_mft->Release();
        if (m_outSample)
            m_outSample->Release();
    }

    ULONG __stdcall AddRef() override { return ++m_refs; }
    ULONG __stdcall Release() override
    {
        ULONG r = --m_refs;
        if (!r)
            delete this;
        return r;
    }
    HRESULT __stdcall GetInfo(void *) override { return S_OK; }
    HRESULT __stdcall GetStatus(LPDWORD status) override
    {
        Pump(kPacket);
        *status = m_ready && (m_pcm.size() - m_pcmHead >= kPacket || m_eof) ? XMO_STATUSF_ACCEPT_OUTPUT_DATA : 0;
        return S_OK;
    }
    HRESULT __stdcall Process(LPCXMEDIAPACKET, LPCXMEDIAPACKET out) override
    {
        if (!out)
            return S_OK;
        Pump(out->dwMaxSize);
        DWORD n = (DWORD)(m_pcm.size() - m_pcmHead);
        if (n > out->dwMaxSize)
            n = out->dwMaxSize;
        if (out->pvBuffer && n)
            memcpy(out->pvBuffer, m_pcm.data() + m_pcmHead, n);
        m_pcmHead += n;
        if (m_pcmHead > (1 << 20)) {
            m_pcm.erase(m_pcm.begin(), m_pcm.begin() + m_pcmHead);
            m_pcmHead = 0;
        }
        if (out->pdwCompletedSize)
            *out->pdwCompletedSize = n;
        if (out->pdwStatus)
            *out->pdwStatus = S_OK;
        return S_OK;
    }
    HRESULT __stdcall Discontinuity() override { return S_OK; }
    HRESULT __stdcall Flush() override { return S_OK; }
    HRESULT __stdcall Seek(LONG, DWORD, LPDWORD abs) override
    {
        if (abs)
            *abs = 0;
        return S_OK;
    }
    HRESULT __stdcall GetLength(LPDWORD len) override
    {
        *len = m_durationMs;
        return S_OK;
    }
    VOID __stdcall DoWork() override { Pump(2 * kPacket); }
    HRESULT __stdcall GetFileHeader(WMAXMOFileHeader *h) override
    {
        Pump(0);
        h->dwVersion = 2;
        h->dwSampleRate = m_wfx.nSamplesPerSec ? m_wfx.nSamplesPerSec : 44100;
        h->dwNumChannels = m_wfx.nChannels ? m_wfx.nChannels : 2;
        h->dwDuration = m_durationMs;
        h->dwBitrate = m_wfx.nAvgBytesPerSec * 8;
        return S_OK;
    }

    // The PCM format the decoder produces (16-bit, the stream's rate and channels).
    void OutputFormat(LPWAVEFORMATEX f)
    {
        memset(f, 0, sizeof *f);
        f->wFormatTag = WAVE_FORMAT_PCM;
        f->nChannels = m_wfx.nChannels ? m_wfx.nChannels : 2;
        f->nSamplesPerSec = m_wfx.nSamplesPerSec ? m_wfx.nSamplesPerSec : 44100;
        f->wBitsPerSample = 16;
        f->nBlockAlign = (WORD)(f->nChannels * 2);
        f->nAvgBytesPerSec = f->nBlockAlign * f->nSamplesPerSec;
    }

    // Reads (blocking only in file mode) until the header is parsed; true if it is.
    bool Open()
    {
        Pump(0);
        return m_ready;
    }

private:
    enum { kPacket = 0x2000, kBlock = 0x400 };

    // ---- byte source
    // Ensures `need` unread bytes; false if the data is not available yet (or past the end).
    bool Fill(size_t need)
    {
        while (m_in.size() - m_inHead < need) {
            if (m_inHead > 0x10000) {
                m_in.erase(m_in.begin(), m_in.begin() + m_inHead);
                m_inHead = 0;
            }
            if (m_end && m_next >= m_end)
                return false;
            if (m_cb) {
                DWORD size = kBlock - (DWORD)(m_next % kBlock);
                void *data = NULL;
                DWORD got = m_cb(m_ctx, (DWORD)m_next, size, &data);
                if (!got || !data)
                    return false;
                m_in.insert(m_in.end(), (const uint8_t *)data, (const uint8_t *)data + got);
                m_next += got;
            } else {
                uint8_t buf[0x10000];
                LONG hi = (LONG)((m_fileBase + m_next) >> 32);
                SetFilePointer(m_file, (LONG)(m_fileBase + m_next), &hi, FILE_BEGIN);
                DWORD got = 0;
                if (!ReadFile(m_file, buf, sizeof buf, &got, NULL) || !got)
                    return false;
                m_in.insert(m_in.end(), buf, buf + got);
                m_next += got;
            }
        }
        return true;
    }
    const uint8_t *Peek() const { return m_in.data() + m_inHead; }
    void Skip(size_t n) { m_inHead += n; }

    // ---- ASF
    bool ParseHeader()
    {
        if (!Fill(30))
            return false;
        if (memcmp(Peek(), &kAsfHeader, 16)) {
            Fail("not an ASF file");
            return false;
        }
        uint32_t size = (uint32_t)Rd64(Peek() + 16);
        if (size < 30 || size > 0x100000 || !Fill(size + 50)) {
            if (size < 30 || size > 0x100000)
                Fail("bad ASF header size");
            return false;
        }
        const uint8_t *h = Peek();
        uint32_t count = Rd32(h + 24);
        const uint8_t *p = h + 30;
        bool haveStream = false;
        for (uint32_t i = 0; i < count && p + 24 <= h + size; i++) {
            uint32_t osz = (uint32_t)Rd64(p + 16);
            const uint8_t *body = p + 24;
            if (!memcmp(p, &kAsfFileProps, 16)) {
                m_packets = Rd64(body + 32);
                uint64_t play = Rd64(body + 40);
                uint64_t preroll = Rd64(body + 56);
                m_packetSize = Rd32(body + 68);
                uint64_t ms = play / 10000;
                m_durationMs = (DWORD)(ms > preroll ? ms - preroll : ms);
            } else if (!memcmp(p, &kAsfStreamProps, 16) && !memcmp(body, &kAsfAudioMedia, 16) && !haveStream) {
                uint32_t tsl = Rd32(body + 40);
                m_streamNumber = Rd16(body + 48) & 0x7F;
                const uint8_t *ts = body + 54;
                memcpy(&m_wfx, ts, sizeof(WAVEFORMATEX) - 2);
                uint16_t cb = tsl >= 18 ? Rd16(ts + 16) : 0;
                m_wfxExtra.assign(ts + 18, ts + 18 + (cb <= tsl - 18 ? cb : 0));
                m_wfx.cbSize = (WORD)m_wfxExtra.size();
                haveStream = true;
            }
            p += osz;
        }
        const uint8_t *d = h + size;
        if (!haveStream || !m_packetSize || memcmp(d, &kAsfData, 16)) {
            Fail("no WMA audio stream / data object");
            return false;
        }
        uint64_t dataSize = Rd64(d + 16);
        m_end = size + dataSize;
        Skip(size + 50);
        if (Trace())
            fprintf(stderr, "audio: WMA tag 0x%x %d ch %lu Hz %lu bit/s block %u, %llu packets of %u, %lu ms\n",
                    m_wfx.wFormatTag, m_wfx.nChannels, (unsigned long)m_wfx.nSamplesPerSec,
                    (unsigned long)m_wfx.nAvgBytesPerSec * 8, m_wfx.nBlockAlign,
                    (unsigned long long)m_packets, m_packetSize, (unsigned long)m_durationMs);
        if (!CreateTransform())
            return false;
        m_ready = true;
        return true;
    }

    // One data packet: its payloads of our stream go to the media object being assembled.
    void ParsePacket(const uint8_t *pk)
    {
        const uint8_t *p = pk, *end = pk + m_packetSize;
        if (*p & 0x80) {   // error correction data
            int len = *p & 0x0F;
            p += 1 + len;
        }
        uint8_t lt = *p++;
        uint8_t pf = *p++;
        uint32_t packetLen = RdVar(p, lt >> 5);
        RdVar(p, lt >> 1);                        // sequence
        uint32_t padding = RdVar(p, lt >> 3);
        p += 6;                                   // send time, duration
        if (packetLen && packetLen <= m_packetSize)
            end = pk + packetLen;
        end -= padding;
        int payloads = 1, payloadLenType = 2;
        if (lt & 1) {
            payloads = *p & 0x3F;
            payloadLenType = *p >> 6;
            p++;
        }
        for (int i = 0; i < payloads && p < end; i++) {
            int stream = *p++ & 0x7F;
            uint32_t object = RdVar(p, pf >> 4);
            uint32_t offset = RdVar(p, pf >> 2);
            uint32_t repLen = RdVar(p, pf);
            const uint8_t *rep = p;
            p += repLen;
            uint32_t len = (lt & 1) ? RdVar(p, payloadLenType) : (uint32_t)(end - p);
            if (p + len > end)
                len = (uint32_t)(end - p);
            if (stream == m_streamNumber) {
                if (repLen == 1) {   // compressed payload: sub-payloads, each a whole object
                    const uint8_t *s = p, *e = p + len;
                    while (s < e) {
                        uint32_t n = *s++;
                        if (s + n > e)
                            break;
                        DecodeObject(s, n);
                        s += n;
                    }
                } else {
                    uint32_t objSize = repLen >= 4 ? Rd32(rep) : len;
                    if (offset == 0 || object != m_object) {
                        m_obj.clear();
                        m_object = object;
                        m_objSize = objSize;
                    }
                    m_obj.insert(m_obj.end(), p, p + len);
                    if (m_obj.size() >= m_objSize) {
                        DecodeObject(m_obj.data(), (uint32_t)m_obj.size());
                        m_obj.clear();
                    }
                }
            }
            p += len;
        }
    }

    // ---- decoding (Media Foundation's WMA decoder transform)
    bool CreateTransform()
    {
        if (!InitMf())
            return Fail("Media Foundation unavailable");
        if (FAILED(CoCreateInstance(kClsidWmaDecoder, NULL, CLSCTX_INPROC_SERVER, IID_IMFTransform,
                                    (void **)&m_mft)))
            return Fail("the Windows WMA decoder (CLSID_CWMADecMediaObject) is not installed");
        std::vector<uint8_t> wfx(sizeof(WAVEFORMATEX) + m_wfxExtra.size());
        memcpy(wfx.data(), &m_wfx, sizeof(WAVEFORMATEX));
        if (!m_wfxExtra.empty())
            memcpy(wfx.data() + sizeof(WAVEFORMATEX), m_wfxExtra.data(), m_wfxExtra.size());
        IMFMediaType *in = NULL;
        MFCreateMediaType(&in);
        HRESULT hr = MFInitMediaTypeFromWaveFormatEx(in, (const WAVEFORMATEX *)wfx.data(), (UINT32)wfx.size());
        if (SUCCEEDED(hr))
            hr = m_mft->SetInputType(0, in, 0);
        in->Release();
        if (FAILED(hr))
            return Fail("the WMA decoder refused the input format");
        bool set = false;
        for (DWORD i = 0; !set; i++) {
            IMFMediaType *t = NULL;
            if (FAILED(m_mft->GetOutputAvailableType(0, i, &t)))
                break;
            GUID sub = GUID_NULL;
            UINT32 bits = 0;
            t->GetGUID(MF_MT_SUBTYPE, &sub);
            t->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, &bits);
            if ((sub == MFAudioFormat_PCM && bits == 16) || (sub == MFAudioFormat_Float && bits == 32)) {
                if (SUCCEEDED(m_mft->SetOutputType(0, t, 0))) {
                    set = true;
                    m_float = sub == MFAudioFormat_Float;
                }
            }
            t->Release();
        }
        if (!set)
            return Fail("no PCM output from the WMA decoder");
        MFT_OUTPUT_STREAM_INFO info = {};
        m_mft->GetOutputStreamInfo(0, &info);
        m_mftProvides = (info.dwFlags & (MFT_OUTPUT_STREAM_PROVIDES_SAMPLES | MFT_OUTPUT_STREAM_CAN_PROVIDE_SAMPLES)) != 0;
        m_outSize = info.cbSize > 0x10000 ? info.cbSize : 0x10000;
        m_mft->ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0);
        m_mft->ProcessMessage(MFT_MESSAGE_NOTIFY_START_OF_STREAM, 0);
        return true;
    }

    void DecodeObject(const uint8_t *data, uint32_t size)
    {
        if (!m_mft || !size)
            return;
        IMFMediaBuffer *buf = NULL;
        IMFSample *sample = NULL;
        if (FAILED(MFCreateMemoryBuffer(size, &buf)))
            return;
        BYTE *dst = NULL;
        buf->Lock(&dst, NULL, NULL);
        memcpy(dst, data, size);
        buf->Unlock();
        buf->SetCurrentLength(size);
        MFCreateSample(&sample);
        sample->AddBuffer(buf);
        LONGLONG dur = m_wfx.nAvgBytesPerSec ? (LONGLONG)size * 10000000 / m_wfx.nAvgBytesPerSec : 0;
        sample->SetSampleTime(m_time);
        sample->SetSampleDuration(dur);
        m_time += dur;
        HRESULT hr = m_mft->ProcessInput(0, sample, 0);
        if (hr == MF_E_NOTACCEPTING) {
            Drain();
            hr = m_mft->ProcessInput(0, sample, 0);
        }
        sample->Release();
        buf->Release();
        Drain();
    }

    // Collects every output the transform has ready into the PCM FIFO.
    void Drain()
    {
        for (;;) {
            MFT_OUTPUT_DATA_BUFFER out = {};
            if (!m_mftProvides) {
                if (!m_outSample) {
                    IMFMediaBuffer *b = NULL;
                    MFCreateMemoryBuffer(m_outSize, &b);
                    MFCreateSample(&m_outSample);
                    m_outSample->AddBuffer(b);
                    b->Release();
                }
                IMFMediaBuffer *b = NULL;
                m_outSample->GetBufferByIndex(0, &b);
                b->SetCurrentLength(0);
                b->Release();
                out.pSample = m_outSample;
            }
            DWORD status = 0;
            HRESULT hr = m_mft->ProcessOutput(0, 1, &out, &status);
            if (out.pEvents)
                out.pEvents->Release();
            if (FAILED(hr))
                break;   // MF_E_TRANSFORM_NEED_MORE_INPUT (or an error)
            IMFMediaBuffer *b = NULL;
            if (SUCCEEDED(out.pSample->ConvertToContiguousBuffer(&b))) {
                BYTE *src = NULL;
                DWORD len = 0;
                b->Lock(&src, NULL, &len);
                Append(src, len);
                b->Unlock();
                b->Release();
            }
            if (m_mftProvides)
                out.pSample->Release();
        }
    }

    void Append(const BYTE *src, DWORD len)
    {
        if (!m_float) {
            m_pcm.insert(m_pcm.end(), src, src + len);
            return;
        }
        size_t at = m_pcm.size();
        m_pcm.resize(at + len / 2);
        int16_t *d = (int16_t *)(m_pcm.data() + at);
        const float *f = (const float *)src;
        for (DWORD i = 0; i < len / 4; i++) {
            float s = f[i] * 32767.0f;
            d[i] = (int16_t)(s > 32767.0f ? 32767 : s < -32768.0f ? -32768 : (int)s);
        }
    }

    // Decodes until `need` PCM bytes are buffered, the input runs dry, or the song ends.
    void Pump(size_t need)
    {
        if (m_failed || m_eof)
            return;
        if (!m_ready && !ParseHeader())
            return;
        while (m_pcm.size() - m_pcmHead < need || need == 0) {
            if (m_packet >= m_packets) {
                m_mft->ProcessMessage(MFT_MESSAGE_COMMAND_DRAIN, 0);
                Drain();
                m_eof = true;
                if (Trace())
                    fprintf(stderr, "audio: WMA end of song (%llu packets)\n", (unsigned long long)m_packets);
                return;
            }
            if (!Fill(m_packetSize))
                return;
            ParsePacket(Peek());
            Skip(m_packetSize);
            m_packet++;
            if (need == 0)
                return;
        }
    }

    bool Fail(const char *why)
    {
        if (!m_failed)
            fprintf(stderr, "b3port: audio: WMA decoder: %s\n", why);
        m_failed = true;
        m_eof = true;   // report the end so the game moves on instead of waiting
        m_ready = true;
        return false;
    }

    ULONG m_refs = 1;
    LPFNWMAXMODATACALLBACK m_cb = NULL;
    void *m_ctx = NULL;
    HANDLE m_file = INVALID_HANDLE_VALUE;
    uint64_t m_fileBase = 0;
    uint64_t m_next = 0, m_end = 0;   // next byte offset to read; the end of the ASF data (0 = unknown)
    std::vector<uint8_t> m_in;
    size_t m_inHead = 0;

    bool m_ready = false, m_eof = false, m_failed = false;
    WAVEFORMATEX m_wfx = {};
    std::vector<uint8_t> m_wfxExtra;
    int m_streamNumber = 1;
    uint32_t m_packetSize = 0;
    uint64_t m_packets = 0, m_packet = 0;
    DWORD m_durationMs = 0;
    uint32_t m_object = ~0u, m_objSize = 0;
    std::vector<uint8_t> m_obj;

    IMFTransform *m_mft = NULL;
    IMFSample *m_outSample = NULL;
    bool m_mftProvides = false, m_float = false;
    DWORD m_outSize = 0;
    LONGLONG m_time = 0;
    std::vector<uint8_t> m_pcm;
    size_t m_pcmHead = 0;
};

} // namespace

extern "C" HRESULT WINAPI WmaCreateInMemoryDecoderEx(LPFNWMAXMODATACALLBACK cb, LPVOID ctx, DWORD, LPWAVEFORMATEX format,
                                                     XWmaFileMediaObject **out)
{
    WmaDecoder *d = new WmaDecoder(cb, ctx);
    if (Trace())
        fprintf(stderr, "audio: WmaCreateInMemoryDecoderEx %p\n", (void *)d);
    if (format)
        d->OutputFormat(format);   // the header is read later (the ring may not hold it yet)
    *out = d;
    return S_OK;
}

extern "C" HRESULT WINAPI XWmaDecoderCreateMediaObject(LPCWMAXMODECODERPARAMETERS params, XWmaFileMediaObject **out)
{
    HANDLE file = params ? params->hFile : INVALID_HANDLE_VALUE;
    if (params && params->pszFileName && file == INVALID_HANDLE_VALUE)
        file = CreateFileA(params->pszFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    WmaDecoder *d = new WmaDecoder(file, params ? params->dwFileOffset : 0);
    d->Open();
    *out = d;
    return S_OK;
}

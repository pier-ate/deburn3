// PC port: the XDK's WMA decoder media objects (EA Trax music, movie soundtracks) as silent decoders: always ready
// for output, every packet filled with silence (44.1 kHz stereo, 16-bit), the file header a long song. A real WMA
// decoder replaces this file.
#include <xtl.h>

#include <string.h>

namespace {

struct SilentWma : XWmaFileMediaObject {
    ULONG refs;
    ULONG __stdcall AddRef() override { return ++refs; }
    ULONG __stdcall Release() override
    {
        ULONG r = --refs;
        if (!r)
            delete this;
        return r;
    }
    HRESULT __stdcall GetInfo(void *) override { return S_OK; }
    HRESULT __stdcall GetStatus(LPDWORD status) override
    {
        *status = XMO_STATUSF_ACCEPT_OUTPUT_DATA;
        return S_OK;
    }
    HRESULT __stdcall Process(LPCXMEDIAPACKET in, LPCXMEDIAPACKET out) override
    {
        (void)in;
        if (out) {
            if (out->pvBuffer)
                memset(out->pvBuffer, 0, out->dwMaxSize);
            if (out->pdwCompletedSize)
                *out->pdwCompletedSize = out->dwMaxSize;
            if (out->pdwStatus)
                *out->pdwStatus = S_OK;
        }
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
        *len = 0x7FFFFFFF;
        return S_OK;
    }
    VOID __stdcall DoWork() override {}
    HRESULT __stdcall GetFileHeader(WMAXMOFileHeader *h) override
    {
        h->dwVersion = 2;
        h->dwSampleRate = 44100;
        h->dwNumChannels = 2;
        h->dwDuration = 240000;   // ms
        h->dwBitrate = 128000;
        return S_OK;
    }
};

} // namespace

extern "C" HRESULT WINAPI WmaCreateInMemoryDecoderEx(LPFNWMAXMODATACALLBACK, LPVOID, DWORD, LPWAVEFORMATEX format,
                                                     XWmaFileMediaObject **out)
{
    if (format) {
        memset(format, 0, sizeof *format);
        format->wFormatTag = WAVE_FORMAT_PCM;
        format->nChannels = 2;
        format->nSamplesPerSec = 44100;
        format->wBitsPerSample = 16;
        format->nBlockAlign = 4;
        format->nAvgBytesPerSec = 44100 * 4;
    }
    SilentWma *d = new SilentWma();
    d->refs = 1;
    *out = d;
    return S_OK;
}

extern "C" HRESULT WINAPI XWmaDecoderCreateMediaObject(LPCWMAXMODECODERPARAMETERS, XWmaFileMediaObject **out)
{
    return WmaCreateInMemoryDecoderEx(NULL, NULL, 0, NULL, out);
}

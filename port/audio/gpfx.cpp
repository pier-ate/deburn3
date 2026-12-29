// PC port: the Xbox audio GP (the DSP that runs the effects image a game downloads with
// IDirectSound::DownloadEffectsImage) for the port mixer (port/include/port/audio.h).
//
// The image (dsstdfx.bin layout; Burnout 3 ships its own Sound/DSP/B3XboxFx.bin) holds each effect's DSP56300 code
// and its state block, then the effect table {count, scratch size, count x DSEFFECTMAP (code offset / size, state
// offset / size, Y-memory offset / size, scratch offset / size)}. The code is not readable to us, so the port runs
// its own implementation of every effect kind it recognises (by code size, checked against the XDK's compiled
// effects) and takes the routing and parameters from the state blocks, which the game edits with SetEffectData
// exactly as on the Xbox. State words are 24-bit DSP values in dwords: addresses, or fractions (0x7FFFFF = 1.0).
// Common layout: +0x00 scratch base, +0x04 scratch size, +0x08 Y base, +0x0C Y size, +0x10 output mode (2 = mix
// into the outputs, 0 = overwrite: FX_MIXOUTPUT), +0x14 the inputs, then the outputs, then the parameters.
// DSP addresses: VP mix bin n = 0x1400 + 0x20 n (the bins the voices mix into), GP mix bin n = 0xC00 + 0x20 n
// (0..5 = the speakers), anything else a GP temporary bin. Effects run in the image's order, once per block.
//
// Kinds (docs/research/pc-port.md "Audio: the Xbox mix" has B3XboxFx.bin's 22 effects and their routing):
//   IIR2 (iir2.scr, code 0xC0, Y 0x20): in 0x14, out 0x18; B0 B1 B2 A1 A2 at 0x1C..0x2C, stored halved:
//     y = 2 (B0 x + B1 x1 + B2 x2 + A1 y1 + A2 y2) (the XDK's default low-pass has unity DC gain only so, and
//     B3XboxFx's LFE send default B0 0.5, B1 -0.645, B2 0.276, A1 0.645, A2 -0.276 is then exactly 1).
//   splitter (spliter.scr, 0x90): in 0x14, 8 outputs at 0x18.., the count at 0x38, gains at 0x3C...
//   rate converter (rateconv.scr, 0x1F0): in 0x14, out 0x18; the port's VP already runs at 48 kHz: a copy.
//   crosstalk canceller (xtalk.scr, 0x1D0): 4 ins at 0x14.., 4 outs at 0x24..; not modelled (a copy): the
//     port's 3D panning has no HRTF for it to cancel.
//   I3DL2 reverb (reverb.scr / reverb24k.scr, code >= 0x1000): ins 0x14 / 0x18, speaker outs at 0x1C..0x28;
//     parameters from SetI3DL2Listener, rendered by the port's own feedback-delay-network reverb (below).
//   Burnout 3's engine filter (B3XboxFx effects 1 and 2, code 0x214, state 0x5C; src/audio/dspfilter.cpp
//     SDspFilterSlot::Create / CDspFilter::Commit): in 0x14, out 0x18, then 0x1C omega = 2 pi fc / fs, 0x20
//     0.25 / Q, 0x24 gain A, 0x28 gain B, 0x2C input gain / 8, 0x34 drive / 8, 0x3C output level. Modelled as
//     B x the dry input + A x a state-variable low-pass of the input after its gain and a soft-clipping drive
//     (in a race the curves give fc >= 7.6 kHz (omega saturates at 1.0), Q 1, A 0..0.08, B 1.0, gain 0 / 4
//     (off / on throttle), drive 0..2: a dry send with a little distortion mixed in). The roles follow from how the game computes the values
//     and the values it sends; the exact DSP code is not known. Its output (GP bin 0x11 / 0x12) is what the
//     FX-in voices play on the front speakers: the player car's audible engine (port/audio/dsbuffer.cpp,
//     FXIN buffers; pc-port.md "The player's engine").
#include <port/audio.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

namespace paudio {

namespace {

enum Kind { K_UNKNOWN, K_SPLIT, K_IIR2, K_RATECONV, K_XTALK, K_REVERB, K_B3FILTER };
const char *const kKindNames[] = {"?", "splitter", "iir2", "rateconv", "xtalk", "reverb", "b3filter"};

inline float Frac(uint32_t w)
{
    int32_t v = (int32_t)(w << 8) >> 8;
    return v / 8388608.0f;
}

// The port's I3DL2 reverb: a diffuser, early reflections from a tapped delay and an 8-line feedback delay network
// with per-line decay and high-frequency damping, all at 48 kHz.
struct Reverb {
    enum { N = 8, RING = 1 << 16 };   // 1.36 s of pre-delay / tap ring
    I3DL2Listener p;
    bool on = false;
    std::vector<float> ring = std::vector<float>(RING);
    unsigned w = 0;
    std::vector<float> line[N];
    unsigned lpos[N] = {};
    float lp[N] = {};
    float g[N] = {}, damp[N] = {};
    float ap1[331] = {}, ap2[577] = {};
    unsigned a1 = 0, a2 = 0;
    float apg = 0.5f;
    float hfIn = 0, hfA = 0;          // room HF: one-pole on the input
    float roomGain = 0, reflGain = 0, lateGain = 0;
    unsigned reflDelay = 0, lateDelay = 0;

    static float OnePole(float ratio, float hz)
    {
        // pole a of y = (1 - a) x + a y1 with gain `ratio` (< 1) at `hz`
        if (ratio >= 0.9999f)
            return 0.0f;
        if (ratio < 0.001f)
            ratio = 0.001f;
        float c = cosf(2.0f * 3.14159265f * hz / OUT_RATE);
        float r2 = ratio * ratio;
        float A = 1 - r2, B = 1 - r2 * c;
        float disc = B * B - A * A;
        float a = (B - sqrtf(disc > 0 ? disc : 0)) / A;
        return a < 0 ? 0 : a > 0.999f ? 0.999f : a;
    }

    void Set(const I3DL2Listener &l)
    {
        p = l;
        on = l.room > -10000;
        static const float ms[N] = {29.7f, 37.1f, 41.1f, 43.7f, 53.0f, 59.9f, 67.7f, 79.3f};
        float dens = 0.6f + 0.4f * (l.density < 0 ? 0 : l.density > 100 ? 1 : l.density / 100.0f);
        float t60 = l.decayTime < 0.1f ? 0.1f : l.decayTime;
        float ratio = l.decayHFRatio < 0.1f ? 0.1f : l.decayHFRatio > 2.0f ? 2.0f : l.decayHFRatio;
        float hf = l.hfReference < 20 ? 20 : l.hfReference > 20000 ? 20000 : l.hfReference;
        float gsum = 0;
        for (int i = 0; i < N; i++) {
            unsigned len = (unsigned)(ms[i] * dens * OUT_RATE / 1000.0f);
            if (line[i].size() != len) {
                line[i].assign(len, 0.0f);
                lpos[i] = 0;
                lp[i] = 0;
            }
            g[i] = powf(10.0f, -3.0f * len / (t60 * OUT_RATE));
            float ghf = powf(10.0f, -3.0f * len / (t60 * ratio * OUT_RATE));
            damp[i] = OnePole(ghf / g[i], hf);
            gsum += g[i] * g[i];
        }
        float gavg2 = gsum / N;
        apg = 0.7f * (l.diffusion < 0 ? 0 : l.diffusion > 100 ? 1 : l.diffusion / 100.0f);
        hfA = OnePole(MillibelsToGain(l.roomHF), hf);
        roomGain = MillibelsToGain(l.room);
        reflGain = roomGain * MillibelsToGain(l.reflections > 1000 ? 1000 : l.reflections);
        // the late level is an energy ratio: an impulse into lines with feedback g carries 1 / (1 - g^2)
        lateGain = roomGain * MillibelsToGain(l.reverb > 2000 ? 2000 : l.reverb) * sqrtf(1.0f - gavg2);
        float rd = l.reflectionsDelay < 0 ? 0 : l.reflectionsDelay > 0.3f ? 0.3f : l.reflectionsDelay;
        float vd = l.reverbDelay < 0 ? 0 : l.reverbDelay > 0.1f ? 0.1f : l.reverbDelay;
        reflDelay = (unsigned)(rd * OUT_RATE);
        lateDelay = (unsigned)((rd + vd) * OUT_RATE);
    }

    // in: mono send; out: 4 speakers (FL, FR, BL, BR), added
    void Run(const float *in, float *const *out, int frames)
    {
        static const float tapMs[6] = {0.0f, 3.1f, 7.3f, 11.9f, 17.3f, 23.5f};
        static const float tapG[6] = {0.84f, -0.71f, 0.6f, -0.52f, 0.43f, -0.37f};
        for (int i = 0; i < frames; i++) {
            float x = in[i];
            hfIn = (1 - hfA) * x + hfA * hfIn;   // room HF attenuation
            ring[w & (RING - 1)] = hfIn;
            // early reflections: taps after the reflections delay, alternating sides
            float el = 0, er = 0;
            for (int k = 0; k < 6; k++) {
                unsigned d = reflDelay + (unsigned)(tapMs[k] * OUT_RATE / 1000.0f);
                float s = ring[(w - d) & (RING - 1)] * tapG[k];
                if (k & 1)
                    er += s;
                else
                    el += s;
            }
            el *= reflGain;
            er *= reflGain;
            // late: the delayed send through two diffusing all-passes into the network
            float v = ring[(w - lateDelay) & (RING - 1)];
            float b = ap1[a1];
            float t = v + apg * b;
            ap1[a1] = t;
            v = b - apg * t;
            a1 = (a1 + 1) % 331;
            b = ap2[a2];
            t = v + apg * b;
            ap2[a2] = t;
            v = b - apg * t;
            a2 = (a2 + 1) % 577;
            float o[N], sum = 0;
            for (int k = 0; k < N; k++) {
                o[k] = line[k][lpos[k]];
                sum += o[k];
            }
            sum *= 2.0f / N;   // Householder: o - 2/N (sum)
            for (int k = 0; k < N; k++) {
                float fb = (o[k] - sum) * g[k];
                lp[k] = (1 - damp[k]) * fb + damp[k] * lp[k];
                line[k][lpos[k]] = lp[k] + v * 0.35355f;
                lpos[k] = (lpos[k] + 1) % line[k].size();
            }
            float ll = (o[0] - o[2] + o[4] - o[6]) * 0.5f * lateGain;
            float lr = (o[1] - o[3] + o[5] - o[7]) * 0.5f * lateGain;
            float bl = (o[0] + o[3] - o[5] - o[6]) * 0.5f * lateGain;
            float br = (o[1] + o[2] - o[4] - o[7]) * 0.5f * lateGain;
            if (out[0]) out[0][i] += el + ll;
            if (out[1]) out[1][i] += er + lr;
            if (out[2]) out[2][i] += 0.7f * el + bl;
            if (out[3]) out[3][i] += 0.7f * er + br;
            w++;
        }
    }
};

struct Effect {
    Kind kind = K_UNKNOWN;
    std::vector<uint32_t> state;   // dwords
    float x1 = 0, x2 = 0, y1 = 0, y2 = 0;   // IIR2 history
    float lp = 0, bp = 0;                   // engine filter
    Reverb *reverb = nullptr;
    uint32_t W(int off) const { return off / 4 < (int)state.size() ? state[off / 4] & 0xFFFFFF : 0; }
};

std::vector<Effect> s_fx;
bool s_loaded;
float s_temp[64][256];
int s_gpLog = -1;
unsigned s_blocks;

// An address as a buffer. `in` = read (a VP bin is readable, never written by an effect).
float *Buf(uint32_t a, bool in, float *const *vp, float *const *spk, float *const *gp)
{
    if (a >= 0x1400 && a < 0x1400 + 0x20 * BIN_COUNT)
        return in ? vp[(a - 0x1400) >> 5] : NULL;
    if (a >= 0xC00 && a < 0xC00 + 0x20 * BIN_COUNT) {
        int b = (a - 0xC00) >> 5;
        return b < 6 ? spk[b] : gp[b];
    }
    return s_temp[(a >> 5) & 63];
}

void Out(float *dst, const float *src, int frames, bool mix, float gain = 1.0f)
{
    if (!dst)
        return;
    if (mix)
        for (int i = 0; i < frames; i++)
            dst[i] += src[i] * gain;
    else
        for (int i = 0; i < frames; i++)
            dst[i] = src[i] * gain;
}

void Log()
{
    for (size_t i = 0; i < s_fx.size(); i++) {
        const Effect &e = s_fx[i];
        if (e.kind == K_IIR2)
            fprintf(stderr, "gp: fx %2u iir2 %04X -> %04X  B0 %.3f B1 %.3f B2 %.3f A1 %.3f A2 %.3f\n", (unsigned)i,
                    e.W(0x14), e.W(0x18), Frac(e.W(0x1C)), Frac(e.W(0x20)), Frac(e.W(0x24)), Frac(e.W(0x28)),
                    Frac(e.W(0x2C)));
        else if (e.kind == K_B3FILTER)
            fprintf(stderr, "gp: fx %2u b3filter %04X -> %04X  fc %.0f Hz Q %.2f gainA %.3f gainB %.3f in %.3f "
                    "drive %.3f out %.3f\n", (unsigned)i, e.W(0x14), e.W(0x18),
                    Frac(e.W(0x1C)) * OUT_RATE / 6.2831853f, Frac(e.W(0x20)) > 0 ? 0.25f / Frac(e.W(0x20)) : 0,
                    Frac(e.W(0x24)), Frac(e.W(0x28)), 8 * Frac(e.W(0x2C)), 8 * Frac(e.W(0x34)), Frac(e.W(0x3C)));
        else if (e.kind == K_REVERB && e.reverb)
            fprintf(stderr, "gp: fx %2u reverb %04X -> %04X %04X  room %d roomHF %d decay %.2f s HF %.2f refl %d "
                    "reverb %d (%s)\n", (unsigned)i, e.W(0x14), e.W(0x1C), e.W(0x20), e.reverb->p.room,
                    e.reverb->p.roomHF, e.reverb->p.decayTime, e.reverb->p.decayHFRatio, e.reverb->p.reflections,
                    e.reverb->p.reverb, e.reverb->on ? "on" : "off");
    }
}

} // namespace

bool GpLoadImage(const void *image, size_t size)
{
    const uint8_t *d = (const uint8_t *)image;
    if (!d || size < 0x900)
        return false;
    // the effect table: {count, scratch, maps} whose first code offset is 0x818 (the code starts after a 0x800
    // header and 0x18 bytes of loader words)
    size_t tab = 0;
    for (size_t off = size - 8; off >= 0x800; off -= 4) {
        uint32_t n = *(const uint32_t *)(d + off), code = *(const uint32_t *)(d + off + 8);
        if (n > 0 && n < 64 && code == 0x818 && off + 8 + 32 * (size_t)n <= size) {
            tab = off;
            break;
        }
    }
    if (!tab)
        return false;
    uint32_t n = *(const uint32_t *)(d + tab);
    std::vector<Effect> fx(n);
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t *m = (const uint32_t *)(d + tab + 8 + 32 * i);
        uint32_t codeSize = m[1], stateOff = m[2], stateSize = m[3], ySize = m[5];
        Effect &e = fx[i];
        e.kind = codeSize == 0xC0 && ySize == 0x20 ? K_IIR2
                 : codeSize == 0x90                ? K_SPLIT
                 : codeSize == 0x1F0               ? K_RATECONV
                 : codeSize == 0x1D0               ? K_XTALK
                 : codeSize >= 0x1000              ? K_REVERB
                 : codeSize == 0x214 && stateSize == 0x5C ? K_B3FILTER
                                                          : K_UNKNOWN;
        if (stateOff + stateSize <= size)
            e.state.assign((const uint32_t *)(d + stateOff), (const uint32_t *)(d + stateOff) + stateSize / 4);
        if (e.kind == K_REVERB) {
            e.reverb = new Reverb();
            I3DL2Listener off = {-10000, 0, 0, 1.49f, 0.83f, -2602, 0.007f, 200, 0.011f, 100, 100, 5000};
            e.reverb->Set(off);
        }
    }
    MixerLock();   // the mixer reads s_fx under its lock
    for (Effect &e : s_fx)
        delete e.reverb;
    s_fx.swap(fx);
    s_loaded = true;
    MixerUnlock();
    if (s_gpLog < 0)
        s_gpLog = getenv("B3_GPLOG") != NULL;
    if (s_gpLog) {
        fprintf(stderr, "gp: image of %u effects:", n);
        for (uint32_t i = 0; i < n; i++)
            fprintf(stderr, " %s", kKindNames[s_fx[i].kind]);
        fprintf(stderr, "\n");
    }
    return true;
}

bool GpLoaded() { return s_loaded; }

void GpSetEffectData(int index, int offset, const void *data, int bytes)
{
    if (index < 0 || index >= (int)s_fx.size() || offset < 0 || bytes <= 0 || (offset & 3))
        return;
    Effect &e = s_fx[index];
    if ((size_t)(offset + bytes) > e.state.size() * 4)
        return;
    memcpy((uint8_t *)e.state.data() + offset, data, bytes);   // dword stores: atomic enough for the mixer
}

bool GpGetEffectData(int index, int offset, void *data, int bytes)
{
    if (index < 0 || index >= (int)s_fx.size() || offset < 0 || bytes <= 0 || (offset & 3) ||
        (size_t)(offset + bytes) > s_fx[index].state.size() * 4)
        return false;
    memcpy(data, (const uint8_t *)s_fx[index].state.data() + offset, bytes);
    return true;
}

void GpSetI3DL2Listener(const I3DL2Listener &l)
{
    MixerLock();   // Set may resize the delay lines
    for (Effect &e : s_fx)
        if (e.kind == K_REVERB && e.reverb)
            e.reverb->Set(l);
    MixerUnlock();
}

void GpProcess(float *const *vp, float *const *spk, float *const *gp, int frames)
{
    if (frames > 256)
        frames = 256;
    float tmp[256];
    memset(s_temp, 0, sizeof s_temp);   // temporary bins live for one block
    for (Effect &e : s_fx) {
        bool mix = e.W(0x10) == 2;
        switch (e.kind) {
        case K_IIR2: {
            float *in = Buf(e.W(0x14), true, vp, spk, gp), *out = Buf(e.W(0x18), false, vp, spk, gp);
            float b0 = Frac(e.W(0x1C)), b1 = Frac(e.W(0x20)), b2 = Frac(e.W(0x24)), a1 = Frac(e.W(0x28)),
                  a2 = Frac(e.W(0x2C));
            for (int i = 0; i < frames; i++) {
                float x = in[i];
                float y = 2.0f * (b0 * x + b1 * e.x1 + b2 * e.x2 + a1 * e.y1 + a2 * e.y2);
                e.x2 = e.x1;
                e.x1 = x;
                e.y2 = e.y1;
                e.y1 = fabsf(y) < 1e-20f ? 0.0f : y;
                tmp[i] = y;
            }
            Out(out, tmp, frames, mix);
            break;
        }
        case K_SPLIT: {
            float *in = Buf(e.W(0x14), true, vp, spk, gp);
            memcpy(tmp, in, sizeof(float) * frames);
            unsigned count = e.W(0x38);
            for (unsigned k = 0; k < count && k < 8; k++)
                Out(Buf(e.W(0x18 + 4 * k), false, vp, spk, gp), tmp, frames, mix, Frac(e.W(0x3C + 4 * k)));
            break;
        }
        case K_RATECONV: {
            float *in = Buf(e.W(0x14), true, vp, spk, gp);
            memcpy(tmp, in, sizeof(float) * frames);
            Out(Buf(e.W(0x18), false, vp, spk, gp), tmp, frames, mix);
            break;
        }
        case K_XTALK:
            for (int k = 0; k < 4; k++) {
                float *in = Buf(e.W(0x14 + 4 * k), true, vp, spk, gp);
                memcpy(tmp, in, sizeof(float) * frames);
                Out(Buf(e.W(0x24 + 4 * k), false, vp, spk, gp), tmp, frames, mix);
            }
            break;
        case K_REVERB: {
            if (!e.reverb || !e.reverb->on)
                break;
            uint32_t i0 = e.W(0x14), i1 = e.W(0x18);
            const float *in0 = Buf(i0, true, vp, spk, gp);
            for (int i = 0; i < frames; i++)
                tmp[i] = in0[i];
            if (i1 != i0) {
                const float *in1 = Buf(i1, true, vp, spk, gp);
                for (int i = 0; i < frames; i++)
                    tmp[i] += in1[i];
            }
            float *outs[4];
            for (int k = 0; k < 4; k++)
                outs[k] = Buf(e.W(0x1C + 4 * k), false, vp, spk, gp);
            e.reverb->Run(tmp, outs, frames);
            break;
        }
        case K_B3FILTER: {
            // the game points the input at the GP bin of the filter's own send (CEngineDsp: (id + 0x60) << 5); the
            // port reads the VP bin of that number, where the engine voices' sends arrive
            uint32_t a = e.W(0x14);
            float *in = a >= 0xC00 && a < 0xC00 + 0x20 * BIN_COUNT ? vp[(a - 0xC00) >> 5]
                                                                    : Buf(a, true, vp, spk, gp);
            float *out = Buf(e.W(0x18), false, vp, spk, gp);
            float f = Frac(e.W(0x1C)), q = 4.0f * Frac(e.W(0x20)), ga = Frac(e.W(0x24)), gb = Frac(e.W(0x28));
            float gin = 8.0f * Frac(e.W(0x2C)), drive = 8.0f * Frac(e.W(0x34)), level = Frac(e.W(0x3C));
            f = f < 0 ? 0 : f > 1.0f ? 1.0f : f;
            q = q < 0.05f ? 0.05f : q > 2.0f ? 2.0f : q;
            // the input gain feeds the driven branch only: the curves switch it between 0 and 4 with the throttle
            // (B3_GPLOG), so on the whole signal it would silence the idling engine
            for (int i = 0; i < frames; i++) {
                float dry = in[i];
                float x = dry * gin;
                if (drive > 0)
                    x = x * (1 + drive) / (1 + drive * fabsf(x));
                e.lp += f * e.bp;
                float hp = x - e.lp - q * e.bp;
                e.bp += f * hp;
                if (fabsf(e.lp) > 8 || fabsf(e.bp) > 8 || e.lp != e.lp || e.bp != e.bp)
                    e.lp = e.bp = 0;   // keep the filter bounded at extreme settings
                tmp[i] = (gb * dry + ga * e.lp) * level;
            }
            Out(out, tmp, frames, mix);
            break;
        }
        default:
            break;
        }
    }
    if (s_gpLog > 0 && ++s_blocks % (OUT_RATE / 256 * 2) == 0)
        Log();
}

} // namespace paudio

// PC port: 3D sound for RenderWare Audio's sounds and voice handles: the listener the game places
// (CB3SoundListener::Update 0x13FB30 through CListenerRef, src/cg1/audio/audioengine.cpp: position +0x30, velocity
// +0x3C, front +0x48, up +0x54, right +0x60 = up x front, dirty bits +0x6C) and DirectSound 3D's model for a
// source at a position with a velocity and a min / max distance:
//   distance gain   (min / d) ^ rolloff for min < d, 1 inside min (DS3D's inverse distance law; the rolloff is
//                   the listener object's, which the game sets to 0.01: the game's own volumes carry the
//                   distance fall-off, the 3D stage adds direction and doppler); muted at and beyond the max
//                   distance, as the original's voices are (RW 0x20BEB0 creates every 3D voice with
//                   DSBCAPS_CTRL3D | DSBCAPS_MUTE3DATMAXDISTANCE, 0x20010); the port fades over the last fifth
//                   of the range instead of stepping (the hardware ramps volume changes);
//   doppler         f' = f * (c + k vl.u) / (c + k vs.u), u = unit vector listener -> source, c = 343.3 m/s,
//                   k = the listener object's doppler factor (1 in a race, 0 in replays), speeds clamped to c / 2;
//   panning         the direction in the listener's frame (right / front) as a constant-power stereo pan, with
//                   sources behind slightly darker in level (the port's output is stereo; the Xbox's HRTF / 5.1
//                   is not modelled).
// The original never computes any of this in RenderWare (no sqrt in 0x1F5000-0x20F9AE): it hands the vectors to
// the DirectSound 3D voices (RwSoundSetVec 0x1FBAE0 -> the hardware voice's parameter table). The port has no
// hardware voices, so the sounds' own fields (RwaSound +0x30 position, +0x3C velocity, +0x7C / +0x80 distances)
// and the voice handles' (RwDspSetPosition 0x20BC00, RwSoundSetVelocity 0x20BC20, RwaVoiceSetMinDistance / RwaVoiceSetMaxDistance) feed it.
// A source whose position is FLT_MIN (the game's "unset", CSoundParams) or with no listener placed yet plays 2D.
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rwaudio.h"

namespace {

struct RwaListener {
    unsigned char pad00[0x30];
    float pos[3];      // +0x30
    float vel[3];      // +0x3C
    float front[3];    // +0x48
    float up[3];       // +0x54
    float right[3];    // +0x60
    unsigned dirty;    // +0x6C bit 0 position, 1 velocity, 2 up, 3 front
    unsigned char pad70[0x400 - 0x70];
};

// The listener settings object (AudioCreateListenerObj; the game keeps it at g_soundMgr+0x530, CurrentListener()):
// +0x64 rolloff factor (flag 0x10 in +0x70; CSoundMgr::InitEngine sets 0.01), +0x68 doppler factor (flag 0x20;
// CB3SoundListener::Reset 0x13FA60: 1 in a race, 0 during replays). The field roles follow DS3DLISTENER's order
// (distance, rolloff, doppler factors) and the values the game writes; RenderWare only forwards them.
struct RwaListenerObj {
    unsigned char pad00[0x60];
    float distanceFactor;   // +0x60
    float rolloff;          // +0x64
    float doppler;          // +0x68
    unsigned pad6c;
    unsigned flags;         // +0x70
    unsigned char pad74[0x400 - 0x74];
};
RwaListenerObj *s_obj;

RwaListener *s_listeners[4];
int s_listenerCount;
unsigned s_placed;   // listeners whose position the game has set (bit per listener)
int s_mode = 2;      // AudioSetListenerMode: 2 one listener, 3 split screen (nearest listener)

inline float Dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

bool Valid(const float *p)
{
    for (int i = 0; i < 3; i++)
        if (p[i] == FLT_MIN || p[i] != p[i] || fabsf(p[i]) > 1e7f)
            return false;
    return true;
}

int s_disabled = -1;   // $B3_AUDIO3D=0 plays everything 2D (for A/B measurements)

} // namespace

bool Rwa3DCompute(const float *pos, const float *vel, float minD, float maxD, Rwa3D *out)
{
    out->gain = 1.0f;
    out->left = 1.0f;
    out->right = 1.0f;
    out->pitch = 1.0f;
    out->distance = 0.0f;
    if (s_disabled < 0) {
        const char *e = getenv("B3_AUDIO3D");
        s_disabled = e && *e == '0';
    }
    if (s_disabled || !pos || !Valid(pos))
        return false;
    // the listener: the only one, or the nearest of the placed ones (split screen)
    RwaListener *l = NULL;
    float best = 0;
    for (int i = 0; i < s_listenerCount; i++) {
        RwaListener *c = s_listeners[i];
        if (!(c->dirty & 1) && !(s_placed & (1u << i)))
            continue;
        s_placed |= 1u << i;
        float d[3] = {pos[0] - c->pos[0], pos[1] - c->pos[1], pos[2] - c->pos[2]};
        float dd = Dot(d, d);
        if (!l || dd < best) {
            l = c;
            best = dd;
        }
        if (s_mode == 2)
            break;
    }
    if (!l)
        return false;
    float d[3] = {pos[0] - l->pos[0], pos[1] - l->pos[1], pos[2] - l->pos[2]};
    float dist = sqrtf(Dot(d, d));
    out->distance = dist;
    if (minD <= 0)
        minD = 1.0f;
    if (maxD < minD)
        maxD = minD;
    float rolloff = s_obj && (s_obj->flags & 0x10) ? s_obj->rolloff : 1.0f;
    float doppler = s_obj && (s_obj->flags & 0x20) ? s_obj->doppler : 1.0f;
    rolloff = rolloff < 0 ? 0 : rolloff > 10 ? 10 : rolloff;
    doppler = doppler < 0 ? 0 : doppler > 10 ? 10 : doppler;
    float dc = dist < minD ? minD : dist > maxD ? maxD : dist;
    out->gain = rolloff == 1.0f ? minD / dc : powf(minD / dc, rolloff);
    // DSBCAPS_MUTE3DATMAXDISTANCE (RW 0x20BEB0): silent at and beyond the max distance; faded out over the last
    // fifth of the range (a step to silence would click; the game's own volumes already fall with distance)
    if (dist >= maxD)
        out->gain = 0.0f;
    else if (dist > maxD * 0.8f)
        out->gain *= (maxD - dist) / (maxD * 0.2f);
    if (dist > 1e-3f) {
        float u[3] = {d[0] / dist, d[1] / dist, d[2] / dist};
        // pan: the direction's components along the listener's right and front axes
        float x = Dot(u, l->right), z = Dot(u, l->front);
        float rl = sqrtf(Dot(l->right, l->right)), fl = sqrtf(Dot(l->front, l->front));
        if (rl > 1e-6f)
            x /= rl;
        if (fl > 1e-6f)
            z /= fl;
        float pan = x < -1 ? -1 : x > 1 ? 1 : x;
        // inside the min distance the source is around the listener: fade the pan in with the distance
        float spread = dist < minD ? dist / minD : 1.0f;
        pan *= spread;
        float a = (pan + 1) * 0.785398f;
        out->left = cosf(a) * 1.41421f;
        out->right = sinf(a) * 1.41421f;
        if (z < 0)
            out->gain *= 1.0f - 0.2f * (-z) * spread;   // behind: a little quieter (no HRTF)
        // doppler
        if (vel && Valid(vel)) {
            const float c = 343.3f;
            float vs = Dot(vel, u), vl = Dot(l->vel, u);
            float lim = c * 0.5f;
            vs = vs < -lim ? -lim : vs > lim ? lim : vs;
            vl = vl < -lim ? -lim : vl > lim ? lim : vl;
            vs *= doppler;
            vl *= doppler;
            // u points listener -> source: vs > 0 = the source moves away, vl > 0 = the listener moves towards it
            out->pitch = (c + vl) / (c + vs);
        }
    }
    return true;
}

float RwaListenerRolloff()
{
    float r = s_obj && (s_obj->flags & 0x10) ? s_obj->rolloff : 1.0f;
    return r < 0 ? 0 : r > 10 ? 10 : r;
}

bool Rwa3DLog()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIO3DLOG") != NULL;
    return on != 0;
}

void Rwa3DListenerPos(float *pos)
{
    pos[0] = pos[1] = pos[2] = 0;
    if (s_listenerCount)
        memcpy(pos, s_listeners[0]->pos, sizeof(float) * 3);
}

extern "C" {

// RW 0x001F7150 AudioCreateListener
// A listener object (the game keeps it in its listener controls, g_listenerCtl 0x411E80 +8, and writes the
// fields above through CListenerRef).
int AudioCreateListener(int, int, int, int)
{
    RwaListener *l = (RwaListener *)calloc(1, sizeof *l);
    l->front[2] = 1.0f;
    l->up[1] = 1.0f;
    l->right[0] = 1.0f;
    if (s_listenerCount < 4)
        s_listeners[s_listenerCount++] = l;
    return (int)(size_t)l;
}

// RW 0x001F7A90 AudioCreateListenerObj
// The listener settings object (rolloff, doppler: RwaListenerObj above).
void *AudioCreateListenerObj(int, int, int)
{
    RwaListenerObj *o = (RwaListenerObj *)calloc(1, sizeof *o);
    o->distanceFactor = 1.0f;
    o->rolloff = 1.0f;
    o->doppler = 1.0f;
    if (!s_obj)
        s_obj = o;
    return o;
}

// RW 0x001F7800 AudioSetListenerMode
// 2 = one listener, 3 = one per player (split screen; each source is heard by its nearest listener).
void AudioSetListenerMode(int mode) { s_mode = mode; }

} // extern "C"

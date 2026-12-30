/* PC version: the original file, with one function wrapped. */
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwalistener.h"

/* port/audio/dsbuffer.cpp */
void PortAudioVoiceWave(LPDIRECTSOUNDBUFFER buffer, const void *wave, const char *name, int stream);
void PortAudioVoicePlace(LPDIRECTSOUNDBUFFER buffer, const float *position, const float *velocity, float minDistance,
                         float maxDistance, float rolloff, float volume, float frequency);

static RwaObject *VoiceEndFrame(RwaObject *object);

#define VoiceEndFrame(object) VoiceEndFrame_original(object)
#include PORT_ORIGINAL_TU
#undef VoiceEndFrame

/* A PC feature beside the original: DirectSound does not know what it plays, and the volume dials (music, announcer) and the voice log have
   to. The original runs unchanged. */
static RwaObject *VoiceEndFrame(RwaObject *object)
{
    RwaVoiceData *voice = &((RwaVoice *)object)->voice;
    RwaObject    *result;

    if (voice->buffer && voice->wave) {
        PortAudioVoiceWave(voice->buffer, voice->wave, voice->wave->id.name, (voice->wave->flags & 0x20) != 0);
    }
    result = VoiceEndFrame_original(object);
    if (voice->buffer && (voice->flags & rwaVOICEFLAG3D) && voice->device->listener) {
        PortAudioVoicePlace(voice->buffer, &voice->ds3d.vPosition.x, &voice->ds3d.vVelocity.x, voice->ds3d.flMinDistance,
                            voice->ds3d.flMaxDistance, voice->distanceVolume, voice->volume, voice->frequency);
    }
    return result;
}

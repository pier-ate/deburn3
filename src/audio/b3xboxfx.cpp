// Loads the program of the sound chip's signal processor and routes its effects (reverb, filters).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include <xtl.h>
#include "audio/soundmgr.h"
#include "audio/dspimage.h"

// FUNCTION: 0x0014a4e0
// Virtual (vtable 0x3AD174 slot 3), this in ECX.
// What the fields of the description and the eleven pairs of route mean stands in audio/dspimage.h.
void CSoundMgr::LoadEffects()
{
    _rwaOpenResult =AudioOpenDevice(0, 1);
    AudioDeviceReset();
    AudioMixerReset();

    CDspImageDesc desc;
    switch (XGetAudioFlags() & 0xFF) {
    case XC_AUDIO_FLAGS_STEREO:
        desc.speakerMode = 1;
        break;
    case XC_AUDIO_FLAGS_MONO:
        desc.speakerMode = 2;
        break;
    case XC_AUDIO_FLAGS_SURROUND:
        desc.speakerMode = 4;
        m_surround = true;
        break;
    }
    desc.f00 = 0x42;
    desc.path = "Sound/DSP/B3XboxFx.bin";
    desc.f08 = 0x10;
    desc.f0c = 0x11;
    desc.f10 = 0;
    desc.f14 = 0x7FC000;
    desc.f1c = 1;
    desc.f20 = 0;
    desc.f24 = 0;
    desc.f28 = 0;
    desc.f2c = 0;
    desc.f30 = 0;
    desc.f34 = 1.0f;
    desc.f38 = 0.5f;
    desc.f3c = 1;
    desc.route[10] = 4;
    desc.route[11] = 0x19;
    desc.route[12] = 5;
    desc.route[13] = 0xD;
    desc.route[14] = 6;
    desc.route[15] = 0xE;
    desc.route[16] = 7;
    desc.route[17] = 0xF;
    desc.route[18] = 8;
    desc.route[19] = 0x10;
    desc.route[20] = 0xE;
    desc.route[0] = 9;
    desc.route[1] = 0x13;
    desc.route[2] = 0xA;
    desc.route[3] = 0x14;
    desc.route[4] = 0xB;
    desc.route[5] = 0x15;
    desc.route[6] = 0xC;
    desc.route[7] = 0x16;
    desc.route[8] = 0xD;
    desc.route[9] = 0x17;
    desc.route[21] = 0x18;
    m_effects = AudioLoadDspImage(0, &desc, 2, 0, 0);
    m_effectsOn = true;
}

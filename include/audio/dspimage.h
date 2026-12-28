// The descriptor of the DSP's effect program, passed to 0x209FF0 by CSoundMgr::LoadEffects (0x14A4E0), 0x98 bytes
// built on the stack. Field meanings are unknown apart from the path and the speakers;
// the integer pairs from +0x40 look like effect-to-mixbin routing.
#ifndef AUDIO_DSPIMAGE_H
#define AUDIO_DSPIMAGE_H

// Which effect program the sound chip gets (echo and filters) and for which speakers. Needed only while it is loaded.
struct CDspImageDesc
{
    int         f00;                    // +0x00 0x42
    const char *path;                   // +0x04 "Sound/DSP/B3XboxFx.bin"
    int         f08, f0c;               // +0x08 0x10, 0x11
    int         f10;                    // +0x10 0
    int         f14;                    // +0x14 0x7FC000
    int         speakerMode;               // +0x18 a mode, not their number: 1 stereo, 2 mono, 4 surround (b3xboxfx.cpp)
    int         f1c;                    // +0x1C 1
    int         f20, f24, f28, f2c, f30;    // +0x20 0
    float       f34;                    // +0x34 1.0
    float       f38;                    // +0x38 0.5
    int         f3c;                    // +0x3C 1
    int         route[22];              // +0x40..+0x94
};

#endif

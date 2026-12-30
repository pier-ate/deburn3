// With what CSoundMgr::LoadEffects (0x14A4E0) has RenderWare Audio open the sound chip: which effect program its signal processor
// gets, how much memory there is for sounds, and for which speakers. The library calls it RwaDeviceParams
// (renderware/audio/rwavoice.h), where all members have their names; the same names stand behind the members here.
#ifndef AUDIO_DSPIMAGE_H
#define AUDIO_DSPIMAGE_H

// 0x98 bytes, needed only while AudioLoadDspImage (0x209FF0) runs.
struct CDspImageDesc
{
    int         f00;                    // +0x00 maxVoices: 0x42
    const char *path;                   // +0x04 effectsFile: "Sound/DSP/B3XboxFx.bin"
    int         f08, f0c;               // +0x08 i3dl2Index, crosstalkIndex: the numbers of the reverb and the crosstalk effect in it, 0x10 and 0x11
    int         f10;                    // +0x10 memory: 0, the library allocates it
    int         f14;                    // +0x14 memorySize: 0x7FC000
    int         speakerMode;               // +0x18 speakers, a mode and not their number: 1 stereo, 2 mono, 4 surround (b3xboxfx.cpp)
    int         f1c;                    // +0x1C reverb: 1
    int         f20, f24, f28, f2c, f30;    // +0x20 mixBins3DReverb to mixBins51: 0, the library's own
    float       f34;                    // +0x34 headroom3D: 1.0
    float       f38;                    // +0x38 headroom2D: 0.5
    int         f3c;                    // +0x3C encodedPan: 1
    int         route[22];              // +0x40 eleven pairs, an effect of the program and the mix bin that leads to it: five that copy a
                                        //       bin to a speaker, five that do so with the other sign, one for the low frequencies
};

#endif

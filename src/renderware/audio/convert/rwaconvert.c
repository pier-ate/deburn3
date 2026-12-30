/*
 * RenderWare Audio, convert: sample data from one wave format to another, in up to four steps, and the converters for the steps.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwaconvert.h"

/* memory that a conversion takes and gives back */
#define rwaCONVERTHINT (rwMEMHINTDUR_FUNCTION | rwaID_WAVE)

/* ---- formats ---------------------------------------------------------------------------------------------------------------------- */

#define rwaFREQUENCYANY 0xFFFFFFFF

// GLOBAL: 0x0036E3AC
const RwaWaveFormatRange rwaFormatsUInt8Mono = {&rwaUUIDCodecPCM, 8, 1, {0}, 1, rwaFREQUENCYANY, 1};
// GLOBAL: 0x0036E3C0
const RwaWaveFormatRange rwaFormatsInt8Mono = {&rwaUUIDCodecPCM, 8, 1, {0}, 1, rwaFREQUENCYANY, 0};
// GLOBAL: 0x0036E3D4
const RwaWaveFormatRange rwaFormatsUInt8Stereo = {&rwaUUIDCodecPCM, 8, 2, {0}, 1, rwaFREQUENCYANY, 1};
// GLOBAL: 0x0036E3E8
const RwaWaveFormatRange rwaFormatsInt8Stereo = {&rwaUUIDCodecPCM, 8, 2, {0}, 1, rwaFREQUENCYANY, 0};
// GLOBAL: 0x0036E3FC
const RwaWaveFormatRange rwaFormatsUInt16Mono = {&rwaUUIDCodecPCM, 16, 1, {0}, 1, rwaFREQUENCYANY, 1};
// GLOBAL: 0x0036E410
const RwaWaveFormatRange rwaFormatsInt16Mono = {&rwaUUIDCodecPCM, 16, 1, {0}, 1, rwaFREQUENCYANY, 0};
// GLOBAL: 0x0036E424
const RwaWaveFormatRange rwaFormatsUInt16Stereo = {&rwaUUIDCodecPCM, 16, 2, {0}, 1, rwaFREQUENCYANY, 1};
// GLOBAL: 0x0036E438
const RwaWaveFormatRange rwaFormatsInt16Stereo = {&rwaUUIDCodecPCM, 16, 2, {0}, 1, rwaFREQUENCYANY, 0};
// GLOBAL: 0x0036E44C
const RwaWaveFormatRange rwaFormatsInt16Quad = {&rwaUUIDCodecPCM, 16, 4, {0}, 1, rwaFREQUENCYANY, 0};
// GLOBAL: 0x0036E460
const RwaWaveFormatRange rwaFormatsInt16Six = {&rwaUUIDCodecPCM, 16, 6, {0}, 1, rwaFREQUENCYANY, 0};
// GLOBAL: 0x0036E474
const RwaWaveFormatRange rwaFormatsFloatMono = {&rwaUUIDCodecFloat, 32, 1, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E488
const RwaWaveFormatRange rwaFormatsVAGMono = {&rwaUUIDCodecVAG, 4, 1, {0}, 1, 192000, 2};
// GLOBAL: 0x0036E49C
const RwaWaveFormatRange rwaFormatsVAGStereo = {&rwaUUIDCodecVAG, 4, 2, {0}, 1, 192000, 2};
// GLOBAL: 0x0036E4B0
const RwaWaveFormatRange rwaFormatsXboxADPCMMono = {&rwaUUIDCodecXboxADPCM, 4, 1, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E4C4
const RwaWaveFormatRange rwaFormatsXboxADPCMStereo = {&rwaUUIDCodecXboxADPCM, 4, 2, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E4D8
const RwaWaveFormatRange rwaFormatsXboxADPCMQuad = {&rwaUUIDCodecXboxADPCM, 4, 4, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E4EC
const RwaWaveFormatRange rwaFormatsXboxADPCMSix = {&rwaUUIDCodecXboxADPCM, 4, 6, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E500
const RwaWaveFormatRange rwaFormatsAC3 = {&rwaUUIDCodecAC3, 16, 1, {0}, 32000, 48000, 2};
// GLOBAL: 0x0036E514
const RwaWaveFormatRange rwaFormatsGameCubeADPCMMono = {&rwaUUIDCodecGameCubeADPCM, 4, 1, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E528
const RwaWaveFormatRange rwaFormatsGameCubeADPCMStereo = {&rwaUUIDCodecGameCubeADPCM, 4, 2, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E53C
const RwaWaveFormatRange rwaFormatsMP3Mono = {&rwaUUIDCodecMP3, 16, 1, {0}, 16000, 48000, 6};
// GLOBAL: 0x0036E550
const RwaWaveFormatRange rwaFormatsMP3Stereo = {&rwaUUIDCodecMP3, 16, 2, {0}, 16000, 48000, 6};
// GLOBAL: 0x0036E564
const RwaWaveFormatRange rwaFormatsAC3Six = {&rwaUUIDCodecAC3, 16, 6, {0}, 32000, 48000, 6};
// GLOBAL: 0x0036E578
const RwaWaveFormatRange rwaFormatsWMAMono = {&rwaUUIDCodecWMA, 16, 1, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E58C
const RwaWaveFormatRange rwaFormatsWMAStereo = {&rwaUUIDCodecWMA, 16, 2, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E5A0
const RwaWaveFormatRange rwaFormatsIMAADPCMMono = {&rwaUUIDCodecIMAADPCM, 4, 1, {0}, 1, rwaFREQUENCYANY, 2};
// GLOBAL: 0x0036E5B4
const RwaWaveFormatRange rwaFormatsIMAADPCMStereo = {&rwaUUIDCodecIMAADPCM, 4, 2, {0}, 1, rwaFREQUENCYANY, 2};

/* ---- converters ------------------------------------------------------------------------------------------------------------------- */

// EXTERN: 0x00205000
static RwUInt32 ConvertChannels(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                RwUInt32 *targetPosition);
// EXTERN: 0x002051F0
static RwUInt32 ConvertSampleRate(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                  RwUInt32 *targetPosition);
// EXTERN: 0x00205960
static RwUInt32 ConvertFloat(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                             RwUInt32 *targetPosition);
// EXTERN: 0x00205AD0
static RwUInt32 ConvertDepthAndRate(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                    RwUInt32 *targetPosition);
// EXTERN: 0x00207080
static RwUInt32 ConvertVAGToGameCube(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                     RwUInt32 *targetPosition);
// EXTERN: 0x00207110
static RwUInt32 ConvertGameCube(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                RwUInt32 *targetPosition);
// EXTERN: 0x00207430
static RwUInt32 ConvertVAG(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                           RwUInt32 *targetPosition);
// EXTERN: 0x00207A40
static RwUInt32 ConvertIMA(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                           RwUInt32 *targetPosition);

/* ---- tables of the codecs. Every pair of numbers is a filter: the weights of the last sample and of the one before -------------------- */

/* what the VAG encoder takes off; the decoder's table below has the same numbers times 65536 with the other sign */
// GLOBAL: 0x003C29C8
static RwReal vagFilters[5][2] = {
    {0.0f, 0.0f}, {-0.9375f, 0.0f}, {-1.796875f, 0.8125f}, {-1.53125f, 0.859375f}, {-1.90625f, 0.9375f},
};
// GLOBAL: 0x003C29F0
static RwInt32 vagDecodeFilters[5][2] = {
    {0, 0}, {0xF000, 0}, {0x1CC00, -0xD000}, {0x18800, -0xDC00}, {0x1E800, -0xF000},
};
/* GameCube: this library always uses these eight (the first five are VAG's), where Nintendo's own encoder finds the best ones for each sound */
// GLOBAL: 0x003C2A18
static RwReal gameCubeFilters[8][2] = {
    {0.0f, 0.0f},        {0.9375f, 0.0f},           {1.796875f, -0.8125f},       {1.53125f, -0.859375f},
    {1.90625f, -0.9375f}, {1.28515625f, -0.828125f}, {1.94140625f, -0.9609375f}, {1.73828125f, -0.7578125f},
};
/* IMA ADPCM's two standard tables */
// GLOBAL: 0x003C2A58
static RwInt16 imaIndexSteps[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
// GLOBAL: 0x003C2A78
static RwInt16 imaSteps[89] = {
    7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,    31,    34,    37,
    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,   130,   143,   157,   173,   190,   209,
    230,   253,   279,   307,   337,   371,   408,   449,   494,   544,   598,   658,   724,   796,   876,   963,   1060,  1166,
    1282,  1411,  1552,  1707,  1878,  2066,  2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,
    7132,  7845,  8630,  9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};

// GLOBAL: 0x0036E5C8
static const RwaConverterInfo infoVAGMonoToGameCubeMono = {&rwaFormatsVAGMono, &rwaFormatsGameCubeADPCMMono, 0};
// GLOBAL: 0x0036E5D4
static const RwaConverterInfo infoUInt8Mono = {&rwaFormatsUInt8Mono, &rwaFormatsUInt8Mono, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E5E0
static const RwaConverterInfo infoUInt8MonoToInt8Mono = {&rwaFormatsUInt8Mono, &rwaFormatsInt8Mono, 0};
// GLOBAL: 0x0036E5EC
static const RwaConverterInfo infoUInt8MonoToUInt16Mono = {&rwaFormatsUInt8Mono, &rwaFormatsUInt16Mono, 0};
// GLOBAL: 0x0036E5F8
static const RwaConverterInfo infoUInt8MonoToInt16Mono = {&rwaFormatsUInt8Mono, &rwaFormatsInt16Mono, 0};
// GLOBAL: 0x0036E604
static const RwaConverterInfo infoUInt8MonoToUInt8Stereo = {&rwaFormatsUInt8Mono, &rwaFormatsUInt8Stereo, 0};
// GLOBAL: 0x0036E610
static const RwaConverterInfo infoUInt8StereoToUInt8Mono = {&rwaFormatsUInt8Stereo, &rwaFormatsUInt8Mono, 0};
// GLOBAL: 0x0036E61C
static const RwaConverterInfo infoUInt8Stereo = {&rwaFormatsUInt8Stereo, &rwaFormatsUInt8Stereo, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E628
static const RwaConverterInfo infoInt8Mono = {&rwaFormatsInt8Mono, &rwaFormatsInt8Mono, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E634
static const RwaConverterInfo infoInt8MonoToUInt8Mono = {&rwaFormatsInt8Mono, &rwaFormatsUInt8Mono, 0};
// GLOBAL: 0x0036E640
static const RwaConverterInfo infoInt8MonoToInt16Mono = {&rwaFormatsInt8Mono, &rwaFormatsInt16Mono, 0};
// GLOBAL: 0x0036E64C
static const RwaConverterInfo infoInt8MonoToUInt16Mono = {&rwaFormatsInt8Mono, &rwaFormatsUInt16Mono, 0};
// GLOBAL: 0x0036E658
static const RwaConverterInfo infoInt8MonoToInt8Stereo = {&rwaFormatsInt8Mono, &rwaFormatsInt8Stereo, 0};
// GLOBAL: 0x0036E664
static const RwaConverterInfo infoInt8StereoToInt8Mono = {&rwaFormatsInt8Stereo, &rwaFormatsInt8Mono, 0};
// GLOBAL: 0x0036E670
static const RwaConverterInfo infoInt8Stereo = {&rwaFormatsInt8Stereo, &rwaFormatsInt8Stereo, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E67C
static const RwaConverterInfo infoUInt16Mono = {&rwaFormatsUInt16Mono, &rwaFormatsUInt16Mono, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E688
static const RwaConverterInfo infoUInt16MonoToInt16Mono = {&rwaFormatsUInt16Mono, &rwaFormatsInt16Mono, 0};
// GLOBAL: 0x0036E694
static const RwaConverterInfo infoUInt16MonoToUInt8Mono = {&rwaFormatsUInt16Mono, &rwaFormatsUInt8Mono, 0};
// GLOBAL: 0x0036E6A0
static const RwaConverterInfo infoUInt16MonoToInt8Mono = {&rwaFormatsUInt16Mono, &rwaFormatsInt8Mono, 0};
// GLOBAL: 0x0036E6AC
static const RwaConverterInfo infoUInt16MonoToUInt16Stereo = {&rwaFormatsUInt16Mono, &rwaFormatsUInt16Stereo, 0};
// GLOBAL: 0x0036E6B8
static const RwaConverterInfo infoUInt16StereoToUInt16Mono = {&rwaFormatsUInt16Stereo, &rwaFormatsUInt16Mono, 0};
// GLOBAL: 0x0036E6C4
static const RwaConverterInfo infoUInt16Stereo = {&rwaFormatsUInt16Stereo, &rwaFormatsUInt16Stereo, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E6D0
static const RwaConverterInfo infoInt16Mono = {&rwaFormatsInt16Mono, &rwaFormatsInt16Mono, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E6DC
static const RwaConverterInfo infoInt16MonoToUInt16Mono = {&rwaFormatsInt16Mono, &rwaFormatsUInt16Mono, 0};
// GLOBAL: 0x0036E6E8
static const RwaConverterInfo infoInt16MonoToInt8Mono = {&rwaFormatsInt16Mono, &rwaFormatsInt8Mono, 0};
// GLOBAL: 0x0036E6F4
static const RwaConverterInfo infoInt16MonoToUInt8Mono = {&rwaFormatsInt16Mono, &rwaFormatsUInt8Mono, 0};
// GLOBAL: 0x0036E700
static const RwaConverterInfo infoInt16MonoToFloatMono = {&rwaFormatsInt16Mono, &rwaFormatsFloatMono, 0};
// GLOBAL: 0x0036E70C
static const RwaConverterInfo infoFloatMonoToInt16Mono = {&rwaFormatsFloatMono, &rwaFormatsInt16Mono, 0};
// GLOBAL: 0x0036E718
static const RwaConverterInfo infoInt16MonoToVAGMono = {&rwaFormatsInt16Mono, &rwaFormatsVAGMono, 0};
// GLOBAL: 0x0036E724
static const RwaConverterInfo infoVAGMonoToInt16Mono = {&rwaFormatsVAGMono, &rwaFormatsInt16Mono, 0};
// GLOBAL: 0x0036E730
static const RwaConverterInfo infoVAGMono = {&rwaFormatsVAGMono, &rwaFormatsVAGMono, 0};
// GLOBAL: 0x0036E73C
static const RwaConverterInfo infoInt16MonoToInt16Stereo = {&rwaFormatsInt16Mono, &rwaFormatsInt16Stereo, 0};
// GLOBAL: 0x0036E748
static const RwaConverterInfo infoInt16StereoToInt16Mono = {&rwaFormatsInt16Stereo, &rwaFormatsInt16Mono, 0};
// GLOBAL: 0x0036E754
static const RwaConverterInfo infoInt16Stereo = {&rwaFormatsInt16Stereo, &rwaFormatsInt16Stereo, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E760
static const RwaConverterInfo infoInt16StereoToVAGStereo = {&rwaFormatsInt16Stereo, &rwaFormatsVAGStereo, 0};
// GLOBAL: 0x0036E76C
static const RwaConverterInfo infoInt16MonoToGameCubeMono = {&rwaFormatsInt16Mono, &rwaFormatsGameCubeADPCMMono, 0};
// GLOBAL: 0x0036E778
static const RwaConverterInfo infoGameCubeMonoToInt16Mono = {&rwaFormatsGameCubeADPCMMono, &rwaFormatsInt16Mono, 0};
// GLOBAL: 0x0036E784
static const RwaConverterInfo infoInt16StereoToGameCubeStereo = {&rwaFormatsInt16Stereo, &rwaFormatsGameCubeADPCMStereo, 0};
// GLOBAL: 0x0036E790
static const RwaConverterInfo infoInt16MonoToXboxMono = {&rwaFormatsInt16Mono, &rwaFormatsXboxADPCMMono, 0};
// GLOBAL: 0x0036E79C
static const RwaConverterInfo infoInt16StereoToXboxStereo = {&rwaFormatsInt16Stereo, &rwaFormatsXboxADPCMStereo, 0};
// GLOBAL: 0x0036E7A8
static const RwaConverterInfo infoXboxMonoToInt16Mono = {&rwaFormatsXboxADPCMMono, &rwaFormatsInt16Mono, 0};
// GLOBAL: 0x0036E7B4
static const RwaConverterInfo infoXboxStereoToInt16Stereo = {&rwaFormatsXboxADPCMStereo, &rwaFormatsInt16Stereo, 0};
// GLOBAL: 0x0036E7C0
static const RwaConverterInfo infoXboxMono = {&rwaFormatsXboxADPCMMono, &rwaFormatsXboxADPCMMono, 0};
// GLOBAL: 0x0036E7CC
static const RwaConverterInfo infoInt16QuadToXboxQuad = {&rwaFormatsInt16Quad, &rwaFormatsXboxADPCMQuad, 0};
// GLOBAL: 0x0036E7D8
static const RwaConverterInfo infoInt16SixToXboxSix = {&rwaFormatsInt16Six, &rwaFormatsXboxADPCMSix, 0};
// GLOBAL: 0x0036E7E4
static const RwaConverterInfo infoInt16Quad = {&rwaFormatsInt16Quad, &rwaFormatsInt16Quad, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E7F0
static const RwaConverterInfo infoInt16Six = {&rwaFormatsInt16Six, &rwaFormatsInt16Six, rwaCONVERTERFLAGRESAMPLES};
// GLOBAL: 0x0036E7FC
static const RwaConverterInfo infoInt16MonoToIMAMono = {&rwaFormatsInt16Mono, &rwaFormatsIMAADPCMMono, 0};
// GLOBAL: 0x0036E808
static const RwaConverterInfo infoInt16StereoToIMAStereo = {&rwaFormatsInt16Stereo, &rwaFormatsIMAADPCMStereo, 0};
// GLOBAL: 0x0036E814
static const RwaConverterInfo infoIMAMonoToInt16Mono = {&rwaFormatsIMAADPCMMono, &rwaFormatsInt16Mono, 0};
// GLOBAL: 0x0036E820
static const RwaConverterInfo infoIMAStereoToInt16Stereo = {&rwaFormatsIMAADPCMStereo, &rwaFormatsInt16Stereo, 0};

// GLOBAL: 0x003C2B30
static RwaConverter converters[] = {
    {&infoVAGMonoToGameCubeMono, ConvertVAGToGameCube},
    {&infoUInt8Mono, ConvertSampleRate},
    {&infoUInt8MonoToInt8Mono, ConvertDepthAndRate},
    {&infoUInt8MonoToUInt16Mono, ConvertDepthAndRate},
    {&infoUInt8MonoToInt16Mono, ConvertDepthAndRate},
    {&infoUInt8MonoToUInt8Stereo, ConvertChannels},
    {&infoUInt8StereoToUInt8Mono, ConvertChannels},
    {&infoUInt8Stereo, ConvertSampleRate},
    {&infoInt8Mono, ConvertSampleRate},
    {&infoInt8MonoToUInt8Mono, ConvertDepthAndRate},
    {&infoInt8MonoToInt16Mono, ConvertDepthAndRate},
    {&infoInt8MonoToUInt16Mono, ConvertDepthAndRate},
    {&infoInt8MonoToInt8Stereo, ConvertChannels},
    {&infoInt8StereoToInt8Mono, ConvertChannels},
    {&infoInt8Stereo, ConvertSampleRate},
    {&infoUInt16Mono, ConvertSampleRate},
    {&infoUInt16MonoToInt16Mono, ConvertDepthAndRate},
    {&infoUInt16MonoToUInt8Mono, ConvertDepthAndRate},
    {&infoUInt16MonoToInt8Mono, ConvertDepthAndRate},
    {&infoUInt16MonoToUInt16Stereo, ConvertChannels},
    {&infoUInt16StereoToUInt16Mono, ConvertChannels},
    {&infoUInt16Stereo, ConvertSampleRate},
    {&infoInt16Mono, ConvertSampleRate},
    {&infoInt16MonoToUInt16Mono, ConvertDepthAndRate},
    {&infoInt16MonoToInt8Mono, ConvertDepthAndRate},
    {&infoInt16MonoToUInt8Mono, ConvertDepthAndRate},
    {&infoInt16MonoToFloatMono, ConvertFloat},
    {&infoFloatMonoToInt16Mono, ConvertFloat},
    {&infoInt16MonoToVAGMono, ConvertVAG},
    {&infoVAGMonoToInt16Mono, ConvertVAG},
    {&infoVAGMono, ConvertVAG},
    {&infoInt16MonoToInt16Stereo, ConvertChannels},
    {&infoInt16StereoToInt16Mono, ConvertChannels},
    {&infoInt16Stereo, ConvertSampleRate},
    {&infoInt16StereoToVAGStereo, ConvertVAG},
    {&infoInt16MonoToGameCubeMono, ConvertGameCube},
    {&infoGameCubeMonoToInt16Mono, ConvertGameCube},
    {&infoInt16StereoToGameCubeStereo, ConvertGameCube},
    {&infoInt16Quad, ConvertSampleRate},
    {&infoInt16Six, ConvertSampleRate},
    {&infoInt16MonoToXboxMono, ConvertIMA},
    {&infoInt16StereoToXboxStereo, ConvertIMA},
    {&infoXboxMonoToInt16Mono, ConvertIMA},
    {&infoXboxStereoToInt16Stereo, ConvertIMA},
    {&infoXboxMono, ConvertIMA},
    {&infoInt16QuadToXboxQuad, ConvertIMA},
    {&infoInt16SixToXboxSix, ConvertIMA},
    {&infoInt16MonoToIMAMono, ConvertIMA},
    {&infoInt16StereoToIMAStereo, ConvertIMA},
    {&infoIMAMonoToInt16Mono, ConvertIMA},
    {&infoIMAStereoToInt16Stereo, ConvertIMA},
};
#define NUMCONVERTERS (sizeof(converters) / sizeof(converters[0]))

/* ---- the way from one format to another -------------------------------------------------------------------------------------------- */

#define MAXSTEPS 4

/* the ways found last */
typedef struct FoundSteps {
    RwaWaveFormat       from;               /* +0x00 */
    RwaWaveFormat       to;                 /* +0x1C */
    RwUInt32            numSteps;           /* +0x38, 0 = not used */
    const RwaConverter *steps[MAXSTEPS];    /* +0x3C */
} FoundSteps;                               /* 0x4C */

// GLOBAL: 0x0041C648
static FoundSteps found[5] = {0};
// GLOBAL: 0x0041C7C4
static RwUInt32 nextFound = 0;

// FUNCTION: 0x00204720
RwUInt32 _rwaConvertFindSteps(const RwaWaveFormatRange *from, RwUInt32 fromRate, const RwaWaveFormatRange *to, RwUInt32 toRate,
                              const RwaConverter **steps, const RwaConverter **work, RwUInt32 maxSteps, RwUInt32 numSteps, RwUInt32 best)
{
    RwUInt32 i;

    if (numSteps == maxSteps) {
        return 0;
    }
    if (!numSteps) {
        RwaWaveFormat fromFormat;
        RwaWaveFormat toFormat;

        _rwaWaveFormatFromRange(from, &fromFormat, TRUE);
        fromFormat.sampleRate = fromRate;
        _rwaWaveFormatFromRange(to, &toFormat, TRUE);
        toFormat.sampleRate = toRate;
        for (i = 0; i < sizeof(found) / sizeof(found[0]); i++) {
            FoundSteps    *entry = &found[i];
            RwaWaveFormat *entryTo = &entry->to;

            if (entry->numSteps && RwaWaveFormatEquals(&fromFormat, &entry->from) && RwaWaveFormatEquals(&toFormat, entryTo)) {
                RwUInt32 k;

                for (k = 0; k < entry->numSteps; k++) {
                    steps[k] = entry->steps[k];
                }
                return entry->numSteps;
            }
        }
        for (i = 0; i < NUMCONVERTERS; i++) {
            if (from == converters[i].info->from && to == converters[i].info->to
                && (fromRate == toRate || (converters[i].info->flags & rwaCONVERTERFLAGRESAMPLES))) {
                steps[0] = &converters[i];
                return 1;
            }
        }
    }
    for (i = 0; i < NUMCONVERTERS; i++) {
        const RwaConverter *converter = &converters[i];

        if (from == converter->info->from) {
            RwUInt32 k;
            RwUInt32 length;
            RwUInt32 rate;

            for (k = 0; k < numSteps; k++) {
                if (work[k] == converter) {
                    goto next;
                }
            }
            if (to == converter->info->to && (fromRate == toRate || (converter->info->flags & rwaCONVERTERFLAGRESAMPLES))) {
                work[numSteps] = &converters[i];
                memcpy((void *)steps, (void *)work, (numSteps + 1) * sizeof(work[0]));
                if (!numSteps) {
                    return 1;
                }
                return numSteps;
            }
            rate = fromRate;
            work[numSteps] = converter;
            if (numSteps == best) {
                return 0;
            }
            numSteps++;
            if (converter->info->flags & rwaCONVERTERFLAGRESAMPLES) {
                rate = toRate;
            }
            length = _rwaConvertFindSteps(converter->info->to, rate, to, toRate, steps, work, maxSteps, numSteps, best);
            numSteps--;
            if (length > 0) {
                best = length;
            }
        }
    next:;
    }
    if (best == (RwUInt32)-1) {
        return 0;
    }
    if (!numSteps) {
        FoundSteps *entry;

        best++;
        /* as a statement of its own the assignment puts the address in front of the push of TRUE */
        _rwaWaveFormatFromRange(from, &(entry = &found[nextFound])->from, TRUE);
        _rwaWaveFormatFromRange(to, &entry->to, TRUE);
        entry->from.sampleRate = fromRate;
        entry->numSteps = best;
        entry->to.sampleRate = toRate;
        for (i = 0; i < best; i++) {
            entry->steps[i] = steps[i];
        }
        nextFound++;
        if (nextFound == sizeof(found) / sizeof(found[0])) {
            nextFound = 0;
        }
    }
    return best;
}

/* the range of the first converter that takes format */
static __forceinline const RwaWaveFormatRange *FindSourceRange(const RwaWaveFormat *format)
{
    RwUInt32 i;

    for (i = 0; i < NUMCONVERTERS; i++) {
        if (RwaWaveFormatIsInRange(converters[i].info->from, format)) {
            return converters[i].info->from;
        }
    }
    return NULL;
}

/* the range of the first converter that gives format */
static __forceinline const RwaWaveFormatRange *FindTargetRange(const RwaWaveFormat *format)
{
    RwUInt32 i;

    for (i = 0; i < NUMCONVERTERS; i++) {
        if (RwaWaveFormatIsInRange(converters[i].info->to, format)) {
            return converters[i].info->to;
        }
    }
    return NULL;
}

#define FINDSTEPS(numSteps, format, target, steps)                                                                          \
    {                                                                                                                       \
        const RwaConverter       *work[MAXSTEPS];                                                                           \
        const RwaWaveFormatRange *from = FindSourceRange(format);                                                           \
        const RwaWaveFormatRange *to = FindTargetRange(target);                                                             \
                                                                                                                            \
        numSteps = _rwaConvertFindSteps(from, (format)->sampleRate, to, (target)->sampleRate, steps, work, MAXSTEPS, 0,     \
                                        (RwUInt32)-1);                                                                      \
    }

// FUNCTION: 0x002049D0
RwUInt32 _rwaConvertGetSizeAndOffset(RwaWaveFormat *format, void *data, RwaWaveFormat *target, RwUInt32 position, RwUInt32 *targetPosition)
{
    const RwaConverter *steps[MAXSTEPS];
    RwUInt32            numSteps;

    if (RwaWaveFormatEquals(format, target)) {
        if (targetPosition) {
            *targetPosition = position;
        }
        return format->dataSize;
    }
    FINDSTEPS(numSteps, format, target, steps);
    {
        RwaWaveFormat source = *format;
        RwaWaveFormat step;
        RwUInt32      stepPosition;
        RwUInt32      k;

        for (k = 0; k < numSteps; k++) {
            _rwaWaveFormatFromRange(steps[k]->info->to, &step, TRUE);
            if (steps[k]->info->flags & rwaCONVERTERFLAGRESAMPLES) {
                step.sampleRate = target->sampleRate;
            } else {
                step.sampleRate = source.sampleRate;
            }
            step.dataSize = steps[k]->convert(&source, data, position, &step, NULL, &stepPosition);
            if (!step.dataSize) {
                return 0;
            }
            position = stepPosition;
            source = step;
        }
        if (targetPosition) {
            *targetPosition = stepPosition;
        }
        return step.dataSize;
    }
}

// FUNCTION: 0x00204B60
RwUInt32 _rwaConvertGetOffset(RwaWaveFormat *format, void *data, RwUInt32 offset, RwaWaveFormat *target)
{
    RwUInt32 targetOffset;

    _rwaConvertGetSizeAndOffset(format, data, target, offset, &targetOffset);
    return targetOffset;
}

// FUNCTION: 0x00204B90
RwUInt32 _rwaConvertGetSize(RwaWaveFormat *format, void *data, RwaWaveFormat *target)
{
    return _rwaConvertGetSizeAndOffset(format, data, target, 0, NULL);
}

// FUNCTION: 0x00204BB0
RwUInt32 _rwaConvert(RwaWaveFormat *format, void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData)
{
    const RwaConverter *steps[MAXSTEPS];
    void               *sourceData;
    void               *result;
    RwUInt32            numSteps;

    if (RwaWaveFormatEquals(format, target)) {
        memcpy(targetData, data, format->dataSize);
        return format->dataSize;
    }
    FINDSTEPS(numSteps, format, target, steps);
    result = NULL;
    {
        RwaWaveFormat source = *format;
        RwaWaveFormat step;
        RwUInt32      stepPosition;
        RwUInt32      k;
        RwUInt32      size;
        RwUInt32      sourceMax;
        RwUInt32      resultMax = 0;

        RwaWaveFormatInitialize(&step);
        sourceData = RwaCalloc(format->dataSize, 1, rwaCONVERTHINT);
        if (!sourceData) {
            return 0;
        }
        sourceMax = format->dataSize;
        memcpy(sourceData, data, sourceMax);
        for (k = 0; k < numSteps; k++) {
            RwBool   ownsExtra = TRUE;
            void    *swapData;
            RwUInt32 swapMax;

            _rwaWaveFormatFromRange(steps[k]->info->to, &step, TRUE);
            if (steps[k]->info->flags & rwaCONVERTERFLAGRESAMPLES) {
                step.sampleRate = target->sampleRate;
            } else {
                step.sampleRate = source.sampleRate;
            }
            step.dataSize = steps[k]->convert(&source, data, position, &step, NULL, &stepPosition);
            if (step.dataSize > resultMax) {
                if (result) {
                    RwaFree(result);
                }
                result = RwaCalloc(step.dataSize, 1, rwaCONVERTHINT);
                if (!result) {
                    goto failed;
                }
                resultMax = step.dataSize;
            }
            step.extra = target->extra;
            step.extraSize = target->extraSize;
            if (step.extra) {
                ownsExtra = FALSE;
            }
            size = step.dataSize;
            if (size != steps[k]->convert(&source, sourceData, 0, &step, result, NULL)) {
                if (result) {
                    RwaFree(result);
                }
                goto failed;
            }
            if (k == numSteps - 1) {
                target->extra = step.extra;
                target->extraSize = step.extraSize;
            } else if (ownsExtra) {
                RwaWaveFormatDestroy(&step);
            }
            position = stepPosition;
            source = step;
            swapData = sourceData;
            sourceData = result;
            result = swapData;
            swapMax = sourceMax;
            sourceMax = resultMax;
            resultMax = swapMax;
        }
        size = step.dataSize;
        memcpy(targetData, sourceData, size);
        RwaFree(sourceData);
        RwaFree(result);
        return size;
    }

failed:
    if (sourceData) {
        RwaFree(sourceData);
    }
    return 0;
}

/* ---- PCM: channels, sample rate, depth and sign ------------------------------------------------------------------------------------- */

/* bytes of format's data with target's channels, depth and rate */
// FUNCTION: 0x00204EF0
static RwUInt32 GetTargetSize(const RwaWaveFormat *format, const RwaWaveFormat *target)
{
    RwUInt32 sampleSize = target->bitDepth >> 3;
    RwReal   size;

    size = (RwReal)(((RwUInt32)(((RwReal)target->numChannels / format->numChannels) * ((RwReal)target->bitDepth / format->bitDepth)
                                * ((RwReal)target->sampleRate / format->sampleRate) * format->dataSize)
                     + sampleSize - 1)
                    & ~(sampleSize - 1));
    return (RwUInt32)size;
}

/* where position stands in target */
// FUNCTION: 0x00204F90
static RwUInt32 GetTargetPosition(const RwaWaveFormat *format, const RwaWaveFormat *target, RwUInt32 position)
{
    RwUInt32 sampleSize = target->bitDepth >> 3;

    position = (RwUInt32)(position * ((RwReal)GetTargetSize(format, target) / (RwReal)format->dataSize));
    if (position & (sampleSize - 1)) {
        position = (position - (sampleSize >> 1)) / sampleSize * sampleSize;
    }
    return position;
}

/* the mean of the two samples of a pair */
#define MIXSTEREO(type, wideType)                               \
    {                                                           \
        const type *from = (const type *)data;                  \
        type       *to = (type *)targetData;                    \
        RwUInt32    n = 0;                                      \
                                                                \
        for (i = 0; i < numSamples;) {                          \
            wideType sum = from[i++];                           \
                                                                \
            sum = (wideType)(sum + from[i++]);                  \
            to[n++] = (type)(sum / 2);                          \
        }                                                       \
    }

#define DOUBLEMONO(type)                                        \
    {                                                           \
        const type *from = (const type *)data;                  \
        type       *to = (type *)targetData;                    \
        RwUInt32    n = 0;                                      \
                                                                \
        for (i = 0; i < numSamples; i++) {                      \
            to[n++] = from[i];                                  \
            to[n++] = from[i];                                  \
        }                                                       \
    }

// FUNCTION: 0x00205000
static RwUInt32 ConvertChannels(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                RwUInt32 *targetPosition)
{
    RwUInt32 ignored;
    RwUInt32 newPosition;
    RwUInt32 numBytes;
    RwUInt32 numSamples;
    RwUInt32 size;
    RwUInt32 i;

    if (!targetPosition) {
        targetPosition = &ignored;
    }
    *targetPosition = newPosition = GetTargetPosition(format, target, position);
    numBytes = format->dataSize - position;
    data = (const RwUInt8 *)data + position;
    size = GetTargetSize(format, target);
    numSamples = numBytes / (format->bitDepth >> 3);
    if (targetData) {
        targetData = (RwUInt8 *)targetData + newPosition;
    }
    if (targetData) {
        if (format->numChannels == 1 && target->numChannels == 2) {
            if (format->bitDepth == 8) {
                DOUBLEMONO(RwUInt8);
            } else {
                DOUBLEMONO(RwUInt16);
            }
        } else if (format->numChannels == 2 && target->numChannels == 1) {
            if (format->bitDepth == 8) {
                if (format->flags & rwaWAVEFORMATFLAGUNSIGNED) {
                    MIXSTEREO(RwUInt8, RwUInt16);
                } else {
                    MIXSTEREO(RwInt8, RwInt16);
                }
            } else {
                if (format->flags & rwaWAVEFORMATFLAGUNSIGNED) {
                    MIXSTEREO(RwUInt16, RwUInt32);
                } else {
                    MIXSTEREO(RwInt16, RwInt32);
                }
            }
        } else {
            memcpy(targetData, data, numBytes);
        }
    }
    return size;
}

/* a sample's type as one number */
#define SAMPLEUINT8  1
#define SAMPLEINT8   2
#define SAMPLEUINT16 3
#define SAMPLEINT16  4

/* PCM to another sample rate, up to six channels: between two samples it interpolates in a straight line. The game's bug: last is set after
   every sample written, not when frame goes on, so if several new samples fall between the same two old ones, only the first is interpolated
   and the others repeat the later old one */
// FUNCTION: 0x002051F0
static RwUInt32 ConvertSampleRate(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                  RwUInt32 *targetPosition)
{
    RwUInt32 ignored;
    RwUInt32 newPosition;
    RwUInt32 size;
    RwUInt32 numSamples;
    RwUInt32 type;
    RwReal   last[6];
    RwReal   current[6];
    RwReal   sample;
    RwReal   step;
    RwUInt32 channel;
    RwUInt8  numChannels;

    if (!targetPosition) {
        targetPosition = &ignored;
    }
    *targetPosition = newPosition = GetTargetPosition(format, target, position);
    data = (const RwUInt8 *)data + position;
    size = GetTargetSize(format, target);
    if (targetData) {
        targetData = (RwUInt8 *)targetData + newPosition;
    }
    if (target->bitDepth == 8) {
        type = (target->flags & rwaWAVEFORMATFLAGUNSIGNED) ? SAMPLEUINT8 : SAMPLEINT8;
    } else {
        type = (target->flags & rwaWAVEFORMATFLAGUNSIGNED) ? SAMPLEUINT16 : SAMPLEINT16;
    }
    sample = 0.0f;
    numChannels = target->numChannels;
    numSamples = (size - newPosition) / (target->bitDepth >> 3);
    step = (RwReal)format->sampleRate / target->sampleRate;
    if (numChannels > 1) {
        numSamples &= ~(numChannels - 1);
    }
    if (targetData) {
        if (format->sampleRate != target->sampleRate) {
            RwUInt32 frame;
            RwUInt32 n;
            RwReal   place;

            for (channel = 0; channel < numChannels; channel++) {
                switch (type) {
                case SAMPLEUINT8:
                    sample = ((const RwUInt8 *)data)[channel];
                    break;
                case SAMPLEINT8:
                    sample = ((const RwInt8 *)data)[channel];
                    break;
                case SAMPLEUINT16:
                    sample = ((const RwUInt16 *)data)[channel];
                    break;
                case SAMPLEINT16:
                    sample = ((const RwInt16 *)data)[channel];
                    break;
                default:
                    return 0;
                }
                last[channel] = sample;
            }
            frame = 0;
            place = 0.0f;
            n = 0;
            while (n < numSamples) {
                RwReal part = place - (RwUInt32)place;

                for (channel = 0; channel < numChannels; channel++) {
                    RwUInt32 index = frame * numChannels + channel;
                    RwReal   mixed;

                    switch (type) {
                    case SAMPLEUINT8:
                        sample = ((const RwUInt8 *)data)[index];
                        break;
                    case SAMPLEINT8:
                        sample = ((const RwInt8 *)data)[index];
                        break;
                    case SAMPLEUINT16:
                        sample = ((const RwUInt16 *)data)[index];
                        break;
                    case SAMPLEINT16:
                        sample = ((const RwInt16 *)data)[index];
                        break;
                    }
                    current[channel] = sample;
                    mixed = (1.0f - part) * last[channel] + part * sample;
                    switch (type) {
                    case SAMPLEUINT8:
                        ((RwUInt8 *)targetData)[n] = (RwUInt8)mixed;
                        break;
                    case SAMPLEINT8:
                        ((RwInt8 *)targetData)[n] = (RwInt8)mixed;
                        break;
                    case SAMPLEUINT16:
                        ((RwUInt16 *)targetData)[n] = (RwUInt16)mixed;
                        break;
                    case SAMPLEINT16:
                        ((RwInt16 *)targetData)[n] = (RwInt16)mixed;
                        break;
                    }
                    last[channel] = sample;
                    n++;
                }
                place += step;
                while (place > 1.0f) {
                    place -= 1.0f;
                    frame++;
                }
            }
            return size;
        }
        memcpy(targetData, data, size);
    }
    return size - *targetPosition;
}

/* y and the two pairs of brackets leave no code, but the compiler counts them, and the count decides [esi+edi] or [edi+esi] in the last loops */
#define CONVERTSAMPLES(type, targetType, count, expression)     \
    if (targetData) {                                           \
        for (i = 0; i < (count); i++) {                         \
            RwReal x = ((const type *)data)[i];                 \
            RwReal y = ((expression));                          \
                                                                \
            ((targetType *)targetData)[i] = (targetType)y;      \
        }                                                       \
    }

/* between 8 and 16 bits, and between samples with and without a sign */
// FUNCTION: 0x00205560
static RwUInt32 ConvertDepth(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                             RwUInt32 *targetPosition)
{
    RwUInt32 ignored;
    RwUInt32 newPosition;
    RwUInt32 size;
    RwUInt32 count;
    RwUInt32 i;

    if (!targetPosition) {
        targetPosition = &ignored;
    }
    *targetPosition = newPosition = GetTargetPosition(format, target, position);
    data = (const RwUInt8 *)data + position;
    if (targetData) {
        targetData = (RwUInt8 *)targetData + newPosition;
    }
    if (format->bitDepth == 8 && target->bitDepth == 16) {
        size = format->dataSize * 2;
        count = format->dataSize - position;
        if (format->flags & rwaWAVEFORMATFLAGUNSIGNED) {
            if (target->flags & rwaWAVEFORMATFLAGUNSIGNED) {
                CONVERTSAMPLES(RwUInt8, RwUInt16, count, x * (65535.0f / 256.0f));
                return size;
            } else {
                CONVERTSAMPLES(RwUInt8, RwInt16, count, (x - 128.0f) * (32767.0f / 128.0f));
                return size;
            }
        } else {
            if (target->flags & rwaWAVEFORMATFLAGUNSIGNED) {
                CONVERTSAMPLES(RwInt8, RwUInt16, count, (x + 128.0f) * (65535.0f / 256.0f));
                return size;
            } else {
                CONVERTSAMPLES(RwInt8, RwInt16, count, x * (32767.0f / 128.0f));
                return size;
            }
        }
    }
    if (format->bitDepth == 16 && target->bitDepth == 8) {
        size = format->dataSize / 2;
        count = size - newPosition;
        if (format->flags & rwaWAVEFORMATFLAGUNSIGNED) {
            if (target->flags & rwaWAVEFORMATFLAGUNSIGNED) {
                CONVERTSAMPLES(RwUInt16, RwUInt8, count, x * (255.0f / 65536.0f));
                return size;
            } else {
                CONVERTSAMPLES(RwUInt16, RwInt8, count, (x - 32768.0f) * (127.0f / 32768.0f));
                return size;
            }
        } else {
            if (target->flags & rwaWAVEFORMATFLAGUNSIGNED) {
                CONVERTSAMPLES(RwInt16, RwUInt8, count, (x + 32768.0f) * (127.0f / 32768.0f));
                return size;
            } else {
                CONVERTSAMPLES(RwInt16, RwInt8, count, x * (127.0f / 32768.0f));
                return size;
            }
        }
    }
    if (!(format->flags & rwaWAVEFORMATFLAGUNSIGNED) && (target->flags & rwaWAVEFORMATFLAGUNSIGNED)) {
        size = format->dataSize;
        if (format->bitDepth == 8 && target->bitDepth == 8) {
            count = size - newPosition;
            CONVERTSAMPLES(RwInt8, RwUInt8, count, x + 128.0f);
            return size;
        }
        if (format->bitDepth == 16 && target->bitDepth == 16) {
            count = size / 2 - newPosition;
            CONVERTSAMPLES(RwInt16, RwUInt16, count, x + 32768.0f);
            return size;
        }
    } else if ((format->flags & rwaWAVEFORMATFLAGUNSIGNED) && !(target->flags & rwaWAVEFORMATFLAGUNSIGNED)) {
        size = format->dataSize;
        if (format->bitDepth == 8 && target->bitDepth == 8) {
            count = size - newPosition;
            CONVERTSAMPLES(RwUInt8, RwInt8, count, x - 128.0f);
            return size;
        }
        if (format->bitDepth == 16 && target->bitDepth == 16) {
            count = size / 2 - newPosition;
            CONVERTSAMPLES(RwUInt16, RwInt16, count, x - 32768.0f);
            return size;
        }
    } else if (format->bitDepth == target->bitDepth) {
        if (targetData) {
            memcpy(targetData, data, format->dataSize);
        }
        return format->dataSize;
    }
    return 0;
}

/* 16 bits to float and back */
// FUNCTION: 0x00205960
static RwUInt32 ConvertFloat(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                             RwUInt32 *targetPosition)
{
    RwUInt32 ignored;
    RwUInt32 newPosition;
    RwUInt32 size;
    RwUInt32 count;
    RwUInt32 i;

    if (!targetPosition) {
        targetPosition = &ignored;
    }
    if (!RwaUUIDCompare(format->codec, &rwaUUIDCodecPCM)) {
        const RwInt16 *from;
        RwReal        *to;

        size = format->dataSize * 2;
        newPosition = position * 2;
        *targetPosition = newPosition;
        count = (size - newPosition) >> 2;
        from = (const RwInt16 *)((const RwUInt8 *)data + position);
        to = (RwReal *)((RwUInt8 *)targetData + newPosition);
        if (targetData) {
            for (i = 0; i < count; i++) {
                to[i] = from[i] * (1.0f / 32768.0f);
            }
        }
    } else {
        const RwReal *from;
        RwInt16      *to;

        size = format->dataSize / 2;
        newPosition = position / 2;
        *targetPosition = newPosition;
        from = (const RwReal *)((const RwUInt8 *)data + position);
        count = (size - newPosition) >> 1;
        to = (RwInt16 *)((RwUInt8 *)targetData + newPosition);
        if (targetData) {
            for (i = 0; i < count; i++) {
                to[i] = (RwInt16)(from[i] * 32768.0f);
            }
        }
    }
    return size;
}

/* PCM to PCM: first depth and sign, then the sample rate; temp holds the data between the two. The second part never runs: no row of converters
   with this function has rwaCONVERTERFLAGRESAMPLES, so both formats always come with the same rate */
// FUNCTION: 0x00205AD0
static RwUInt32 ConvertDepthAndRate(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                    RwUInt32 *targetPosition)
{
    RwUInt32      size = format->dataSize;
    RwUInt32      ignored = position;
    void         *temp = NULL;
    void         *finalData = targetData;
    RwaWaveFormat source = *format;

    if (!targetPosition) {
        targetPosition = &ignored;
    } else {
        *targetPosition = position;
    }
    if (source.bitDepth != target->bitDepth && source.sampleRate != target->sampleRate && targetData) {
        RwaWaveFormat step = source;
        RwUInt32      tempSize;

        step.sampleRate = target->sampleRate;
        tempSize = GetTargetSize(&step, target);
        temp = RwaCalloc(tempSize, 1, rwaCONVERTHINT);
        if (!temp) {
            return 0;
        }
        targetData = temp;
    }
    if (source.bitDepth != target->bitDepth || ((target->flags ^ source.flags) & rwaWAVEFORMATFLAGUNSIGNED)) {
        size = ConvertDepth(&source, data, position, target, targetData, targetPosition);
        source.dataSize = size;
        source.bitDepth = target->bitDepth;
        position = *targetPosition;
    }
    if (temp) {
        targetData = finalData;
        data = temp;
    }
    if (source.sampleRate != target->sampleRate) {
        size = ConvertSampleRate(&source, data, position, target, targetData, targetPosition);
    }
    if (temp) {
        RwaFree(temp);
    }
    return size;
}

/* ---- GameCube ADPCM: 14 samples in 8 bytes, the first of them the filter and the shift. The header stands in RwaWaveFormat.extra ----- */

typedef struct GameCubeHeader {
    RwUInt32 numSamples;                /* +0x00, all numbers big-endian */
    RwUInt32 numNibbles;                /* +0x04 */
    RwUInt32 sampleRate;                /* +0x08, this and what follows up to the filters: 0 */
    RwUInt16 looped;                    /* +0x0C */
    RwUInt16 format;                    /* +0x0E */
    RwUInt32 loopStart;                 /* +0x10 */
    RwUInt32 loopEnd;                   /* +0x14 */
    RwUInt32 current;                   /* +0x18 */
    RwUInt16 filters[8][2];             /* +0x1C, times 2048 */
    RwUInt16 gain;                      /* +0x3C */
    RwUInt16 firstByte;                 /* +0x3E */
    RwUInt16 firstSamples[2];           /* +0x40 */
    RwUInt8  pad44[0x1C];               /* +0x44 */
} GameCubeHeader;                       /* 0x60 */

typedef struct GameCubeBlock {
    RwUInt8 bytes[8];
} GameCubeBlock;

#define SAMPLESPERGAMECUBEBLOCK 14

#define SWAP32(x) \
    ((((((x) & 0x00FF0000) | ((RwUInt32)(x) >> 16)) >> 8)) | ((((x) & 0x0000FF00) | ((RwUInt32)(x) << 16)) << 8))
#define SWAP16(x) ((RwUInt16)(((RwUInt16)(x) >> 8) | ((RwUInt16)(x) << 8)))

#define CLAMPSAMPLE(x)       \
    if ((x) > 32767) {       \
        (x) = 32767;         \
    } else if ((x) < -32768) { \
        (x) = -32768;        \
    }

// FUNCTION: 0x00205C10
static RwUInt32 GameCubeMakeHeader(RwaWaveFormat *target, const RwInt16 *firstSamples, RwUInt32 size, const RwaWaveFormat *format)
{
    GameCubeHeader *header;
    RwUInt32        numSamples;
    RwUInt32        numNibbles;
    RwUInt16       *filter;
    RwUInt32        i;

    if (target->extraSize < sizeof(GameCubeHeader)) {
        RwaWaveFormatDestroy(target);
    }
    if (!target->extra) {
        target->extra = RwaMalloc(sizeof(GameCubeHeader), rwMEMHINTDUR_EVENT | rwaID_WAVE);
        if (!target->extra) {
            return 0;
        }
        target->extraSize = sizeof(GameCubeHeader);
    }
    header = (GameCubeHeader *)target->extra;
    memset(header, 0, sizeof(GameCubeHeader));
    numSamples = 0;
    if (!RwaUUIDCompare(format->codec, &rwaUUIDCodecVAG)) {
        numSamples = size * 7 / 4;
    } else if (!RwaUUIDCompare(format->codec, &rwaUUIDCodecPCM)) {
        if (format->bitDepth == 16) {
            numSamples = size / 2;
        } else if (format->bitDepth == 8) {
            numSamples = size;
        }
    }
    header->numSamples = SWAP32(numSamples);
    numNibbles = (numSamples / SAMPLESPERGAMECUBEBLOCK * 16 + numSamples % SAMPLESPERGAMECUBEBLOCK + 1) & ~1;
    header->numNibbles = SWAP32(numNibbles);
    filter = header->filters[0];
    for (i = 0; i < 8; i++) {
        RwInt16 weight = (RwInt16)(gameCubeFilters[i][0] * 2048.0f);

        *filter++ = SWAP16(weight);
        weight = (RwInt16)(gameCubeFilters[i][1] * 2048.0f);
        *filter++ = SWAP16(weight);
    }
    header->firstSamples[0] = SWAP16(firstSamples[0]);
    header->firstSamples[1] = SWAP16(firstSamples[1]);
    return sizeof(GameCubeHeader);
}

/* one channel of data. Its first two samples are not in the blocks but in the header (GameCubeMakeHeader) */
// FUNCTION: 0x00205D80
static RwInt32 GameCubeEncode(RwUInt32 size, const RwInt16 *data, GameCubeBlock *target, RwInt8 numChannels, RwInt8 channel)
{
    RwUInt32       numSamples = size / 2 / numChannels;
    RwUInt32       numBlocks = (numSamples + SAMPLESPERGAMECUBEBLOCK - 1) / SAMPLESPERGAMECUBEBLOCK;
    GameCubeBlock *out = target;
    const RwInt16 *from = data + channel;
    RwUInt8       *filters = (RwUInt8 *)RwaMalloc(numBlocks, rwaCONVERTHINT);
    RwReal         beforeLast;
    RwReal         last;
    RwReal         a;
    RwReal         b;
    RwReal         lastError;
    RwReal         beforeLastError;
    RwReal         work[SAMPLESPERGAMECUBEBLOCK];
    RwReal         errors[SAMPLESPERGAMECUBEBLOCK];
    RwUInt32       left;
    RwUInt32       block;
    RwUInt32       count;
    RwUInt32       i;
    RwUInt32       filter;
    RwReal         guess;
    RwReal         error;
    RwReal         largest;

    /* the best filter for each block */
    beforeLast = *from * (1.0f / 32768.0f);
    from += numChannels;
    last = *from * (1.0f / 32768.0f);
    from += numChannels;
    left = numSamples - 2;
    for (block = 0; block < numBlocks; block++) {
        RwUInt32 best;
        RwReal   bestError;

        count = SAMPLESPERGAMECUBEBLOCK;
        if (left < SAMPLESPERGAMECUBEBLOCK) {
            count = left;
        }
        left -= count;
        memset(work, 0, sizeof(work));
        for (i = 0; i < count; i++) {
            work[i] = *from * (1.0f / 32768.0f);
            from += numChannels;
        }
        bestError = 3.40282347e+38f;
        best = (RwUInt32)-1;
        for (filter = 0; filter < 8; filter++) {
            b = beforeLast;
            a = last;
            largest = 0.0f;
            for (i = 0; i < SAMPLESPERGAMECUBEBLOCK; i++) {
                error = (RwReal)fabs(work[i] - (a * gameCubeFilters[filter][0] + b * gameCubeFilters[filter][1]));
                b = a;
                a = work[i];
                if (error >= largest) {
                    largest = error;
                }
            }
            if (largest <= bestError) {
                bestError = largest;
                best = filter;
            }
        }
        filters[block] = (RwUInt8)best;
        beforeLast = b;
        last = a;
    }

    /* the blocks: the shift by the largest error of the filter's guess, then the errors in 4 bits each */
    from = data + channel;
    beforeLast = *from * (1.0f / 32768.0f);
    from += numChannels;
    last = *from * (1.0f / 32768.0f);
    from += numChannels;
    beforeLastError = 0.0f;
    lastError = 0.0f;
    left = numSamples - 2;
    for (block = 0; block < numBlocks; block++) {
        GameCubeBlock result;
        RwUInt8      *to;
        RwReal        scale;
        RwReal        wanted;
        RwInt32       value;
        RwInt32       shift;
        RwUInt32      bit;

        count = SAMPLESPERGAMECUBEBLOCK;
        if (left < SAMPLESPERGAMECUBEBLOCK) {
            count = left;
        }
        left -= count;
        memset(work, 0, sizeof(work));
        for (i = 0; i < count; i++) {
            work[i] = *from * (1.0f / 32768.0f);
            from += numChannels;
        }
        largest = 0.0f;
        for (i = 0; i < SAMPLESPERGAMECUBEBLOCK; i++) {
            guess = last * gameCubeFilters[filters[block]][0] + beforeLast * gameCubeFilters[filters[block]][1];
            beforeLast = last;
            last = work[i];
            errors[i] = (work[i] - guess) * 32767.0f;
            error = (RwReal)fabs(errors[i]);
            if (error > largest) {
                largest = error;
            }
        }
        value = (RwInt32)largest;
        CLAMPSAMPLE(value);
        bit = 0x4000;
        for (shift = 12; shift >= 0; shift--, bit >>= 1) {
            if (bit & ((bit >> 3) + value)) {
                break;
            }
        }
        if (shift < 0) {
            shift = 0;
        } else if (shift > 12) {
            shift = 12;
        }
        memset(&result, 0, sizeof(result));
        result.bytes[0] = (RwUInt8)((filters[block] << 4) | shift);
        shift = 12 - shift;
        to = &result.bytes[1];
        for (i = 0; i < count; i++) {
            wanted = errors[i] - (lastError * gameCubeFilters[filters[block]][0] + beforeLastError * gameCubeFilters[filters[block]][1]);
            scale = (RwReal)(1 << shift);
            value = (RwInt32)(wanted * scale);
            value = (value + 0x800) & ~0xFFF;
            CLAMPSAMPLE(value);
            if (i & 1) {
                *to++ |= (value >> 12) & 0xF;
            } else {
                *to = (RwUInt8)((value >> 8) & 0xF0);
            }
            beforeLastError = lastError;
            lastError = (RwReal)(value >> shift) - wanted;
        }
        *out++ = result;
    }
    RwaFree(filters);
    return numBlocks * sizeof(GameCubeBlock);
}

/* the next sample from the nibble in bits 12 to 15 */
#define NEXTGAMECUBESAMPLE(nibble)                  \
    value = (RwInt16)(nibble) >> 12;                \
    value <<= shift;                                \
    value += (weights[0] * beforeLast) >> 11;       \
    value += (weights[1] * last) >> 11;             \
    CLAMPSAMPLE(value);                             \
    *to++ = (RwInt16)value;                         \
    beforeLast = last;                              \
    last = value

/* one channel. (The functions that are not static here cannot be: the compiler would give them a calling convention of its own.) */
// FUNCTION: 0x00206600
void GameCubeDecode(const RwaWaveFormat *format, const RwUInt8 *data, RwInt16 *target)
{
    const GameCubeHeader *header = (const GameCubeHeader *)format->extra;
    const RwUInt8        *from;
    RwInt16              *to;
    RwUInt32              numSamples = header->numSamples;
    RwUInt32              left = SWAP32(numSamples) - 2;
    RwInt16               filters[8][2];
    RwInt32               beforeLast;
    RwInt32               last;
    RwUInt32              numBlocks;
    RwUInt32              i;
    RwUInt16              firstSwapped;
    RwUInt16              secondSwapped;

    for (i = 0; i < 16; i++) {
        RwUInt16 swapped = header->filters[0][i];

        filters[0][i] = SWAP16(swapped);
    }
    firstSwapped = header->firstSamples[0];
    secondSwapped = header->firstSamples[1];
    to = target;
    beforeLast = (RwInt16)(firstSwapped << 8) | (firstSwapped >> 8);
    from = data;
    last = (RwInt16)(secondSwapped << 8) | (secondSwapped >> 8);
    numBlocks = (left + SAMPLESPERGAMECUBEBLOCK - 1) / SAMPLESPERGAMECUBEBLOCK;
    *to++ = (RwInt16)beforeLast;
    *to++ = (RwInt16)last;
    for (i = 0; i < numBlocks; i++) {
        RwUInt32 filter = *from >> 4;
        RwInt16  weights[2];
        RwInt32  shift;
        RwUInt32 count;
        RwUInt32 k;

        shift = *from & 0xF;
        weights[1] = filters[filter][0];
        weights[0] = filters[filter][1];
        from++;
        count = SAMPLESPERGAMECUBEBLOCK;
        if (left < count) {
            count = left;
        }
        left -= count;
        for (k = 0; k < count; k++) {
            RwInt32 value;

            if (!(k & 1)) {
                NEXTGAMECUBESAMPLE(*from << 8);
            } else {
                NEXTGAMECUBESAMPLE(*from << 12);
                from++;
            }
        }
    }
}
#undef NEXTGAMECUBESAMPLE

/* two blocks for every block of VAG: they have the same filters, and the shift counts the other way */
// FUNCTION: 0x002067D0
RwInt32 GameCubeFromVAG(const RwUInt8 *data, RwInt32 size, RwUInt8 *target)
{
    RwInt32        numVAGBlocks = (size + 15) / 16;
    RwInt32        numBlocks = numVAGBlocks * 2;
    const RwUInt8 *from = data;
    RwUInt8       *to = target;
    RwInt32        i;

    for (i = 0; i < numVAGBlocks; i++) {
        RwUInt8 first = (RwUInt8)((12 - (*from & 0xF)) | (*from & 0xF0));
        RwInt32 half;

        from += 2;
        for (half = 0; half < 2; half++) {
            RwInt32 k;

            *to++ = first;
            for (k = 0; k < 7; k++) {
                *to++ = (RwUInt8)((*from >> 4) | (*from << 4));
                from++;
            }
        }
    }
    return numBlocks * 8;
}

/* ---- VAG, the PlayStation's ADPCM: 28 samples in 16 bytes --------------------------------------------------------------------------- */

typedef struct VAGBlock {
    RwUInt8  shiftAndFilter;            /* +0x00 */
    RwUInt8  flags;                     /* +0x01, 2 = the sound goes on */
    RwUInt8  samples[14];               /* +0x02 */
} VAGBlock;                             /* 0x10 */

typedef struct VAGBlockWords {
    RwUInt32 words[4];
} VAGBlockWords;

#define SAMPLESPERVAGBLOCK 28

// FUNCTION: 0x002068B0
static void VAGEncodeBlock(const RwInt16 *data, RwUInt8 *target, RwInt32 *last, RwInt32 *beforeLast, RwReal *lastError,
                           RwReal *beforeLastError)
{
    RwInt16 samples[SAMPLESPERVAGBLOCK];
    RwReal  largest[5];
    RwReal  errors[5][SAMPLESPERVAGBLOCK];
    RwReal  smallest = 1e10f;
    RwInt32 best = 0;
    RwInt32 filter;
    RwInt32 a;
    RwInt32 b;
    RwInt32 value;
    RwInt32 bit;
    RwInt32 shift;
    RwReal  scale;
    RwReal  exact;
    RwReal  size;
    RwInt32 i;

    for (i = 0; i < SAMPLESPERVAGBLOCK; i++) {
        if (data[i] > 30719) {
            samples[i] = 30719;
        } else if (data[i] < -30720) {
            samples[i] = -30720;
        } else {
            samples[i] = data[i];
        }
    }
    for (filter = 0; filter < 5; filter++) {
        a = *last;
        b = *beforeLast;
        largest[filter] = 0.0f;
        for (i = 0; i < SAMPLESPERVAGBLOCK; i++) {
            exact = samples[i];
            exact += a * vagFilters[filter][0] + b * vagFilters[filter][1];
            errors[filter][i] = exact;
            size = (RwReal)fabs(errors[filter][i]);
            if (largest[filter] < size) {
                largest[filter] = size;
            }
            b = a;
            a = samples[i];
        }
        if (smallest > largest[filter]) {
            smallest = largest[filter];
            best = filter;
        }
        if (filter == 0 && largest[0] <= 7.0f) {
            best = 0;
            break;
        }
    }
    *last = a;
    *beforeLast = b;
    value = (RwInt32)largest[best];
    CLAMPSAMPLE(value);
    bit = 0x4000;
    for (shift = 0; shift < 12; shift++, bit >>= 1) {
        if (bit & ((bit >> 3) + value)) {
            break;
        }
    }
    target[0] = (RwUInt8)((RwUInt8)(best << 4) | (shift & 0xF));
    target[1] = 0;
    target += 2;
    for (i = 0; i < SAMPLESPERVAGBLOCK; i++) {
        exact = errors[best][i];
        exact += *beforeLastError * vagFilters[best][1] + vagFilters[best][0] * *lastError;
        scale = (RwReal)(1 << shift);
        value = (RwInt32)(scale * exact);
        value = (value + 0x800) & ~0xFFF;
        CLAMPSAMPLE(value);
        if (i & 1) {
            *target++ |= (value >> 8) & 0xF0;
        } else {
            *target = (RwUInt8)((value >> 12) & 0xF);
        }
        *beforeLastError = *lastError;
        *lastError = (RwReal)(value >> shift) - exact;
    }
}

/* one channel; the bytes written */
// FUNCTION: 0x00206D30
static RwInt32 VAGEncode(RwUInt32 size, const RwInt16 *data, VAGBlockWords *target, RwInt8 numChannels, RwInt8 channel, RwInt32 targetSize)
{
    RwInt32  numSamples = size / 2;
    RwInt32  last = 0;
    RwInt32  beforeLast = 0;
    RwInt32  written = 0;
    RwReal   lastError = 0.0f;
    RwReal   beforeLastError = 0.0f;
    RwInt32  position = 0;
    RwInt16  samples[SAMPLESPERVAGBLOCK];
    VAGBlock block;

    while (written + (RwInt32)sizeof(VAGBlock) <= targetSize) {
        RwInt32 count = numSamples - position;  /* right for one channel only */
        RwInt32 i;

        if (count > SAMPLESPERVAGBLOCK) {
            count = SAMPLESPERVAGBLOCK;
        }
        for (i = 0; i < count; i++) {
            samples[i] = data[position + i * numChannels + channel];
        }
        for (; i < SAMPLESPERVAGBLOCK; i++) {
            samples[i] = 0;
        }
        VAGEncodeBlock(samples, (RwUInt8 *)&block, &last, &beforeLast, &lastError, &beforeLastError);
        block.flags = 2;
        *target = *(VAGBlockWords *)&block;
        position += numChannels * SAMPLESPERVAGBLOCK;
        target++;
        written += 16;
    }
    return written;
}

/* the next sample from the nibble in bits 0 to 3; the weights have 16 binary places */
#define NEXTVAGSAMPLE(nibble)                       \
    value = (nibble);                               \
    value = value << 28 >> 28;                      \
    value <<= shift;                                \
    value += b * weight1;                           \
    value += a * weight0;                           \
    value >>= 16;                                   \
    *target++ = (RwInt16)value;                     \
    b = a;                                          \
    a = value

/* one channel */
// FUNCTION: 0x00206E80
void VAGDecode(const RwUInt8 *data, RwInt16 *target, RwUInt32 numBlocks)
{
    RwUInt32 left = numBlocks;
    RwInt32  weight0;
    RwInt32  weight1;
    RwInt32  last = 0;
    RwInt32  beforeLast = 0;

    for (; left; left--) {
        RwUInt32 filter = *data >> 4;
        RwInt32  shift = 28 - (*data & 0xF);
        RwInt32  value;
        RwInt32  a;
        RwInt32  b;
        RwInt32  i;

        data += 2;
        weight0 = vagDecodeFilters[filter][0];
        weight1 = vagDecodeFilters[filter][1];
        b = beforeLast;
        a = last;
        for (i = 0; i < SAMPLESPERVAGBLOCK / 2; i++) {
            NEXTVAGSAMPLE(*data & 0xF);
            NEXTVAGSAMPLE(*data >> 4);
            data++;
        }
        last = a;
        beforeLast = b;
    }
}
#undef NEXTVAGSAMPLE

/* ---- IMA ADPCM: 64 samples in 36 bytes, the first of them in full; the Xbox's ADPCM is the same ------------------------------------- */

#define SAMPLESPERIMABLOCK 64

// FUNCTION: 0x00206F50
RwUInt8 IMAEncodeSample(RwInt16 value, RwInt32 *last, RwInt32 *index)
{
    RwInt32 step = imaSteps[*index];
    RwInt32 difference = value - *last;
    RwUInt8 code = 0;

    if (difference < 0) {
        code = 8;
        difference = -difference;
    }
    if (difference >= step) {
        code |= 4;
        difference -= step;
    }
    step >>= 1;
    if (difference >= step) {
        code |= 2;
        difference -= step;
    }
    step >>= 1;
    if (difference >= step) {
        code |= 1;
        difference -= step;
    }
    if (code & 8) {
        *last = value - ((step >> 1) - difference);
    } else {
        *last = value + ((step >> 1) - difference);
    }
    CLAMPSAMPLE(*last);
    *index += imaIndexSteps[code];
    if (*index < 0) {
        *index = 0;
    } else if (*index > 88) {
        *index = 88;
    }
    return code;
}

// FUNCTION: 0x00207000
void IMADecodeSample(RwUInt32 code, RwInt32 *last, RwInt32 *index)
{
    RwUInt32 difference = imaSteps[*index] * ((code & 7) * 2 + 1) >> 3;

    if (code & 8) {
        *last -= difference;
    } else {
        *last += difference;
    }
    if (*last < -32768) {
        *last = -32768;
    } else if (*last > 32767) {
        *last = 32767;
    }
    *index += imaIndexSteps[code];
    if (*index < 0) {
        *index = 0;
    } else if (*index > 88) {
        *index = 88;
    }
}

/* ---- the codecs' converters -------------------------------------------------------------------------------------------------------- */

// FUNCTION: 0x00207080
static RwUInt32 ConvertVAGToGameCube(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                     RwUInt32 *targetPosition)
{
    RwUInt32 ignored;
    RwUInt32 size = format->dataSize;
    RwUInt32 result;

    if (!targetPosition) {
        targetPosition = &ignored;
    }
    *targetPosition = position;
    result = format->numChannels * size;
    if (targetData) {
        RwUInt8 *to = (RwUInt8 *)targetData + position;
        RwInt16  firstSamples[2];

        firstSamples[0] = 0;
        firstSamples[1] = 0;
        memset(to, 0, size);
        if (!GameCubeMakeHeader(target, firstSamples, size - position, format)) {
            return 0;
        }
        GameCubeFromVAG((const RwUInt8 *)data + position, size - position, to);
    }
    return result;
}

/* the 16-bit samples of all channels, one channel behind the other */
#define SEPARATECHANNELS(temp, channelSize)                              \
    for (channel = 0; channel < format->numChannels; channel++) {        \
        const RwInt16 *from = (const RwInt16 *)data + channel;           \
        RwInt16       *to = (RwInt16 *)((temp) + channel * (channelSize)); \
        RwUInt32       left;                                             \
                                                                         \
        for (left = (channelSize); left; left -= sizeof(RwInt16)) {      \
            *to++ = *from;                                               \
            from += format->numChannels;                                 \
        }                                                                \
    }

/* 16-bit PCM to GameCube ADPCM or back. To ADPCM each channel is encoded alone, then the channels' blocks are put in turns. Back needs the header
   in format->extra. */
// FUNCTION: 0x00207110
static RwUInt32 ConvertGameCube(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                                RwUInt32 *targetPosition)
{
    RwUInt32 ignored;
    RwUInt32 result;

    if (!targetPosition) {
        targetPosition = &ignored;
    }
    if (!RwaUUIDCompare(format->codec, &rwaUUIDCodecPCM) && !RwaUUIDCompare(target->codec, &rwaUUIDCodecGameCubeADPCM)) {
        RwUInt32 channelSize = format->dataSize / format->numChannels;
        RwUInt32 targetSize = (channelSize / 2 + SAMPLESPERGAMECUBEBLOCK - 1) / SAMPLESPERGAMECUBEBLOCK * sizeof(GameCubeBlock);

        *targetPosition = (position / 2 + SAMPLESPERGAMECUBEBLOCK - 1) / SAMPLESPERGAMECUBEBLOCK * sizeof(GameCubeBlock);
        result = format->numChannels * targetSize;
        if (targetData) {
            RwUInt8 *temp;
            RwUInt32 channel;

            if (target->numChannels > 1) {
                temp = (RwUInt8 *)RwaCalloc(1, format->dataSize, rwaCONVERTHINT);
                if (!temp) {
                    return 0;
                }
                channelSize &= ~1;
                SEPARATECHANNELS(temp, channelSize);
            } else {
                temp = (RwUInt8 *)data;
            }
            for (channel = 0; channel < format->numChannels; channel++) {
                RwUInt8 *to = (RwUInt8 *)targetData + channel * targetSize;
                RwInt16 *from = (RwInt16 *)(temp + position + channel * channelSize);

                memset(to, 0, targetSize);
                if (!GameCubeMakeHeader(target, from, channelSize - position, format)) {
                    return 0;
                }
                GameCubeEncode(channelSize - position, from, (GameCubeBlock *)to, 1, 0);
            }
            if (target->numChannels > 1) {
                for (channel = 0; channel < target->numChannels; channel++) {
                    GameCubeBlock *from = (GameCubeBlock *)((RwUInt8 *)targetData + channel * targetSize);
                    GameCubeBlock *to = (GameCubeBlock *)temp + channel;
                    RwUInt32       left;

                    for (left = targetSize; left; left -= sizeof(GameCubeBlock)) {
                        *to = *from++;
                        to += target->numChannels;
                    }
                }
                memcpy(targetData, temp, target->numChannels * targetSize);
                RwaFree(temp);
            }
        }
    } else {
        GameCubeHeader *header;
        RwUInt32        numSamples;

        *targetPosition = position / sizeof(GameCubeBlock) * (SAMPLESPERGAMECUBEBLOCK * sizeof(RwInt16));
        header = (GameCubeHeader *)format->extra;
        if (header && format->extraSize == sizeof(GameCubeHeader)) {
            numSamples = SWAP32(header->numSamples);
        } else {
            numSamples = format->dataSize / sizeof(GameCubeBlock) * (SAMPLESPERGAMECUBEBLOCK * sizeof(RwInt16)) / 2;
        }
        result = numSamples * 2;
        if (targetData) {
            if (!header || format->extraSize != sizeof(GameCubeHeader)) {
                return 0;
            }
            targetData = (RwUInt8 *)targetData + *targetPosition;
            memset(targetData, 0, result);
            GameCubeDecode(format, (const RwUInt8 *)data + position, (RwInt16 *)targetData);
        }
    }
    return result;
}

/* 16-bit PCM to VAG, in the same way as ConvertGameCube; back for one channel only */
// FUNCTION: 0x00207430
static RwUInt32 ConvertVAG(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                           RwUInt32 *targetPosition)
{
    RwUInt32 ignored;
    RwUInt32 result;

    if (!targetPosition) {
        targetPosition = &ignored;
    }
    if (!RwaUUIDCompare(format->codec, &rwaUUIDCodecPCM) && !RwaUUIDCompare(target->codec, &rwaUUIDCodecVAG)) {
        RwUInt32 channelSize = format->dataSize / format->numChannels;
        RwUInt32 targetSize = (channelSize * 2 / 7 + 15) & ~15;

        *targetPosition = (position * 2 / 7 + 15) & ~15;
        result = format->numChannels * targetSize;
        if (targetData) {
            RwUInt8 *temp;
            RwUInt32 channel;

            if (target->numChannels > 1) {
                temp = (RwUInt8 *)RwaCalloc(1, format->dataSize, rwaCONVERTHINT);
                if (!temp) {
                    return 0;
                }
                channelSize &= ~1;
                SEPARATECHANNELS(temp, channelSize);
            } else {
                temp = (RwUInt8 *)data;
            }
            for (channel = 0; channel < format->numChannels; channel++) {
                RwUInt8 *to = (RwUInt8 *)targetData + *targetPosition + channel * targetSize;

                memset(to, 0, targetSize);
                VAGEncode(channelSize - position, (const RwInt16 *)(temp + position + channel * channelSize), (VAGBlockWords *)to, 1, 0,
                          targetSize - *targetPosition);
            }
            if (target->numChannels > 1) {
                for (channel = 0; channel < target->numChannels; channel++) {
                    VAGBlockWords *from = (VAGBlockWords *)((RwUInt8 *)targetData + channel * targetSize);
                    VAGBlockWords *to = (VAGBlockWords *)temp + channel;
                    RwUInt32       left;

                    for (left = targetSize; left; left -= sizeof(VAGBlockWords)) {
                        *to = *from++;
                        to += target->numChannels;
                    }
                }
                memcpy(targetData, temp, target->numChannels * targetSize);
                RwaFree(temp);
            }
        }
    } else {
        *targetPosition = position * 7 / 2;
        result = format->dataSize * 7 / 2;
        if (targetData) {
            data = (const RwUInt8 *)data + position;
            targetData = (RwUInt8 *)targetData + *targetPosition;
            memset(targetData, 0, result - *targetPosition);
            VAGDecode((const RwUInt8 *)data, (RwInt16 *)targetData, format->dataSize / 16);
        }
    }
    return result;
}

/* FALSE = the data is damaged */
// FUNCTION: 0x00207760
RwBool IMADecodeMono(const RwUInt32 *data, RwInt16 *target, RwUInt32 numBlocks)
{
    const RwUInt32 *from = data;
    RwInt16        *to = target;
    RwInt32         last;
    RwInt32         index;

    while (numBlocks) {
        RwUInt32 word;
        RwInt32  i;

        numBlocks--;
        word = *from++;
        last = (RwInt16)word;
        index = (word >> 16) & 0x7F;
        if (index < 0 || index > 88) {
            return FALSE;
        }
        *to++ = (RwInt16)last;
        for (i = 0; i < SAMPLESPERIMABLOCK / 8; i++) {
            RwInt32 count;
            RwInt32 k;

            word = *from++;
            count = i == 7 ? 7 : 8;
            for (k = 0; k < count; k++) {
                IMADecodeSample(word & 0xF, &last, &index);
                *to++ = (RwInt16)last;
                word >>= 4;
            }
        }
    }
    return TRUE;
}

/* one channel; the bytes written. A block has one place more than samples (63 behind the first): the last gets a sample of 0, which nobody
   decodes, but which changes the step index that the next block begins with */
// FUNCTION: 0x00207820
RwUInt32 IMAEncode(const RwInt16 *data, RwUInt32 *target, RwInt32 numSamples)
{
    RwUInt32       numBlocks = (RwUInt32)(numSamples + SAMPLESPERIMABLOCK - 1) / SAMPLESPERIMABLOCK;
    RwUInt32       size = numBlocks * 9 * sizeof(RwUInt32);
    RwInt32        left = numSamples;
    const RwInt16 *from = data;
    RwUInt32      *to = target;
    RwInt32        index = 0;
    RwInt32        last;

    for (; numBlocks; numBlocks--) {
        RwUInt32 word;
        RwInt32  i;

        last = *from;
        from++;
        left--;
        *to++ = (index << 16) | (RwUInt16)last;
        word = 0;
        for (i = 0; i < SAMPLESPERIMABLOCK; i++) {
            RwInt32 sample;

            word >>= 4;
            if (left > 0 && i < SAMPLESPERIMABLOCK - 1) {
                sample = *from++;
                left--;
            } else {
                sample = 0;
            }
            word |= IMAEncodeSample((RwInt16)sample, &last, &index) << 28;
            if ((i & 7) == 7) {
                *to++ = word;
                word = 0;
            }
        }
    }
    return size;
}

// FUNCTION: 0x00207900
RwBool IMADecodeStereo(const RwUInt32 *data, RwInt16 *target, RwUInt32 numBlocks)
{
    const RwUInt32 *from = data;
    RwInt16        *to = target;
    RwInt32         lastLeft;
    RwInt32         lastRight;
    RwInt32         indexLeft;
    RwInt32         indexRight;

    while (numBlocks) {
        RwUInt32 left;
        RwUInt32 right;
        RwInt32  i;

        numBlocks--;
        left = *from++;
        right = *from++;
        lastLeft = (RwInt16)left;
        lastRight = (RwInt16)right;
        indexLeft = (left >> 16) & 0x7F;
        indexRight = (right >> 16) & 0x7F;
        if (indexLeft < 0 || indexLeft > 88 || indexRight < 0 || indexRight > 88) {
            return FALSE;
        }
        *to++ = (RwInt16)lastLeft;
        *to++ = (RwInt16)lastRight;
        for (i = 0; i < SAMPLESPERIMABLOCK / 8; i++) {
            RwInt32 count;
            RwInt32 k;

            left = *from++;
            right = *from++;
            count = i == 7 ? 7 : 8;
            for (k = 0; k < count; k++) {
                IMADecodeSample(left & 0xF, &lastLeft, &indexLeft);
                IMADecodeSample(right & 0xF, &lastRight, &indexRight);
                *to++ = (RwInt16)lastLeft;
                *to++ = (RwInt16)lastRight;
                left >>= 4;
                right >>= 4;
            }
        }
    }
    return TRUE;
}

/* 16-bit PCM to IMA or Xbox ADPCM, in the same way as ConvertGameCube; back for one or two channels */
// FUNCTION: 0x00207A40
static RwUInt32 ConvertIMA(RwaWaveFormat *format, const void *data, RwUInt32 position, RwaWaveFormat *target, void *targetData,
                           RwUInt32 *targetPosition)
{
    RwUInt32 ignored;
    RwUInt32 result = 0;

    if (!targetPosition) {
        targetPosition = &ignored;
    }
    if (!RwaUUIDCompare(format->codec, &rwaUUIDCodecPCM) &&
        (!RwaUUIDCompare(target->codec, &rwaUUIDCodecXboxADPCM) || !RwaUUIDCompare(target->codec, &rwaUUIDCodecIMAADPCM))) {
        RwUInt32 channelSize = format->dataSize / format->numChannels;
        RwUInt32 targetSize = (channelSize / 2 + SAMPLESPERIMABLOCK - 1) / SAMPLESPERIMABLOCK * 36;

        *targetPosition = (position / 2 + SAMPLESPERIMABLOCK - 1) / SAMPLESPERIMABLOCK * 36;
        result = format->numChannels * targetSize - *targetPosition;
        if (targetData) {
            RwUInt8 *temp;
            RwUInt32 channel;

            if (target->numChannels > 1) {
                temp = (RwUInt8 *)RwaCalloc(1, format->dataSize, rwaCONVERTHINT);
                if (!temp) {
                    return 0;
                }
                channelSize &= ~1;
                SEPARATECHANNELS(temp, channelSize);
            } else {
                temp = (RwUInt8 *)data;
            }
            for (channel = 0; channel < format->numChannels; channel++) {
                RwUInt8 *to = (RwUInt8 *)targetData + *targetPosition + channel * targetSize;

                memset(to, 0, targetSize);
                IMAEncode((const RwInt16 *)(temp + position + channel * channelSize), (RwUInt32 *)to,
                          (RwInt32)(channelSize - position) >> 1);
            }
            if (target->numChannels > 1) {
                RwUInt32 blockSize = RwaWaveFormatGetBlockSize(target);

                for (channel = 0; channel < target->numChannels; channel++) {
                    const RwUInt8 *from = (const RwUInt8 *)targetData + channel * targetSize;
                    RwUInt8       *to = temp + channel * blockSize;
                    RwUInt32       left;

                    for (left = targetSize; left; left -= blockSize) {
                        memcpy(to, from, blockSize);
                        from += blockSize;
                        to += target->numChannels * blockSize;
                    }
                }
                memcpy(targetData, temp, target->numChannels * targetSize);
                RwaFree(temp);
            }
        }
    } else {
        if (format->numChannels == 1) {
            *targetPosition = position / 36 * 128;
            result = format->dataSize / 36 * 128;
        } else if (format->numChannels == 2) {
            *targetPosition = position / 72 * 256;
            result = format->dataSize / 72 * 256;
        }
        result -= *targetPosition;
        if (targetData) {
            RwUInt32 numBlocks;

            targetData = (RwUInt8 *)targetData + *targetPosition;
            data = (const RwUInt8 *)data + position;
            memset(targetData, 0, result);
            numBlocks = format->dataSize / (format->numChannels * 36);
            if (format->numChannels == 1) {
                IMADecodeMono((const RwUInt32 *)data, (RwInt16 *)targetData, numBlocks);
            } else if (format->numChannels == 2) {
                IMADecodeStereo((const RwUInt32 *)data, (RwInt16 *)targetData, numBlocks);
            }
        }
    }
    return result;
}

// The configuration of a car's engine sound, as loaded into memory. A car's model has two (render/carmeshdraw.h's cfg): the first
// for the set with more recordings (CVehicleSoundSet::m_isHighDetail), the second for the other sets. The set in use keeps a
// pointer to its one at +0x34 (vehiclesoundset.cpp).
//
// - limits: per-parameter limits on the change between two frames (LimitParamChange, 0x1595A0);
// - groups: per sound layer, a list of curves mapping one input parameter to one output slot
//   (EvaluateCurves 0x158E30, EvaluateCurve 0x158F40).
// Pointers are stored as offsets relative to the structure that holds them and are fixed up once
// after loading (Relocate, 0x159470, called from 0x31313 with this in EDI).
#ifndef AUDIO_ENGINESOUNDCFG_H
#define AUDIO_ENGINESOUNDCFG_H

// How far an input of the engine sound may fall (min, negative) and rise (max) in one frame.
struct CParamRange { float min, max; };

// A point of a curve: at the input x the output is y.
struct CCurvePoint { float x, y; };

struct CSoundCurve                      // a curve through points, 8 bytes
{
    CCurvePoint  *points;               // +0x0 offset from this curve until relocated
    unsigned char numPoints;            // +0x4
    signed char   input;                // +0x5 index into the input parameters
    signed char   output;               // +0x6 output slot: 0 multiplies, others assign
    char          pad7;
};

struct CCurveGroup                      // the curves of one sound layer, 16 bytes
{
    unsigned __int64 id;                // +0x0 the layer's sound (a CgsID)
    CSoundCurve  *curves;               // +0x8 offset from this group until relocated
    unsigned char numCurves;            // +0xC
    unsigned char kind;                 // +0xD low 4 bits: ELayerKind, high 4 bits: the mode of a filter
    char          pad0E[2];
};

// What a layer is. Only the set with more recordings asks (CVehicleSoundBank); the others play every layer as LAYER_VOICE.
enum ELayerKind
{
    LAYER_CHANNEL = 0,                  // a recording at the car's place, on one of the sound player's 16 channels (CPlayerChannel)
    LAYER_FILTER  = 1,                  // no recording: the settings of one of the two filters (CEngineDsp)
    LAYER_VOICE   = 2                   // a recording at the car's place, on one of its ordinary voices
};

enum { CURVE_OUTPUTS = 20 };

// How the engine of one car model sounds: which recordings are mixed, and how loud and how high each is at which engine speed.
// It is part of the car's model file; its pointers are offsets until Relocate has run.
struct CEngineSoundCfg
{
    CParamRange   limits[6];            // +0x00
    char          pad30[0x3C - 0x30];
    CCurveGroup  *groups;               // +0x3C offset from this block until relocated
    unsigned char numGroups;            // +0x40

    void Relocate();
};

// Engine-sound evaluator (called by the vehicle audio update at 0x1498E2).
struct CEngineSoundEval
{
    // 0x00158E30: evaluates every group into CURVE_OUTPUTS floats per group (initialised to 1).
    // Must stay a member, although it does not use `this` (ret 0xC).
    void EvaluateCurves(const CEngineSoundCfg *cfg, const float *inputs,
                        float (*out)[CURVE_OUTPUTS]);
};

#endif

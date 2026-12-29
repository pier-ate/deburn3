// The two sound filters of the player's engine (one car has both), and the settings that drive it (src/audio/enginedspupdate.cpp). Nothing to do
// with cameras.
#ifndef CAMERA_ENGINEDSP_H
#define CAMERA_ENGINEDSP_H

#include "core/inobject.h"
#include "audio/dspfilter.h"

// A filter with its connection to the DSP: 0x74 bytes, two of them at 0x00411CD8 (= manager 0x411C20 + 0xB8;
// dspfilter.h's "+0xB8 and +0x12C").
struct SDspFilterSlot
{
    CDspFilter m_filter;                // +0x00
    int        m_index;                 // +0x54 1 or 2
    unsigned   m_count;                 // +0x58 calls of CDspFilter::Commit
    unsigned   m_period;                // +0x5C the parameters are sent every so many calls
    int        m_effects;               // +0x60 the effects object
    int        m_voice;                 // +0x64 the DSP voice the filter is heard through
    int        m_mixer;                 // +0x68
    int        m_levels;                // +0x6C takes the channel levels of m_voice
    int        m_channel;               // +0x70 its channel
    int Create(int index, void *effects, int outputBin, int inputBin);  // 0x00152800 (this=ECX, index=EAX, outputBin=EDI, effects=EBX, ret 4)
};

// The engine DSP block at 0x00411C20 (0x1526A0 creates its filters).
struct CEngineDsp
{
    void Init(void *effects);           // 0x001526A0 (this=ESI, effects=EAX): creates the two filters
    void Update();                 // 0x00152720 (this=ESI): moves both filters' voices to the slot car's position
    bool           m_active;            // +0x00 set while a race is on
    char           pad01[0xB8 - 1];
    SDspFilterSlot m_filters[2];        // +0xB8 for the first and the second LAYER_FILTER of the car's engine sound (0x411CD8)
    void          *m_effects;           // +0x1A0
    int            m_carSlot;           // +0x1A4 the car whose place Update takes (index into g_slotCars)
};
typedef char CheckSize_CEngineDsp[sizeof(CEngineDsp) == 0x1A8 ? 1 : -1];
#define g_engineDsp IN_OBJECT(g_soundMgr, 0x6910, CEngineDsp *)  // 0x00411C20

// What the curves of an engine sound's LAYER_FILTER give for one frame (CURVE_OUTPUTS floats, audio/enginesoundcfg.h), as the
// engine-sound update (0x149730) hands it to UpdateEngineDsp.
struct SDspSettings
{
    char  pad00[0x10];
    float m_mix;                        // +0x10
    float m_drive;                      // +0x14 (scaled by 1/8)
    float m_gainB;                      // +0x18
    float m_gainA;                      // +0x1C
    float m_params[13];                 // +0x20 for CDspFilter::SetParam, which uses only the first three. The 20 outputs end
                                        //       before the last one
};

// Calls into RenderWare Audio (cdecl). The names are ours.
struct CVec3f;
extern "C" void RwDspSetPosition(int handle, const CVec3f *pos);   // 0x0020BC00
extern "C" void RwDspSetValue(int handle, int value);               // 0x0020BCB0

void UpdateEngineDsp(const SDspSettings *settings, int filter);    // 0x00159240 (filter=EAX, settings=ECX)

#endif

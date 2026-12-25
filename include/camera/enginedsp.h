// Per-player engine DSP filters and the settings that drive them (camera_008, 0x159240).
// Vehicle audio despite the directory. Placeholder names.
#ifndef CAMERA_ENGINEDSP_H
#define CAMERA_ENGINEDSP_H

#include "core/inobject.h"
#include "audio/dspfilter.h"

// One player's filter slot: 0x74 bytes, two of them at 0x00411CD8 (= manager 0x411C20 + 0xB8;
// dspfilter.h's "+0xB8 and +0x12C"). The union names fields audio/dspfilter.h keeps as padding.
// TODO(merge): CDspFilter is really 0x74 bytes with m_mix (+0x38), m_driveFixed (+0x44) and
// m_mixFixed (+0x48); fold these into it and drop the union.
struct SDspFilterSlot
{
    union {
        CDspFilter m_filter;
        struct {
            char  pad00[0x38];
            float m_mix;                // +0x38
            char  pad3C[0x44 - 0x3C];   // m_gainA, m_gainB
            int   m_driveFixed;         // +0x44
            int   m_mixFixed;           // +0x48
        };
    };
    char pad[0x74 - 0x54];
    int Create(int index, void *effects, int id, int idArg);   // 0x00152800 (this=ECX, index=EAX, id=EDI, effects=EBX, ret 4)
};

// The engine DSP block at 0x00411C20 (0x1526A0 creates its filters).
struct CEngineDsp
{
    void Init(void *effects);           // 0x001526A0 (this=ESI, effects=EAX): creates the two filters (p21_aud)
    void Func_152720();                 // 0x00152720 (this=ESI): moves both players' filter handles to the slot car's position (p96_aud)
    char           pad00[0xB8];
    SDspFilterSlot m_filters[2];        // +0xB8 one per player (0x411CD8)
};
#define g_engineDsp IN_OBJECT(g_soundMgr, 0x6910, CEngineDsp *)  // 0x00411C20

// Settings record handed to UpdateEngineDsp by the engine-sound update (0x149730), from its
// entry table (kind 1).
struct SDspSettings
{
    char  pad00[0x10];
    float m_mix;                        // +0x10
    float m_drive;                      // +0x14 (scaled by 1/8)
    float m_gainB;                      // +0x18
    float m_gainA;                      // +0x1C
    float m_params[13];                 // +0x20 SetParam ids 0..12
};

// RenderWare-side DSP calls (cdecl, outside LTCG; placeholder names, p96_aud).
struct CVec3f;
extern "C" void RwDspSetPosition(int handle, const CVec3f *pos);   // 0x0020BC00
extern "C" void RwDspSetValue(int handle, int value);               // 0x0020BCB0

void UpdateEngineDsp(const SDspSettings *settings, int player);    // 0x00159240 (player=EAX, settings=ECX)

#endif

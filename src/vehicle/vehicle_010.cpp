// Vehicle model set queries (provisional; config/tu_split.csv tu 489, 0x18C260-0x18C2C0).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/defs.h"
#include "vehicle/vehiclemodelset.h"
#include "core/inobject.h"
#include <new>
#include "core/conv.h"
#include "core/basis.h"                 // LookBasisCall (0xBFB50)
#include "ai/aidriver.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "cg1/statemachine.h"
#include "ai/airoad.h"
#include "game/input.h"
#include "vehicle/vehiclemodel.h"
#include "audio/sound3d.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "camera/cameratuning.h"
#include "vehicle/crashprops.h"
#include "vehicle/vtcar.h"
#include "render/water.h"
#include "core/matrix.h"
#include "gamemodes/modes007.h"
#include "game/raceobj.h"
#include "world/worldenv.h"
#include <stddef.h>
#include <string.h>
#include "game/locks.h"
#include "app/feloadtask.h"
#include "app/racetask.h"
#include "cg1/audioengine.h"
#include "gamemodes/statustable_aae48.h"
#include "debug/entitymgr.h"
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "gamemodes/carparts.h"
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "render/graphicsmgr.h"
#include "assets/idlist.h"

// FUNCTION: 0x0018c260 ?GetAltValue@CVehicleModelSet@@
// Header inline (inlined into vehicle_009's UpdateLights); this in ECX, result in EAX.
HEADER_INLINE(int CVehicleModelSet::GetAltValue() const)

// FUNCTION: 0x0018c280
// this in EAX, three out-pointers on the stack (ret 0xC). Float to signed int: cvttss2si.
void CVehicleModelSet::GetStats(int *a, int *b, int *c) const
{
    *a = (int)m_data->m_stat[2];
    *b = (int)m_data->m_stat[1];
    *c = (int)m_data->m_stat[0];
}

// ---- from vehiclemodel.cpp (tools/filemerge.py --move) ----
// The in-use flag at +0xC5 of an AI engine voice (vehicleaudiomgr.h pads it).
struct CAIVoiceView
{
    char pad00[0xC5];
    bool m_c5;
    char pad_c6[0x168 - 0xC6];
};
// The model object as 0x18D790 sees it (vtable 0x3B11C8 family): the road-key tracking fields and the slots it calls.
class CModelSlot1
{
public:
    // esc680: 0x18D790 IS the family base's own slot 1 (esc56's dead base-class virtual: its three callers are the
    // slot-1 overrides 0x18C3B0 / 0x18C510 / 0x170820, which call it qualified; the base vtable is discarded).
    // Virtual, it keeps thiscall (this=ECX) in the whole program and the 0x18C3B0 override is the game's bare
    // `jmp`; as a plain member the whole-program link gave it this=EDI. Always call it qualified.
    virtual void S0(); virtual void Func_18D790(); virtual void S2(); virtual void S3(int a);
    virtual void Slot4();
    virtual void S5(); virtual void S6(); virtual void S7();
    virtual void Slot8(bool restart);

    char            pad10[0x30 - 0x10];
    CVec4           m_30;               // +0x30
    CVec4           m_40;               // +0x40 (the position the key is acquired for)
    char            pad50[0x10D8 - 0x50];
    int             m_10d8;             // +0x10D8
    char            pad10DC[0x1798 - 0x10DC];
    int            *m_1798;             // +0x1798
    char            pad179C[0x18C4 - 0x179C];
    CKeyHandle     *m_key;              // +0x18C4
    unsigned short  m_node;             // +0x18C8
    unsigned char   m_keyFlag;          // +0x18CA
    char            pad18CB;
    float           m_keyOut;           // +0x18CC
    int             m_18d0;             // +0x18D0
    char            pad18D4[0x18E0 - 0x18D4];
    CVec4           m_18e0;             // +0x18E0
    char            pad18F0[0x18F8 - 0x18F0];
    bool            m_18f8;             // +0x18F8
    char            pad18F9;
    bool            m_18fa;             // +0x18FA
    bool            m_18fb;             // +0x18FB
    bool            m_18fc;             // +0x18FC
    char            pad18FD[2];
    bool            m_18ff;             // +0x18FF
    char            pad1900[4];
    int             m_1904;             // +0x1904
    char            pad1908[0x1920 - 0x1908];
    int             m_1920;             // +0x1920
    char            pad1924[0x19A8 - 0x1924];
    bool            m_19a8;             // +0x19A8
    char            pad19A9[2];
    bool            m_19ab;             // +0x19AB
    char            pad19AC[0x19BC - 0x19AC];
    signed char     m_slot;             // +0x19BC
    bool            m_19bd;             // +0x19BD
    char            pad19BE[0x27D0 - 0x19BE];
    int             m_27d0;             // +0x27D0
};

// What 0x18C2C0 resets of the model object: the input record at +0x19C0 (CPlayerInput's layout).
struct CModelInputView
{
    char          pad0000[0x19C0];
    CVec4         m_19c0, m_19d0, m_19e0, m_19f0;   // +0x19C0 basis and position
    CVec4         m_1a00, m_1a10;                   // +0x1A00
    unsigned char m_throttle : 5, m_hi : 3;         // +0x1A20
    signed char   m_steer;                          // +0x1A21
    unsigned char m_gear : 3, m_f8 : 1, m_f10 : 1, m_top : 3; // +0x1A22
    bool          m_1a23, m_1a24, m_1a25, m_1a26;   // +0x1A23
    int           m_1a28;                           // +0x1A28
    char          pad1A2C[4];
    CVec4         m_1a30;                           // +0x1A30
    bool          m_1a40;                           // +0x1A40
    char          pad1A41[0x1A50 - 0x1A41];
    CVec4         m_1a50, m_1a60, m_1a70, m_1a80;   // +0x1A50
    int           m_1a90;                           // +0x1A90
    bool          m_1a94, m_1a95;                   // +0x1A94
    char          pad1A96[0x1AA0 - 0x1A96];
    bool          m_1aa0;                           // +0x1AA0
};

// FUNCTION: 0x0018c2c0
// (esc244: matches with ddc's body, the chained `m_1a94 = m_1a23 = false` and the +0x1A22 byte masked through a
// byte pointer. Earlier history, when it differed: the game stores the masked +0x1A22 byte right after +0x1A21 (before +0x1A24..0x1A28), ours after +0x1A28; tried: |= mask in place, local keep byte; esc85: five 1-bit bitfields cleared (same code), the clear before the +0x1A20/21 stores, the three stores in a forceinline helper (no change); sv47_10: char bitfields for +0x1A20/+0x1A22 in either order, the &= after +0x1A28 (all score 10), one unsigned-int bitfield word for +0x1A20..23 (15, dword and/or); sv82_10: the +0x1A20..22 group before the vector stores (47: the whole RMW moves up with it); suspect: scheduler priority from something outside this body, e.g. the original reset was an inline CPlayerInput helper; best score 10)
void C_vt_003B11C8::Slot0()
{
    CModelInputView *v = (CModelInputView *)this;
    v->m_1a94 = v->m_1a23 = false;
    v->m_1a95 = false;
    v->m_19c0 = g_vecX;
    v->m_19d0 = g_vecY;
    v->m_19e0 = g_vecZ;
    v->m_19f0 = g_vecOrigin;
    v->m_1a00 = CVec4(_mm_setzero_ps());
    v->m_1a10 = CVec4(_mm_setzero_ps());
    // esc244 (ddc): the +0x1A22 byte read before the +0x1A20/21 stores and written back masked after them
    // (gear/f8/f10 cleared, top kept) puts its store right after +0x1A21's, as the game.
    unsigned char *flags = (unsigned char *)&v->m_steer + 1;
    unsigned char keep = *flags;
    v->m_throttle = 0;
    v->m_hi = 0;
    v->m_steer = 0;
    *flags = keep & 0xE0;
    v->m_1a24 = false;
    v->m_1a25 = false;
    v->m_1a26 = false;
    v->m_1a28 = 0;
    v->m_1a30 = CVec4(_mm_setzero_ps());
    v->m_1a40 = false;
    v->m_1a50 = g_vecX;
    v->m_1a60 = g_vecY;
    v->m_1a70 = g_vecZ;
    v->m_1a80 = g_vecOrigin;
    v->m_1a90 = 0;
    v->m_1aa0 = true;
    ((CModelBase *)this)->CModelBase::Slot0();
}

// FUNCTION: 0x0018c3b0 ?Slot1@C_vt_003B11C8@@UAEXXZ
void C_vt_003B11C8::Slot1() { ((CModelSlot1 *)this)->CModelSlot1::Func_18D790(); }

// FUNCTION: 0x0018c3c0 ?Slot2@C_vt_003B11C8@@UAEXXZ
void C_vt_003B11C8::Slot2() { ((CB3AICar *)this)->Func_18DD20(); }

// FUNCTION: 0x0018c3d0
bool C_vt_003B11C8::Slot7()
{
    if (m_voice == 0) {
        // esc204: the claim is the loop's own arm (the game places it after the return and jumps back to the
        // store); `unsigned i` gives the `cmp offset,0x708; jb` exit; the set pointer gives the found arm's
        // set+i*0x168 base (flag +0x615, voice +0x550).
        CVehicleAudioAI *found;
        if (g_session != (CSnapSession *)&g_tracker && g_session != (CSnapSession *)&g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 5; i++) {
                if (!((CAIVoiceView *)&set->m_ai[i])->m_c5) {
                    ((CAIVoiceView *)&set->m_ai[i])->m_c5 = true;
                    found = &set->m_ai[i];
                    goto have;
                }
            }
        }
        found = 0;
    have:
        m_voice = found;
    }
    CVehicleAudioAI *v = m_voice;
    if (v) {
        CgsID id = *(CgsID *)&m_1970;
        return v->Init(id, m_slot);
    }
    return true;
}

// CB3OnlineGameOptionsPageStorage (g_screenMgr+0x4CEC..., 0x99510-0x9C330): the online "game setup" screen with a
// text-id / option-id list built by BuildOptionList.
#ifndef FRONTEND_ONLINE_GAMEOPTIONS_H
#define FRONTEND_ONLINE_GAMEOPTIONS_H

#include "frontend/online/onlinescreens.h"
#include "profile/calculateddata.h"

enum { ONL_NUM_VEHICLE_CLASSES = 0x43 };
extern const int g_vehicleCategory[ONL_NUM_VEHICLE_CLASSES];    // 0x0039FEA8 category 0-6 per vehicle
extern const int g_categoryTextIds[];                           // 0x0039376C (0x3BF, 0x3BE, 0x15E...)

struct COptionPair { int a, b; };

// The screen's output block (+0x0F0): packed selection bytes (bytes 3 of m_18, 1 and 3 of m_1c).
struct COptionSink
{
    char pad00[0x0c];
    int  m_0c;
    char pad10[4];
    int  m_mode;
    union { unsigned m_18; unsigned char b18[4]; };
    union { unsigned m_1c; unsigned char b1c[4]; };
    int  m_20;
    COptionPair m_24;
    void SetPair(int a, int b) { m_20 = b; m_0c = a; }
    void SetEvent(int a, int b) { m_24.a = a; m_24.b = b; }
    void OrHi(int v) { b1c[3] = 0; m_1c |= v << 24; }
    void OrMid(int v) { b1c[1] = 0; m_1c |= v << 8; }
    void OrLang(unsigned char v) { b18[3] = 0; m_18 |= v << 24; }
    void OrMid18(int v) { b18[1] = 0; m_18 |= v << 8; }
};

class CB3OnlineGameOptionsPage : public CScreen
{
public:
    void Update();
    void Release();
    void BuildOptionList();             // 0x99510 (this EAX)
    void UpdateRaceMenu();                  // 0x99B90 (this EAX)
    void UpdateCrashMenu();                  // 0x99E20 (this EAX)
    void UpdateRoadRageMenu();                  // 0x9A0D0 (this EAX)
    void ChangeTrackOption();                  // 0x9A3A0 (this EAX)
    void ChangeCrashOption();                  // 0x9A8D0 (this EAX)
    void SetupRaceOptions();                  // 0x9AFE0 (this on the stack, ret 4)
    void SetupRoadRageOptions();                  // 0x9B530 (this on the stack, ret 4)
    void SetupCrashOptions();                  // 0x9BBA0 (this EAX)

    CFeListPos m_list;                  // +0x04
    char m_pad08[0x14 - 0x08];
    unsigned char m_maxDisabled;        // +0x14 last index m_disabled covers
    char m_pad15;
    char m_pad16[2];                    // +0x16: item i's lock byte lives at 0x16 + i * 20
    const char *m_disabled;             // +0x18 per-mode "disabled" flags (or null)
    char m_pad1c[0xa0 - 0x1c];
    int  m_textIds[9];                  // +0x0A0
    int  m_optionIds[9];                // +0x0C4
    int  m_count;                       // +0x0E8
    char m_padec[0xf0 - 0xec];
    COptionSink *m_sink;                // +0x0F0
    signed char m_state;                   // +0x0F4 the screen's page (0 or 1)
    char m_padf5[0x120 - 0xf5];
    struct { int a, b; } m_pairs[8];    // +0x120
    char m_pad160[0x6e4 - 0x160];
    int  m_mode;                        // +0x6E4
    int  m_region;
    int  m_trackChoice;                         // index into m_pairs
    int  m_numLaps;
    int  m_carClass;                         // index into m_optionIds
    int  m_otherCarClass;                         // index into m_optionIds
    int  m_infiniteBoost;
    char m_pad700;
    bool m_randomRegion;
    bool m_randomTrack;
    char m_pad703[0x708 - 0x703];       // (up to the next screen of g_screenMgr)
    bool ItemLocked(int i) const { return ((const char *)this)[0x16 + i * 20] != 0; }
};
void __stdcall SelectOnlineTrack(CB3OnlineGameOptionsPage *screen, CgsID id);   // 0x9BF20 (ret 0xC; id as two stack dwords)
#endif

// C_vt_003ABECC (g_screenMgr+0x4CEC..., 0x99510-0x9C330): the online "game setup" screen with a
// text-id / option-id list built by BuildOptionList. Layout is provisional (placeholders).
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABECC_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABECC_H

#include "frontend/online/onlinescreens.h"

enum { ONL_NUM_VEHICLE_CLASSES = 0x43 };
extern const int g_vehicleCategory[ONL_NUM_VEHICLE_CLASSES];    // 0x0039FEA8 category 0-6 per vehicle
extern bool      g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];    // 0x0044CFC8 (bytes)
extern const int g_categoryTextIds[];                           // 0x0039376C (0x3BF, 0x3BE, 0x15E...)

class COnlineScreen3ABECC : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void BuildOptionList();             // 0x99510 (this EAX)
    void Func_99B90();                  // 0x99B90 (this EAX)
    void Func_99E20();                  // 0x99E20 (this EAX)
    void Func_9A0D0();                  // 0x9A0D0 (this EAX)
    void Func_9A3A0();                  // 0x9A3A0 (this EAX)
    void Func_9A8D0();                  // 0x9A8D0 (this EAX)

    char m_pad04[0xa0 - 0x04];
    int  m_textIds[9];                  // +0x0A0
    int  m_optionIds[9];                // +0x0C4
    int  m_count;                       // +0x0E8
    char m_padec[0xf4 - 0xec];
    signed char m_f4;                   // +0x0F4 the screen's page (0 or 1)
    char m_padf5[0x6e4 - 0xf5];
    int  m_mode;                        // +0x6E4
};
#endif

// Online screen C_vt_003ABECC (config/tu_split.csv tu 256, 0x99510-0x9C330; no .CRT$XCU segment).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABECC.h"

// FUNCTION: 0x00099510 ?BuildOptionList@COnlineScreen3ABECC@@
// Builds the list of selectable categories: two fixed entries, then every vehicle category (2-8)
// that has at least one unlocked vehicle (category 8 is hidden in modes 0 and 1).
void COnlineScreen3ABECC::BuildOptionList()
{
    m_count = 0;
    m_textIds[m_count] = 0x3bf;
    m_optionIds[m_count] = 0;
    m_count++;
    m_textIds[m_count] = 0x3be;
    m_optionIds[m_count] = 1;
    m_count++;
    int cat = 0;
    do {
        int id = cat + 2;
        if (cat != 7) {
            int i = 0;
            do {
                if (g_vehicleCategory[i] == cat && g_vehicleUnlocked[i]) goto add;
                i++;
            } while (i < ONL_NUM_VEHICLE_CLASSES);
            continue;
        }
    add:
        int mode = m_mode;
        if (id != 8 || (mode != 0 && mode != 1)) {
            m_textIds[m_count] = g_categoryTextIds[id];
            m_optionIds[m_count] = id;
            m_count++;
        }
    } while (++cat < 7);
}

// FUNCTION: 0x00099b20 ?Slot0@COnlineScreen3ABECC@@ (NONMATCHING block structure and and-esp frame match, but our callees take this in ECX where the game passes EAX (mov eax,ecx); tried: this stored first, ECX shift-busy, field-load first use, aligned frames in callees/callers)
void COnlineScreen3ABECC::Slot0()
{
    if (g_feScreenPhase == 5) {
        switch (m_f4) {
        case 1:
            if (m_mode == 1 || m_mode == 0)
                Func_9A3A0();
            else
                Func_9A8D0();
            break;
        case 0:
            if (m_mode == 1)
                Func_9A0D0();
            else if (m_mode == 0)
                Func_99B90();
            else
                Func_99E20();
            break;
        }
    }
}

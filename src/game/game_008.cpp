// Status table getter (config/tu_split.csv tu 16, 0x196F0-0x198E0). See include/game/statustable.h.
#include "game/statustable.h"

// FUNCTION: 0x000196f0
int CStatusTable::GetValue(int type)
{
    switch (type) {
    case 0:
        return m_rec054.size;
    case 1:
        if (mode == 0)
            return m_rec8e4[0].size;
        if (mode == 2)
            return m_rec424[0].size;
        return m_rec104[0].size;
    case 2:
        if (mode == 2)
            return m_rec824[0].size;
        return m_rec364[0].size;
    case 3:
        if (mode == 0)
            return m_rec914.size;
        if (mode == 2)
            return m_rec484.size;
        return m_rec164.size;
    case 5:
        if (mode == 0)
            return m_rec934.size;
        if (mode == 2)
            return m_rec494.size;
        return m_rec174.size;
    case 6:
        if (mode == 2)
            return m_rec4a4[0].size;
        return m_rec184[0].size;
    case 7:
        if (mode == 2)
            return m_rec5d4[0].size;
        return m_rec224[0].size;
    case 8:
        return m_rec064.size;
    case 9:
        if (mode == 2)
            return m_rec804.size;
        return m_rec344.size;
    case 10:
        return m_rec014.size;
    case 11:
        return m_rec024.size;
    case 13:
        if (mode == 2)
            return m_rec814.size;
        return m_rec354.size;
    case 12:
        return m_rec034.size;
    case 14:
        return m_rec004.size;
    case 15:
        return m_rec044.size;
    case 16:
        return m_rec944.size;
    case 17:
        return m_rec964.size;
    case 20:
        return m_rec954.size;
    case 18:
        return m_rec974.size;
    case 19:
        return m_rec904.size;
    case 21:
        return m_rec074[0].size;
    case 22:
        return m_rec074[8].size;
    }
    return -1;
}

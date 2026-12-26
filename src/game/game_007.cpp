// Status table setter (config/tu_split.csv tu 15, 0x19460-0x196F0). See include/game/statustable.h.
#include "game/statustable.h"

// FUNCTION: 0x00019460
void CStatusTable::SetDone(int type, int index)
{
    switch (type) {
    case 0:
        m_rec054.busy = kStatusDone;
        break;
    case 1:
        if (mode == 0)
            m_rec8e4[index].busy = kStatusDone;
        else if (mode == 2)
            m_rec424[index].busy = kStatusDone;
        else
            m_rec104[index].busy = kStatusDone;
        break;
    case 2:
        if (mode == 2)
            m_rec824[index].busy = kStatusDone;
        else
            m_rec364[index].busy = kStatusDone;
        break;
    case 3:
        if (mode == 0)
            m_rec914.busy = kStatusDone;
        else if (mode == 2)
            m_rec484.busy = kStatusDone;
        else
            m_rec164.busy = kStatusDone;
        break;
    case 5:
        if (mode == 0)
            m_rec934.busy = kStatusDone;
        else if (mode == 2)
            m_rec494.busy = kStatusDone;
        else
            m_rec174.busy = kStatusDone;
        break;
    case 6:
        if (mode == 2)
            m_rec4a4[index].busy = kStatusDone;
        else
            m_rec184[index].busy = kStatusDone;
        break;
    case 7:
        if (mode == 2)
            m_rec5d4[index].busy = kStatusDone;
        else
            m_rec224[index].busy = kStatusDone;
        break;
    case 8:
        m_rec064.busy = kStatusDone;
        break;
    case 9:
        if (mode == 2)
            m_rec804.busy = kStatusDone;
        else
            m_rec344.busy = kStatusDone;
        break;
    case 10:
        m_rec014.busy = kStatusDone;
        break;
    case 11:
        m_rec024.busy = kStatusDone;
        break;
    case 13:
        if (mode == 2)
            m_rec814.busy = kStatusDone;
        else
            m_rec354.busy = kStatusDone;
        break;
    case 12:
        m_rec034.busy = kStatusDone;
        break;
    case 14:
        m_rec004.busy = kStatusDone;
        break;
    case 15:
        m_rec044.busy = kStatusDone;
        break;
    case 16:
        m_rec944.busy = kStatusDone;
        break;
    case 17:
        m_rec964.busy = kStatusDone;
        break;
    case 20:
        m_rec954.busy = kStatusDone;
        break;
    case 18:
        m_rec974.busy = kStatusDone;
        break;
    case 19:
        m_rec904.busy = kStatusDone;
        break;
    case 21:
        m_rec074[index].busy = kStatusDone;
        break;
    case 22:
        m_rec074[8].busy = kStatusDone;
        break;
    }
}

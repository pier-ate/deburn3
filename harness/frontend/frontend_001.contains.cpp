#include "assets/idlist.h"
bool CIdList::Contains(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}


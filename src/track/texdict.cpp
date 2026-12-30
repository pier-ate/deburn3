// Finds a texture by its name; render, HUD and front end use it (include/track/texdict.h).
#include "hud/hudwidget.h"

extern "C" int __cdecl _stricmp(const char *a, const char *b);

// FUNCTION: 0x0002ddf0
CGtTexture *CTexDict::Find(const char *name)
{
    for (int i = 0; i < count; i++) {
        CGtTexture *t = entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}

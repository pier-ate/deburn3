// PC port: the XBE's .CRT$XCU dynamic initialisers, replayed at start-up (docs/research/pc-port.md "Port data").
//
// port/platform/xcueval.cpp evaluates the XBE's ~14,000 initialisers at start-up (constant float expressions VC 7.1
// computed at run time, decoded from the user's default.xbe; before xcu1 tools/portxcu.py did it at build time):
// an ordered list of {address, value, size} writes with the constructor entries as markers (size 0, address = the
// initialiser). PortXcuReplay() (called by the start-up fill in port/platform/xbedata.cpp, .CRT$XCB, after the
// image copy and the pointer redirection, before the port's own C++ initialisers) performs the writes in table
// order and runs each constructor at its place with the port's compiled version from src/ (ordinary conventions;
// the Xbox wrappers pass `this` in a register). The build carries addresses and calls only.
#include <port/xbedata.h>
#include <port/xcueval.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <new>

#include "audio/vehicleaudiomgr.h"
#include "world/entitylayout.h"
#include "world/entitymgr.h"
#include "fx/fxtypes.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "game/gameobj.h"
#include "hud/hudwidget.h"
#include "net/netsession_min.h"


static float XbeFloat(unsigned va)
{
    float f;
    memcpy(&f, PortXbeAddress(va), 4);
    return f;
}

// The 8 constructor entries (each Xbox wrapper loads `this` into a register and calls the constructor body;
// the destructors it registers with atexit are not needed).
static bool Construct(unsigned initialiser)
{
    switch (initialiser) {
    case 0x257580:   // mov esi,0x4A71A0; call 0x15790: g_game
        ConstructGame((CB3Game *)PortXbeAddress(0x4A71A0));
        return true;
    case 0x266790: { // 0x54F800 = MakeUVRect(topLeft, size, texSize) (buttonprompt.cpp's s_buttonUV; the port's own
                     // copy of that static is constructed by its TU's initialiser)
        float tex = XbeFloat(0x3B17C8), size = XbeFloat(0x3B1E24), tl = XbeFloat(0x3B168C);
        CUVRect r = MakeUVRect(CVec2(tl, tl), CVec2(size, size), CVec2(tex, tex));
        memcpy(PortXbeAddress(0x54F800), &r, sizeof r);
        return true;
    }
    case 0x269510:   // mov eax,0x54FF30; jmp 0x603A0: g_widgetMgr
        new (PortXbeAddress(0x54FF30)) CWidgetMgr;
        return true;
    case 0x26AED0:   // mov eax,0x559390; jmp 0x63B80: g_screenMgr
        new (PortXbeAddress(0x559390)) CScreenMgr;
        return true;
    case 0x26B320:   // mov eax,0x567170; jmp 0x64230: g_menuFlow
        new (PortXbeAddress(0x567170)) CB3MenuFlowFSM;
        return true;
    case 0x2B7CD0:   // mov ebx,0x572980; call 0xFC3D0: g_netSession
        new (PortXbeAddress(0x572980)) CNetSession;
        return true;
    case 0x2BB180:   // mov esi,0x40E120; call 0x134F80: g_vehicleAudioMgr
        new (PortXbeAddress(0x40E120)) CVehicleAudioMgr;
        return true;
    case 0x2CB2E0:   // mov esi,0x60EA00; call 0x1A9930: g_world's entity layout
        new (PortXbeAddress(0x60EA00)) SEntityLayout;
        // The original constructor (and 0x1A99F0's vector-constructor-iterator calls) store the game classes'
        // vtables; entitymgr.h's placeholder types give the port's objects placeholder vtables instead (the AI
        // drivers / front-end show cars at +0x130790 got CEntTypeC's, whose slot 0 is an empty V0: the car view
        // then read an unloaded model). Store the XBE's vtables, as the MVP link did (entitymgr.cpp B3_MVP
        // SEntityMgrInit): their slots were redirected to the port's functions at start-up.
        {
            static const struct { unsigned off, count, stride, vtbl; } kVtables[] = {
                {0x3C910 + 0x1CB80, 2, 0x4AD0, 0x3B1160},  {0x3C910 + 0x26120, 5, 0x1580, 0x3B1240},
                {0x3C910 + 0x2CCA0, 5, 0x1560, 0x3B1138},  {0x3C910 + 0x33780, 0x40, 0x2430, 0x3B11EC},
                {0x3C910 + 0xC4380, 0x20, 0x780, 0x3B1120}, {0x3C910 + 0xD3380, 0x40, 0x4E0, 0x3B1108},
                {0x12B7D0, 2, 0x27E0, 0x3B11A0},            {0x130790, 5, 0x2470, 0x3B1204},
                {0x13BDC0, 5, 0x1AB0, 0x3B11C8},
            };
            for (const auto &v : kVtables)
                for (unsigned i = 0; i < v.count; i++)
                    *(void **)PortXbeAddress(0x60EA00 + v.off + i * v.stride) = PortXbeAddress(v.vtbl);
        }
        // the layout's +0x12B260 member is the Crash Breaker state (g_breakerState 0x739C60, vtable 0x3B122C):
        // entitymgr.h's placeholder CEntTypeA has one virtual, the game calls slot 1 (Init 0x17D790) through it
        // (PrepareWorld): give it the real class's port vtable (default-init: only the vptr is written)
        new (PortXbeAddress(0x739C60)) CB3CrashScore;
        return true;
    }
    return false;
}

void PortXcuReplay(unsigned *writes, unsigned *ctors)
{
    *writes = *ctors = 0;
    const std::vector<PortXcuWrite> &table = PortXcuResult();
    for (size_t i = 0; i < table.size(); i++) {
        const PortXcuWrite &w = table[i];
        if (w.size == 0) {
            if (!Construct(w.addr)) {
                fprintf(stderr, "deburn3: TRAP: dynamic initialiser 0x%06X (a constructor) is not ported yet\n", w.addr);
                fflush(stderr);
                abort();
            }
            ++*ctors;
            continue;
        }
        void *dst = PortXbeAddress(w.addr);
        if (!dst)
            continue;
        unsigned v = w.value;
        if (w.size & 0x100) {
            v = (unsigned)(size_t)PortXbeAddress(w.value);
            if (!v)
                v = w.value;
        }
        memcpy(dst, &v, w.size & 0xFF);
        ++*writes;
    }
}

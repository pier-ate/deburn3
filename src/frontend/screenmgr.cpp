// Front-end screen manager TU (config/tu_split.csv tu 120, 0x63B80-0x63F50, .CRT$XCU segment 113).
// Owns g_screenMgr, the single instance of every front-end screen class.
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#define SCREENMGR_REAL_SCREENS          // p5x: see frontend/online/screenclasses.h
#include "frontend/screenmgr.h"

#ifndef B3_MVP
CScreenMgr g_screenMgr;                 // 0x00559390, constructed by this TU's .CRT$XCU segment 113
#else
// MVP boot build (tools/mvplink.py): g_screenMgr stays in the original .data blob. It is a hull: g_fe_559F8C
// (+0xBFC), g_tagsHidden, g_fe_55BD84 and a dozen more declared globals live inside it. The XCU entry 0x26AED0 runs
// the constructor 0x63B80, which only stores the member vtables; this initialiser stores the same (offset, vtable)
// pairs (99 stores, from the disassembly of 0x63B80-0x63F41).
extern CScreenMgr g_screenMgr;          // 0x00559390
extern "C" const void *const vtbl_3ABDE4[];
extern "C" const void *const vtbl_3ABDEC[];
extern "C" const void *const vtbl_3ABDF4[];
extern "C" const void *const vtbl_3ABDFC[];
extern "C" const void *const vtbl_3ABE04[];
extern "C" const void *const vtbl_3ABE0C[];
extern "C" const void *const vtbl_3ABE14[];
extern "C" const void *const vtbl_3ABE1C[];
extern "C" const void *const vtbl_3ABE24[];
extern "C" const void *const vtbl_3ABE2C[];
extern "C" const void *const vtbl_3ABE34[];
extern "C" const void *const vtbl_3ABE3C[];
extern "C" const void *const vtbl_3ABE44[];
extern "C" const void *const vtbl_3ABE4C[];
extern "C" const void *const vtbl_3ABE54[];
extern "C" const void *const vtbl_3ABE5C[];
extern "C" const void *const vtbl_3ABE64[];
extern "C" const void *const vtbl_3ABE6C[];
extern "C" const void *const vtbl_3ABE74[];
extern "C" const void *const vtbl_3ABE7C[];
extern "C" const void *const vtbl_3ABE84[];
extern "C" const void *const vtbl_3ABE8C[];
extern "C" const void *const vtbl_3ABE94[];
extern "C" const void *const vtbl_3ABE9C[];
extern "C" const void *const vtbl_3ABEA4[];
extern "C" const void *const vtbl_3ABEB4[];
extern "C" const void *const vtbl_3ABEBC[];
extern "C" const void *const vtbl_3ABEC4[];
extern "C" const void *const vtbl_3ABECC[];
extern "C" const void *const vtbl_3ABED4[];
extern "C" const void *const vtbl_3ABEDC[];
extern "C" const void *const vtbl_3ABEE4[];
extern "C" const void *const vtbl_3ABEEC[];
extern "C" const void *const vtbl_3ABEF4[];
extern "C" const void *const vtbl_3ABEFC[];
extern "C" const void *const vtbl_3ABF04[];
extern "C" const void *const vtbl_3ABF14[];
extern "C" const void *const vtbl_3ABF1C[];
extern "C" const void *const vtbl_3ABF24[];
extern "C" const void *const vtbl_3ABF34[];
extern "C" const void *const vtbl_3ABF3C[];
extern "C" const void *const vtbl_3ABF44[];
extern "C" const void *const vtbl_3ABF4C[];
extern "C" const void *const vtbl_3ABF54[];
extern "C" const void *const vtbl_3ABF5C[];
extern "C" const void *const vtbl_3ABF64[];
extern "C" const void *const vtbl_3ABF74[];
extern "C" const void *const vtbl_3ABF7C[];
extern "C" const void *const vtbl_3ABF84[];
extern "C" const void *const vtbl_3ABF94[];
extern "C" const void *const vtbl_3ABF9C[];
extern "C" const void *const vtbl_3ABFA4[];
extern "C" const void *const vtbl_3ABFAC[];
extern "C" const void *const vtbl_3ABFB4[];
extern "C" const void *const vtbl_3ABFBC[];
extern "C" const void *const vtbl_3ABFC4[];
extern "C" const void *const vtbl_3ABFD4[];
extern "C" const void *const vtbl_3ABFDC[];
extern "C" const void *const vtbl_3ABFE4[];
extern "C" const void *const vtbl_3ABFEC[];
extern "C" const void *const vtbl_3ABFF4[];
extern "C" const void *const vtbl_3ABFFC[];
extern "C" const void *const vtbl_3AC004[];
extern "C" const void *const vtbl_3AC00C[];
extern "C" const void *const vtbl_3AC014[];
extern "C" const void *const vtbl_3AC01C[];
extern "C" const void *const vtbl_3AC02C[];
extern "C" const void *const vtbl_3AC034[];
extern "C" const void *const vtbl_3AC03C[];
extern "C" const void *const vtbl_3AC044[];
extern "C" const void *const vtbl_3AC04C[];
extern "C" const void *const vtbl_3AC054[];
extern "C" const void *const vtbl_3AC05C[];
extern "C" const void *const vtbl_3AC064[];
extern "C" const void *const vtbl_3AC06C[];
extern "C" const void *const vtbl_3AC074[];
extern "C" const void *const vtbl_3AC084[];
extern "C" const void *const vtbl_3AC08C[];
extern "C" const void *const vtbl_3AC094[];
extern "C" const void *const vtbl_3AC09C[];
extern "C" const void *const vtbl_3AC0A4[];
extern "C" const void *const vtbl_3AC0B0[];
extern "C" const void *const vtbl_3AC0B8[];
extern "C" const void *const vtbl_3AC0C0[];
extern "C" const void *const vtbl_3AC0C8[];
extern "C" const void *const vtbl_3AC0D0[];
extern "C" const void *const vtbl_3AC0D8[];
extern "C" const void *const vtbl_3AC0E0[];
extern "C" const void *const vtbl_3AC0E8[];
extern "C" const void *const vtbl_3AC0F0[];
extern "C" const void *const vtbl_3AC0F8[];
static const struct SScreenVt { unsigned off; const void *const *vt; } s_screenVts[] = {
    {0x0, vtbl_3ABFEC},
    {0x54, vtbl_3ABEEC},
    {0xC0, vtbl_3ABF74},
    {0xC4, vtbl_3ABF24},
    {0xD4, vtbl_3AC074},
    {0xEC, vtbl_3AC074},
    {0x104, vtbl_3AC074},
    {0x11C, vtbl_3AC074},
    {0x134, vtbl_3ABF64},
    {0x14C, vtbl_3AC01C},
    {0x158, vtbl_3AC01C},
    {0x164, vtbl_3AC01C},
    {0x170, vtbl_3AC01C},
    {0x214, vtbl_3ABE1C},
    {0x2B8, vtbl_3AC044},
    {0x2F0, vtbl_3ABEE4},
    {0xB40, vtbl_3AC0E0},
    {0xBFC, vtbl_3AC014},
    {0xC0C, vtbl_3AC054},
    {0xC14, vtbl_3AC00C},
    {0xC18, vtbl_3ABEA4},
    {0xC58, vtbl_3ABFC4},
    {0xCA0, vtbl_3ABF04},
    {0xCE0, vtbl_3AC0D8},
    {0xD10, vtbl_3ABE6C},
    {0xD1C, vtbl_3ABE0C},
    {0xD28, vtbl_3ABE3C},
    {0xD78, vtbl_3ABEDC},
    {0xD88, vtbl_3AC064},
    {0xD90, vtbl_3AC0A4},
    {0xF0C, vtbl_3ABDE4},
    {0xF14, vtbl_3ABFBC},
    {0xF98, vtbl_3ABEC4},
    {0xFF0, vtbl_3ABE24},
    {0xFF8, vtbl_3ABFB4},
    {0x1004, vtbl_3ABF44},
    {0x1030, vtbl_3ABE9C},
    {0x1068, vtbl_3AC004},
    {0x1078, vtbl_3ABF5C},
    {0x1090, vtbl_3AC03C},
    {0x10A0, vtbl_3ABEB4},
    {0x17D0, vtbl_3ABE5C},
    {0x17D8, vtbl_3AC0B0},
    {0x17E4, vtbl_3ABF54},
    {0x180C, vtbl_3AC09C},
    {0x1810, vtbl_3ABEF4},
    {0x1834, vtbl_3AC0C8},
    {0x185C, vtbl_3ABFD4},
    {0x18B4, vtbl_3AC04C},
    {0x18F0, vtbl_3ABED4},
    {0x22C0, vtbl_3AC0D0},
    {0x2320, vtbl_3AC05C},
    {0x2324, vtbl_3ABFE4},
    {0x2340, vtbl_3ABF1C},
    {0x2A08, vtbl_3AC0F8},
    {0x30D0, vtbl_3ABE2C},
    {0x3174, vtbl_3ABE4C},
    {0x3184, vtbl_3AC0E8},
    {0x3194, vtbl_3ABFDC},
    {0x31E4, vtbl_3ABF14},
    {0x3200, vtbl_3AC034},
    {0x3294, vtbl_3ABF7C},
    {0x3304, vtbl_3ABEBC},
    {0x37D0, vtbl_3ABFF4},
    {0x37E0, vtbl_3ABF4C},
    {0x37E4, vtbl_3ABEFC},
    {0x37F4, vtbl_3ABE94},
    {0x37F8, vtbl_3AC06C},
    {0x3810, vtbl_3ABF34},
    {0x4BC0, vtbl_3ABDFC},
    {0x4BFC, vtbl_3ABE54},
    {0x4CEC, vtbl_3ABE8C},
    {0x4D20, vtbl_3ABE7C},
    {0x6840, vtbl_3ABE44},
    {0x684C, vtbl_3ABE34},
    {0x6BE0, vtbl_3ABE04},
    {0x6C3C, vtbl_3AC0C0},
    {0x6C5C, vtbl_3ABF94},
    {0x6DBC, vtbl_3ABDEC},
    {0x6DF4, vtbl_3ABE14},
    {0x6E20, vtbl_3AC084},
    {0x6E40, vtbl_3ABF9C},
    {0x7D70, vtbl_3AC08C},
    {0x9500, vtbl_3AC084},
    {0x9518, vtbl_3ABFA4},
    {0x9550, vtbl_3ABE74},
    {0xAEA0, vtbl_3AC0B8},
    {0xAEF4, vtbl_3AC02C},
    {0xAFC0, vtbl_3ABF3C},
    {0xB0A8, vtbl_3ABFAC},
    {0xB100, vtbl_3ABDF4},
    {0xB570, vtbl_3ABECC},
    {0xBC78, vtbl_3ABFFC},
    {0xBC7C, vtbl_3ABFFC},
    {0xBC80, vtbl_3ABF84},
    {0xBCD0, vtbl_3ABE64},
    {0xBDA0, vtbl_3AC094},
    {0xC9C0, vtbl_3ABE84},
    {0xD020, vtbl_3AC0F0},
};
static struct SScreenMgrInit
{
    SScreenMgrInit()
    {
        for (unsigned i = 0; i < sizeof(s_screenVts) / sizeof(s_screenVts[0]); i++)
            *(const void *const **)((char *)&g_screenMgr + s_screenVts[i].off) = s_screenVts[i].vt;
    }
} s_screenMgrInit;
#endif

// FUNCTION: 0x00063b80 ??0CScreenMgr@@
// Only installs the member vtables; called from the dynamic initialiser 0x26AED0 (this in EAX).
CScreenMgr::CScreenMgr()
{
}

// p5x: the screens' empty virtuals. The game's vtable slots hold 0x20CD0, the `ret` to which the linker folded every empty function without
// arguments (NullFunction); they stand here, where the vtables are written (in the original probably empty bodies in the class definitions).
void C_vt_003ABDE4::Slot1() {}
void C_vt_003ABDEC::Slot1() {}
void C_vt_003ABDFC::Slot1() {}
void C_vt_003ABE04::Slot1() {}
void C_vt_003ABE0C::Slot1() {}
void C_vt_003ABE14::Slot1() {}
void C_vt_003ABE24::Slot1() {}
void C_vt_003ABE2C::Slot1() {}
void C_vt_003ABE34::Slot1() {}
void C_vt_003ABE3C::Slot1() {}
void C_vt_003ABE44::Slot1() {}
void C_vt_003ABE54::Slot1() {}
void C_vt_003ABE5C::Slot1() {}
void C_vt_003ABE64::Slot1() {}
void C_vt_003ABE6C::Slot1() {}
void C_vt_003ABE74::Slot1() {}
void C_vt_003ABE7C::Slot1() {}
void C_vt_003ABE84::Slot1() {}
void C_vt_003ABE8C::Slot1() {}
void C_vt_003ABE94::Slot1() {}
void C_vt_003ABE9C::Slot1() {}
void C_vt_003ABEA4::Slot1() {}
void C_vt_003ABEB4::Slot1() {}
void C_vt_003ABEBC::Slot1() {}
void C_vt_003ABEC4::Slot1() {}
void C_vt_003ABECC::Slot1() {}
void C_vt_003ABEDC::Slot1() {}
void C_vt_003ABEE4::Slot1() {}
void C_vt_003ABEFC::Slot1() {}
void C_vt_003ABF04::Slot1() {}
void C_vt_003ABF14::Slot1() {}
void C_vt_003ABF1C::Slot1() {}
void C_vt_003ABF24::Slot0() {}
void C_vt_003ABF24::Slot1() {}
void C_vt_003ABF44::Slot1() {}
void C_vt_003ABF4C::Slot1() {}
void C_vt_003ABF5C::Slot1() {}
void C_vt_003ABF64::Slot2() {}
void C_vt_003ABF74::Slot1() {}
void C_vt_003ABF7C::Slot1() {}
void C_vt_003ABF84::Slot1() {}
void C_vt_003ABF94::Slot1() {}
void C_vt_003ABF9C::Slot1() {}
void C_vt_003ABFAC::Slot1() {}
void C_vt_003ABFBC::Slot1() {}
void C_vt_003ABFC4::Slot1() {}
void C_vt_003ABFDC::Slot1() {}
void C_vt_003ABFE4::Slot1() {}
void C_vt_003ABFEC::Slot1() {}
void C_vt_003ABFFC::Slot0() {}
void C_vt_003ABFFC::Slot1() {}
void C_vt_003ABFFC_2::Slot0() {}
void C_vt_003ABFFC_2::Slot1() {}
void C_vt_003AC004::Slot1() {}
void C_vt_003AC00C::Slot1() {}
void C_vt_003AC014::Slot1() {}
void C_vt_003AC01C::Slot2() {}
void C_vt_003AC02C::Slot1() {}
void C_vt_003AC04C::Slot1() {}
void C_vt_003AC054::Slot1() {}
void C_vt_003AC05C::Slot1() {}
void C_vt_003AC06C::Slot1() {}
void C_vt_003AC074::Slot2() {}
void C_vt_003AC084::Slot1() {}
void C_vt_003AC08C::Slot1() {}
void C_vt_003AC094::Slot1() {}
void C_vt_003AC09C::Slot1() {}
void C_vt_003AC0A4::Slot1() {}
void C_vt_003AC0B8::Slot1() {}
void C_vt_003AC0C8::Slot1() {}
void C_vt_003AC0E0::Slot1() {}
void C_vt_003AC0F0::Slot1() {}
void C_vt_003AC0F8::Slot1() {}

#ifdef B3_WHOLE_PROGRAM
// p5x: slots whose function has its body under another class. The original wrote each class's own copy and the linker folded them (0x7F9C0 is a
// tail jump to ResetSaveFlows, 0xA1AB0 clears the lobby's buddy callback); 0xA57A0 is FreeBuffers itself.
#pragma comment(linker, "/alternatename:?Slot1@C_vt_003ABE4C@@UAEXXZ=?Slot1@C_vt_003AC0E8@@UAEXXZ")            // 0x7F9C0
#pragma comment(linker, "/alternatename:?Slot1@C_vt_003ABF54@@UAEXXZ=?Slot1@C_vt_003AC0E8@@UAEXXZ")            // 0x7F9C0
#pragma comment(linker, "/alternatename:?Slot1@C_vt_003AC0B0@@UAEXXZ=?Slot1@C_vt_003AC0E8@@UAEXXZ")            // 0x7F9C0
#pragma comment(linker, "/alternatename:?Slot1@COnlineScreen3ABDF4@@UAEXXZ=?Slot1@CB3OnlineLobbyPage@@UAEXXZ") // 0xA1AB0
#pragma comment(linker, "/alternatename:?Slot1@COnlineScreen3AC0C0@@UAEXXZ=?FreeBuffers@COnlineScreen3AC0C0@@QAEXXZ")  // 0xA57A0
#pragma comment(linker, "/alternatename:?Slot3@C_vt_003ABEA4@@UAEXH@Z=?Slot3@C_vt_003ABF04@@UAEXH@Z")          // 0x8A2F0
#pragma comment(linker, "/alternatename:?Slot3@C_vt_003ABFC4@@UAEXH@Z=?Slot3@C_vt_003ABF04@@UAEXH@Z")          // 0x8A2F0
#pragma comment(linker, "/alternatename:?Slot0@C_vt_003ABF04@@UAEXXZ=?Slot0@C_vt_003ABEA4@@UAEXXZ")            // 0x88CC0
#pragma comment(linker, "/alternatename:?Slot0@C_vt_003ABFC4@@UAEXXZ=?Slot0@COnlineScreen3ABF84@@UAEXXZ")      // 0x96A90
#pragma comment(linker, "/alternatename:?Slot0@C_vt_003AC064@@UAEXXZ=?Slot0@C_vt_003ABE94@@UAEXXZ")            // 0x8D6C0
#pragma comment(linker, "/alternatename:?Slot1@C_vt_003AC064@@UAEXXZ=?V00@C_vt_003A93D0@@UAEXXZ")              // 0x15B160
#endif

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
#define g_tagsHidden IN_OBJECT(g_screenMgr, 0xf06, bool *)  // 0x0055A296
#ifndef B3_MVP  // inside the g_screenMgr hull: the blob copy under B3_MVP
#endif
// ==== end datadefs ====

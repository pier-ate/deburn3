// Stand-ins for src/frontend/online/C_vt_003ABF34.cpp's BuildGameOptionsText (0xA3D80): the string
// concatenation, the track/vehicle index lookups and the .rdata text-id tables.
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "cg1/wstring.h"
#include "assets/vehicledb.h"
#include "assets/events.h"
#include "common/conv.h"

static void (*volatile g_optClob)();
static volatile int g_optSink[8];
static void *volatile g_optEsc[4];

// 0x1B2EA0 WStrNCat: dst=EAX, src=ECX, size on the stack (caller-pop); writes through dst, returns the end.
UTF16 *WStrNCat(UTF16 *dst, int size, const UTF16 *src)
{
    CONV_STACK(size);
    g_optEsc[0] = (void *)src;
    g_optEsc[1] = dst;
    dst[0] = 1;
    g_optSink[1] = size;
    g_optClob();
    return (UTF16 *)g_optEsc[2];
}
// 0x157720 / 0x158640: the id (two stack dwords) is all they read; caller pops.
// esc359: the game's leaf shape (both id halves vs a table, no call) was neutral (TU 2810 = 2810): not kept.
int FindVehicleIndex(CgsID id) { g_optSink[2] = (int)id; g_optClob(); return g_optSink[3]; }
int FindTrackIndex(CgsID id) { g_optSink[4] = (int)id; g_optClob(); return g_optSink[5]; }

extern const int g_fe_modeTextIds[] = { 0x2c5, 0x2c8, 0x2ca, 0x2c6, 0x2c9 };
extern const int g_fe_limitTextIds[] = { 0xc6d, 0x3be, 0x15e, 0x15f, 0x160, 0x161, 0x162, 0x163, 0x164 };
extern const int g_optionTextIds[36] = { 0x524, 0x525, 0x526, 0x527, 0x522 };

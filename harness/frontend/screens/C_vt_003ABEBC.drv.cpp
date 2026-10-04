// Harness driver for src/frontend/screens/C_vt_003ABEBC.cpp.
#include "frontend/vehiclepick.h"
#include "frontend/randomunlock.h"
#include "assets/vehicledb.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "core/conv.h"

UTF16        *g_feTextHeap;
CTextBank    *g_textBank;
UTF16         g_minusSign = '-';
UTF16        *g_texts[2];

// 0x1B2EF0 IntToWStr stand-in: dst=EAX, value=ECX, minDigits/separator on the stack, cdecl; a leaf.
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    UTF16 digits[16];
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length++] = (UTF16)(value - rest * 10 + '0');
        value = rest;
    } while (value != 0 && length < 12);
    for (int i = length; i < minDigits; i++)
        *dst++ = '0';
    while (length > 0)
        *dst++ = digits[--length] + separator;
    *dst = 0;
    return dst;
}

UTF16 *FormatVehicleSlotText(int index);

const CgsID g_vehicleIds[kNumVehicleIds] = { 1, 2, 3 };    // 0x0039D870

// 0x8D630 PickRandomUnlocked: no arguments, u64 in EDX:EAX (tail-jumped from 0x74640).
static unsigned volatile g_pickSeed;
CgsID PickRandomUnlocked()
{
    CgsID id = g_pickSeed;
    return id;
}

SVehiclePick g_picker;                  // 0x0055C694
CgsID g_out[2];

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    // 0x69EBE / 0x6B423 / 0x6C4C3: the screen at 0x55C694 in EAX.
    g_out[which] = GetPickedVehicle(&g_picker);
    g_texts[which] = FormatVehicleSlotText(which - 1);      // 0x73D82 (index=EDX)
}

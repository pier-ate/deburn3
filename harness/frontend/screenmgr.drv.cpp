// Harness driver for src/frontend/screenmgr.cpp.
#include "frontend/screenmgr.h"

// CRT stand-in (the harness links /NODEFAULTLIB).
extern "C" int __cdecl _purecall() { return 0; }

// Stand-ins for the screen virtuals (each lives in its own src/frontend/screens/ TU).
void C_vt_003ABDE4::Slot0() {}
void C_vt_003ABDE4::Slot1() {}
void C_vt_003ABDEC::Slot0() {}
void C_vt_003ABDEC::Slot1() {}
void C_vt_003ABDF4::Slot0() {}
void C_vt_003ABDF4::Slot1() {}
void C_vt_003ABDFC::Slot0() {}
void C_vt_003ABDFC::Slot1() {}
void C_vt_003ABE04::Slot0() {}
void C_vt_003ABE04::Slot1() {}
void C_vt_003ABE0C::Slot0() {}
void C_vt_003ABE0C::Slot1() {}
void C_vt_003ABE14::Slot0() {}
void C_vt_003ABE14::Slot1() {}
void C_vt_003ABE1C::Slot0() {}
void C_vt_003ABE1C::Slot1() {}
void C_vt_003ABE24::Slot0() {}
void C_vt_003ABE24::Slot1() {}
void C_vt_003ABE2C::Slot0() {}
void C_vt_003ABE2C::Slot1() {}
void C_vt_003ABE34::Slot0() {}
void C_vt_003ABE34::Slot1() {}
void C_vt_003ABE3C::Slot0() {}
void C_vt_003ABE3C::Slot1() {}
void C_vt_003ABE44::Slot0() {}
void C_vt_003ABE44::Slot1() {}
void C_vt_003ABE4C::Slot0() {}
void C_vt_003ABE4C::Slot1() {}
void C_vt_003ABE54::Slot0() {}
void C_vt_003ABE54::Slot1() {}
void C_vt_003ABE5C::Slot0() {}
void C_vt_003ABE5C::Slot1() {}
void C_vt_003ABE64::Slot0() {}
void C_vt_003ABE64::Slot1() {}
void C_vt_003ABE6C::Slot0() {}
void C_vt_003ABE6C::Slot1() {}
void C_vt_003ABE74::Slot0() {}
void C_vt_003ABE74::Slot1() {}
void C_vt_003ABE7C::Slot0() {}
void C_vt_003ABE7C::Slot1() {}
void C_vt_003ABE84::Slot0() {}
void C_vt_003ABE84::Slot1() {}
void C_vt_003ABE8C::Slot0() {}
void C_vt_003ABE8C::Slot1() {}
void C_vt_003ABE94::Slot0() {}
void C_vt_003ABE94::Slot1() {}
void C_vt_003ABE9C::Slot0() {}
void C_vt_003ABE9C::Slot1() {}
void C_vt_003ABEA4::Slot0() {}
void C_vt_003ABEA4::Slot1() {}
void C_vt_003ABEA4::Slot2(int arg) {}
void C_vt_003ABEA4::Slot3(int arg) {}
void C_vt_003ABEB4::Slot0() {}
void C_vt_003ABEB4::Slot1() {}
void C_vt_003ABEBC::Slot0() {}
void C_vt_003ABEBC::Slot1() {}
void C_vt_003ABEC4::Slot0() {}
void C_vt_003ABEC4::Slot1() {}
void C_vt_003ABECC::Slot0() {}
void C_vt_003ABECC::Slot1() {}
void C_vt_003ABED4::Slot0() {}
void C_vt_003ABED4::Slot1() {}
void C_vt_003ABEDC::Slot0() {}
void C_vt_003ABEDC::Slot1() {}
void C_vt_003ABEE4::Slot0() {}
void C_vt_003ABEE4::Slot1() {}
void C_vt_003ABEEC::Slot0() {}
void C_vt_003ABEEC::Slot1() {}
void C_vt_003ABEF4::Slot0() {}
void C_vt_003ABEF4::Slot1() {}
void C_vt_003ABEFC::Slot0() {}
void C_vt_003ABEFC::Slot1() {}
void C_vt_003ABF04::Slot0() {}
void C_vt_003ABF04::Slot1() {}
void C_vt_003ABF04::Slot2(int arg) {}
void C_vt_003ABF04::Slot3(int arg) {}
void C_vt_003ABF14::Slot0() {}
void C_vt_003ABF14::Slot1() {}
void C_vt_003ABF1C::Slot0() {}
void C_vt_003ABF1C::Slot1() {}
void C_vt_003ABF24::Slot0() {}
void C_vt_003ABF24::Slot1() {}
void C_vt_003ABF24::Slot2() {}
void C_vt_003ABF24::Slot3(int arg) {}
void C_vt_003ABF34::Slot0() {}
void C_vt_003ABF34::Slot1() {}
void C_vt_003ABF3C::Slot0() {}
void C_vt_003ABF3C::Slot1() {}
void C_vt_003ABF44::Slot0() {}
void C_vt_003ABF44::Slot1() {}
void C_vt_003ABF4C::Slot0() {}
void C_vt_003ABF4C::Slot1() {}
void C_vt_003ABF54::Slot0() {}
void C_vt_003ABF54::Slot1() {}
void C_vt_003ABF5C::Slot0() {}
void C_vt_003ABF5C::Slot1() {}
void C_vt_003ABF64::Slot0() {}
void C_vt_003ABF64::Slot1() {}
void C_vt_003ABF64::Slot2() {}
void C_vt_003ABF64::Slot3(int arg) {}
void C_vt_003ABF74::Slot0() {}
void C_vt_003ABF74::Slot1() {}
void C_vt_003ABF7C::Slot0() {}
void C_vt_003ABF7C::Slot1() {}
void C_vt_003ABF84::Slot0() {}
void C_vt_003ABF84::Slot1() {}
void C_vt_003ABF84::Slot2(int arg) {}
void C_vt_003ABF84::Slot3(int arg) {}
void C_vt_003ABF94::Slot0() {}
void C_vt_003ABF94::Slot1() {}
void C_vt_003ABF9C::Slot0() {}
void C_vt_003ABF9C::Slot1() {}
void C_vt_003ABFA4::Slot0() {}
void C_vt_003ABFA4::Slot1() {}
void C_vt_003ABFAC::Slot0() {}
void C_vt_003ABFAC::Slot1() {}
void C_vt_003ABFB4::Slot0() {}
void C_vt_003ABFB4::Slot1() {}
void C_vt_003ABFBC::Slot0() {}
void C_vt_003ABFBC::Slot1() {}
void C_vt_003ABFC4::Slot0() {}
void C_vt_003ABFC4::Slot1() {}
void C_vt_003ABFC4::Slot2(int arg) {}
void C_vt_003ABFC4::Slot3(int arg) {}
void C_vt_003ABFD4::Slot0() {}
void C_vt_003ABFD4::Slot1() {}
void C_vt_003ABFDC::Slot0() {}
void C_vt_003ABFDC::Slot1() {}
void C_vt_003ABFE4::Slot0() {}
void C_vt_003ABFE4::Slot1() {}
void C_vt_003ABFEC::Slot0() {}
void C_vt_003ABFEC::Slot1() {}
void C_vt_003ABFF4::Slot0() {}
void C_vt_003ABFF4::Slot1() {}
void C_vt_003ABFFC::Slot0() {}
void C_vt_003ABFFC::Slot1() {}
void C_vt_003ABFFC_2::Slot0() {}
void C_vt_003ABFFC_2::Slot1() {}
void C_vt_003AC004::Slot0() {}
void C_vt_003AC004::Slot1() {}
void C_vt_003AC00C::Slot0() {}
void C_vt_003AC00C::Slot1() {}
void C_vt_003AC014::Slot0() {}
void C_vt_003AC014::Slot1() {}
void C_vt_003AC01C::Slot0() {}
void C_vt_003AC01C::Slot1() {}
void C_vt_003AC01C::Slot2() {}
void C_vt_003AC01C::Slot3(int arg) {}
void C_vt_003AC02C::Slot0() {}
void C_vt_003AC02C::Slot1() {}
void C_vt_003AC034::Slot0() {}
void C_vt_003AC034::Slot1() {}
void C_vt_003AC03C::Slot0() {}
void C_vt_003AC03C::Slot1() {}
void C_vt_003AC044::Slot0() {}
void C_vt_003AC044::Slot1() {}
void C_vt_003AC04C::Slot0() {}
void C_vt_003AC04C::Slot1() {}
void C_vt_003AC054::Slot0() {}
void C_vt_003AC054::Slot1() {}
void C_vt_003AC05C::Slot0() {}
void C_vt_003AC05C::Slot1() {}
void C_vt_003AC064::Slot0() {}
void C_vt_003AC064::Slot1() {}
void C_vt_003AC06C::Slot0() {}
void C_vt_003AC06C::Slot1() {}
void C_vt_003AC074::Slot0() {}
void C_vt_003AC074::Slot1() {}
void C_vt_003AC074::Slot2() {}
void C_vt_003AC074::Slot3(int arg) {}
void C_vt_003AC084::Slot0() {}
void C_vt_003AC084::Slot1() {}
void C_vt_003AC08C::Slot0() {}
void C_vt_003AC08C::Slot1() {}
void C_vt_003AC094::Slot0() {}
void C_vt_003AC094::Slot1() {}
void C_vt_003AC09C::Slot0() {}
void C_vt_003AC09C::Slot1() {}
void C_vt_003AC0A4::Slot0() {}
void C_vt_003AC0A4::Slot1() {}
void C_vt_003AC0A4::Slot2() {}
void C_vt_003AC0B0::Slot0() {}
void C_vt_003AC0B0::Slot1() {}
void C_vt_003AC0B8::Slot0() {}
void C_vt_003AC0B8::Slot1() {}
void C_vt_003AC0C0::Slot0() {}
void C_vt_003AC0C0::Slot1() {}
void C_vt_003AC0C8::Slot0() {}
void C_vt_003AC0C8::Slot1() {}
void C_vt_003AC0D0::Slot0() {}
void C_vt_003AC0D0::Slot1() {}
void C_vt_003AC0D8::Slot0() {}
void C_vt_003AC0D8::Slot1() {}
void C_vt_003AC0E0::Slot0() {}
void C_vt_003AC0E0::Slot1() {}
void C_vt_003AC0E8::Slot0() {}
void C_vt_003AC0E8::Slot1() {}
void C_vt_003AC0F0::Slot0() {}
void C_vt_003AC0F0::Slot1() {}
void C_vt_003AC0F8::Slot0() {}
void C_vt_003AC0F8::Slot1() {}

// The game constructs g_screenMgr from its .CRT$XCU initialiser (0x26AED0: mov eax,0x559390; jmp 0x63B80).
extern "C" __declspec(dllexport) void *HarnessEntry()
{
    return &g_screenMgr;
}

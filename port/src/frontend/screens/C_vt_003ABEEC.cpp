// PC port partial override of src/frontend/screens/C_vt_003ABEEC.cpp (docs/research/pc-port.md "Port build"; "PC
// SETTINGS in the pause menu").
//
// The in-race pause menu is this screen (g_screenMgr+0x54; Activate 0x85F70, opened by the pause flow state
// C_vt_003AC118 0x6B5B0 with a = false). The original Activate is renamed here (an object-like macro: screenmgr.h's
// declaration and the definition both become Activate_Xbox; nothing else in this TU calls an Activate), and the real
// C_vt_003ABEEC::Activate is port/frontend/pausemenu.cpp's, which calls the original through PortPauseActivateXbox and
// then adds the PC SETTINGS row. The rest of the TU (Slot0, the row actions in Func_863F0 0x863F0) is unchanged.
#define Activate Activate_Xbox
#include PORT_ORIGINAL_TU
#undef Activate

bool PortPauseActivateXbox(C_vt_003ABEEC *screen, bool a, bool instant)
{
    return screen->Activate_Xbox(a, instant);
}

// PORT-ALIAS: screen and widget virtuals whose function has its body under another name (the linker folded the original's copies, or src/ names the
// Release function by its address). The empty virtuals that stood here are in src/frontend/screenmgr.cpp and widgetmgr.cpp now (p5x). The whole-program
// link has the same aliases in src/ (screenmgr.cpp, widgets/C_vt_003AB588.cpp, widgets/C_vt_003AB5A0.cpp, widgets/widgets_007.cpp: B3_WHOLE_PROGRAM).
#pragma comment(linker, "/alternatename:?Slot1@C_vt_003ABE4C@@UAEXXZ=?Slot1@C_vt_003AC0E8@@UAEXXZ")            // 0x7F9C0 (tail jump to ResetSaveFlows)
#pragma comment(linker, "/alternatename:?Slot1@C_vt_003ABF54@@UAEXXZ=?Slot1@C_vt_003AC0E8@@UAEXXZ")            // 0x7F9C0
#pragma comment(linker, "/alternatename:?Slot1@C_vt_003AC0B0@@UAEXXZ=?Slot1@C_vt_003AC0E8@@UAEXXZ")            // 0x7F9C0
#pragma comment(linker, "/alternatename:?Slot1@COnlineScreen3ABDF4@@UAEXXZ=?Slot1@CB3OnlineLobbyPage@@UAEXXZ") // 0xA1AB0 (clears the lobby buddy callback)
#pragma comment(linker, "/alternatename:?Slot1@COnlineScreen3AC0C0@@UAEXXZ=?FreeBuffers@COnlineScreen3AC0C0@@QAEXXZ")  // 0xA57A0
#pragma comment(linker, "/alternatename:?Slot3@C_vt_003ABEA4@@UAEXH@Z=?Slot3@C_vt_003ABF04@@UAEXH@Z")          // 0x8A2F0
#pragma comment(linker, "/alternatename:?Slot3@C_vt_003ABFC4@@UAEXH@Z=?Slot3@C_vt_003ABF04@@UAEXH@Z")          // 0x8A2F0
#pragma comment(linker, "/alternatename:?Slot0@C_vt_003ABF04@@UAEXXZ=?Slot0@C_vt_003ABEA4@@UAEXXZ")            // 0x88CC0
#pragma comment(linker, "/alternatename:?Slot0@C_vt_003ABFC4@@UAEXXZ=?Slot0@COnlineScreen3ABF84@@UAEXXZ")      // 0x96A90
#pragma comment(linker, "/alternatename:?Slot0@C_vt_003AC064@@UAEXXZ=?Slot0@C_vt_003ABE94@@UAEXXZ")            // 0x8D6C0
#pragma comment(linker, "/alternatename:?Slot1@C_vt_003AC064@@UAEXXZ=?V00@C_vt_003A93D0@@UAEXXZ")              // 0x15B160

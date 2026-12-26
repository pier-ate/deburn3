// Static objects with a vtable whose own files cannot define them yet (b7x), because the harnesses of those files define them
// themselves. In the file each is its vtable pointer and zeros.
#include "cg1/filedevice.h"
#include "cg1/hddfile.h"
#include "audio/soundmgr.h"
#include "audio/listener.h"
#include "game/savegame.h"
#include "gamemodes/statustable_aae48.h"

CDvdDevice g_dvdDevice;                                  // 0x003F9040
CDvdFile   g_dvdFiles[5];                                // 0x003F9070
CHddDevice g_rwDevice;                                   // 0x003F9750
CHddFile   g_rwFiles[5];                                 // 0x003F9768
CSoundMgr  g_soundMgr;                                   // 0x0040B310
C_vt_003AD188 g_listenerCtl[2];                          // 0x00411E80
CSaveJob   g_saveJob;                                    // 0x0044CAA8

C_vt_003AAE48 g_statusTable;                             // 0x003F9CC0 (p8x: every file uses this type now)

// These two are declared with their base class by the files that use them: the same object under that decorated name.
CSaveFlowMaster g_saveFlowMaster;                        // 0x003F9A30
CSaveFlow       g_saveFlow;                              // 0x003F9BA0
#pragma comment(linker, "/alternatename:?g_saveFlowMaster@@3VCStateMachine@@A=?g_saveFlowMaster@@3VCSaveFlowMaster@@A")
#pragma comment(linker, "/alternatename:?g_saveFlow@@3VCStateMachine@@A=?g_saveFlow@@3VCSaveFlow@@A")
// p5x: its vtable 0x3AAE48. Slot 5 is GetOwnerValue 0x23AB0 (declared outside the vtable, gamemodes/statustable_aae48.h); the base's slots 0
// and 1 stand only in the base's own vtable, which nothing uses.
#pragma comment(linker, "/alternatename:?V05@CStatusTable@@UAEXXZ=?GetOwnerValue@C_vt_003AAE48@@QAEHHH@Z")
#pragma comment(linker, "/alternatename:?V00@CStatusTable@@UAEXXZ=?V00@C_vt_003AAE48@@UAEXXZ")
#pragma comment(linker, "/alternatename:?V01@CStatusTable@@UAEXXZ=?V01@C_vt_003AAE48@@UAEXXZ")

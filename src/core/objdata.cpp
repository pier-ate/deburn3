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

// These three are declared with their base class by the files that use them: the same object under that decorated name.
CSaveFlowMaster g_saveFlowMaster;                        // 0x003F9A30
CSaveFlow       g_saveFlow;                              // 0x003F9BA0
C_vt_003AAE48   g_statusTable;                           // 0x003F9CC0
#pragma comment(linker, "/alternatename:?g_saveFlowMaster@@3VCStateMachine@@A=?g_saveFlowMaster@@3VCSaveFlowMaster@@A")
#pragma comment(linker, "/alternatename:?g_saveFlow@@3VCStateMachine@@A=?g_saveFlow@@3VCSaveFlow@@A")
#pragma comment(linker, "/alternatename:?g_statusTable@@3UCStatusTable@@A=?g_statusTable@@3UC_vt_003AAE48@@A")

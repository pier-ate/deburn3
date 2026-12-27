// PORT-ALIAS: screen and widget virtuals whose function has its body under another name (the linker folded the original's copies, or src/ names the
// Release function by its address). The empty virtuals that stood here are in src/frontend/screenmgr.cpp and widgetmgr.cpp now (p5x). The whole-program
// link has the same aliases in src/ (screenmgr.cpp, widgets/scrollvselect.cpp, widgets/promptbox.cpp, widgets/recordlist.cpp: B3_WHOLE_PROGRAM).
#pragma comment(linker, "/alternatename:?Slot1@CB3AutoSavePage@@UAEXXZ=?Slot1@CB3BootMemoryCardPage@@UAEXXZ")            // 0x7F9C0 (tail jump to ResetSaveFlows)
#pragma comment(linker, "/alternatename:?Slot1@CB3MyBurnoutProfileSavePage@@UAEXXZ=?Slot1@CB3BootMemoryCardPage@@UAEXXZ")            // 0x7F9C0
#pragma comment(linker, "/alternatename:?Slot1@CB3MyBurnoutProfileLoadPage@@UAEXXZ=?Slot1@CB3BootMemoryCardPage@@UAEXXZ")            // 0x7F9C0
#pragma comment(linker, "/alternatename:?Slot1@CB3OnlineOpenLobbyPage@@UAEXXZ=?Slot1@CB3OnlineLobbyPage@@UAEXXZ") // 0xA1AB0 (clears the lobby buddy callback)
#pragma comment(linker, "/alternatename:?Slot1@CB3OnlineLoginToLobbyPage@@UAEXXZ=?FreeBuffers@CB3OnlineLoginToLobbyPage@@QAEXXZ")  // 0xA57A0
#pragma comment(linker, "/alternatename:?Slot3@CB3RaceResultsPage@@UAEXH@Z=?Slot3@CB3RoadRageResultsPage@@UAEXH@Z")          // 0x8A2F0
#pragma comment(linker, "/alternatename:?Slot3@CB3CrashResultsPage@@UAEXH@Z=?Slot3@CB3RoadRageResultsPage@@UAEXH@Z")          // 0x8A2F0
#pragma comment(linker, "/alternatename:?Slot0@CB3RoadRageResultsPage@@UAEXXZ=?Slot0@CB3RaceResultsPage@@UAEXXZ")            // 0x88CC0
#pragma comment(linker, "/alternatename:?Slot0@CB3CrashResultsPage@@UAEXXZ=?Slot0@CB3OnlineCrashResultsPage@@UAEXXZ")      // 0x96A90
#pragma comment(linker, "/alternatename:?Slot0@CB3AwardPresentationPage@@UAEXXZ=?Slot0@C_vt_003ABE94@@UAEXXZ")            // 0x8D6C0
#pragma comment(linker, "/alternatename:?Slot1@CB3AwardPresentationPage@@UAEXXZ=?V00@CB3BehaviourCluster@@UAEXXZ")              // 0x15B160

// PORT-ALIAS: screen and widget virtuals whose function has its body under another name (the linker folded the original's copies, or src/ names the
// Release function by its address). The empty virtuals that stood here are in src/frontend/screenmgr.cpp and widgetmgr.cpp now (p5x). The whole-program
// link has the same aliases in src/ (screenmgr.cpp, widgets/scrollvselect.cpp, widgets/messagebox.cpp, widgets/recordlist.cpp: B3_WHOLE_PROGRAM).
#pragma comment(linker, "/alternatename:?Release@CB3AutoSavePage@@UAEXXZ=?Release@CB3BootMemoryCardPage@@UAEXXZ")            // 0x7F9C0 (tail jump to ResetSaveFlows)
#pragma comment(linker, "/alternatename:?Release@CB3MyBurnoutProfileSavePage@@UAEXXZ=?Release@CB3BootMemoryCardPage@@UAEXXZ")            // 0x7F9C0
#pragma comment(linker, "/alternatename:?Release@CB3MyBurnoutProfileLoadPage@@UAEXXZ=?Release@CB3BootMemoryCardPage@@UAEXXZ")            // 0x7F9C0
#pragma comment(linker, "/alternatename:?Release@CB3OnlineOpenLobbyPage@@UAEXXZ=?Release@CB3OnlineLobbyPage@@UAEXXZ") // 0xA1AB0 (clears the lobby buddy callback)
#pragma comment(linker, "/alternatename:?Release@CB3OnlineLoginToLobbyPage@@UAEXXZ=?FreeBuffers@CB3OnlineLoginToLobbyPage@@QAEXXZ")  // 0xA57A0
#pragma comment(linker, "/alternatename:?ReplaceRow@CB3RaceResultsPage@@UAEXPBUSOnlineBoardRow@@@Z=?ReplaceRow@CB3RoadRageResultsPage@@UAEXPBUSOnlineBoardRow@@@Z")          // 0x8A2F0
#pragma comment(linker, "/alternatename:?ReplaceRow@CB3CrashResultsPage@@UAEXPBUSOnlineBoardRow@@@Z=?ReplaceRow@CB3RoadRageResultsPage@@UAEXPBUSOnlineBoardRow@@@Z")          // 0x8A2F0
#pragma comment(linker, "/alternatename:?Update@CB3RoadRageResultsPage@@UAEXXZ=?Update@CB3RaceResultsPage@@UAEXXZ")            // 0x88CC0
#pragma comment(linker, "/alternatename:?Update@CB3CrashResultsPage@@UAEXXZ=?Update@CB3OnlineCrashResultsPage@@UAEXXZ")      // 0x96A90
#pragma comment(linker, "/alternatename:?Update@CB3AwardPresentationPage@@UAEXXZ=?Update@CWaitForButtonPage@@UAEXXZ")            // 0x8D6C0
#pragma comment(linker, "/alternatename:?Release@CB3AwardPresentationPage@@UAEXXZ=?V00@CB3BehaviourCluster@@UAEXXZ")              // 0x15B160

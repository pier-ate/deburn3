// The event ids of the race types outside a series, assets/assets_001.cpp's. In a file of their own: 0x5F4A0, 0x5F0A0 and 0x5FD30 follow the symbol
// numbers of the driver and the file (see eventrecords.drv.cpp).
extern char g_offlineEvents[14][9], g_onlineEvents[12][9];
char g_offlineEvents[14][9] = {
    "OffSgRcF", "OffSgRcR", "OffLpElF", "OffLpElR", "OffBtRcF", "OffBtRcR", "OffRRgeF", "OffRRgeR", "OffBrLpF", "OffBrLpR",
    "OffSrvlF", "OffSrvlR", "OffCrshF", "OffCrshR",
};
char g_onlineEvents[12][9] = {
    "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR", "OnSgRcF", "OnSgRcR",
};

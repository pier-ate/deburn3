// g_soundMgr (0x0040B310) as raw storage under the class's symbol: constructing it would need every vehicle sound's virtual
// functions, since its m_vehicleAudio (CVehicleAudioMgr, 0x0040E120) is a member (q34x). Include once per harness case.
extern "C" __declspec(align(16)) char g_soundMgrStorage[0x6B70];
__declspec(align(16)) char g_soundMgrStorage[0x6B70];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")

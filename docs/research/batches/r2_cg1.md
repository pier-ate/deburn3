# r2_cg1 (Opus small batch): 11/12 matched; CLobbyClient (C_vt_003AC6F8) now 46/57
NONMATCHING 0x1BC310 LobbyNewCallback: the original reloads ev->m_error after the LobbyTranslateError call; ours keeps it in EBX (19 lines differ after 8 tries).
0x1BB4B0 (slot 17) matches in a scratch copy only. It is under #if 0 pending a header change to slot 17: int Vfn17(int index, PlayerListCb cb, void *ctx), ret 0xC.
Rules:
- A non-member callee-pop function with all-stack arguments must be declared __stdcall.
- `b ? 'Y' : 'N'` gives sete/dec/and 0xb/add 0x4e.
- An inline strcat of a sprintf token gives the original's byte loops.
Merge items:
- lobbyclient.h: slot 17 signature and PlayerListCb typedef, then remove the #if 0 and the driver's LOBBY_V(17) stub.
- 0x1B35F0 LobbyApiCancel is really an ICF-folded getter (LobbyRequestGetId).
0x001B8E80,LobbyFormatInts9,func,stdcall,likely,r2_cg1,"values then out; ret 8"
0x001B8F60,LobbyFormatInts3,func,stdcall,likely,r2_cg1,"values then out; ret 8"
0x001B9A60,CLobbyClient::HandleSessionDrop,func,custom(this=esi),likely,r2_cg1,
0x001B9AD0,CLobbyClient::CheckSelfPresent,func,custom(this=esi),likely,r2_cg1,
0x001B9C10,CLobbyClient::DispatchListDone,func,custom(this=esi),likely,r2_cg1,
0x001BA620,CLobbyClient::SendSpam,func,custom(this=esi ecx edx),likely,r2_cg1,
0x001BA6A0,CLobbyClient::GetTosUrl,func,custom(this=esi),likely,r2_cg1,
0x001BA900,LobbySessionCallback,func,cdecl,likely,r2_cg1,4 stack args
0x001BAA70,LobbyIdentCallback,func,cdecl,likely,r2_cg1,
0x001BC310,LobbyNewCallback,func,cdecl,likely,r2_cg1,NONMATCHING
0x001BB4B0,CLobbyClient::Vfn17,func,thiscall,likely,r2_cg1,slot 17; ret 0xC
0x0021B0F0,LobbySessionGetId,func,cdecl,likely,r2_cg1,
0x0021B100,LobbySessionGetError,func,cdecl,likely,r2_cg1,
0x0021B5D0,LobbySessionSend,func,cdecl,likely,r2_cg1,
0x0021C2D0,LobbyListAdvance,func,cdecl,likely,r2_cg1,

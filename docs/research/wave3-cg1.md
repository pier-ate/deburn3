# Wave 3: cg1 (W3C_cg1)

TUs from `config/waves/wave3.json` → `W3C_cg1`. Flags `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.
Scratch: `build/agent_w3c/` (`h.py` runs one TU and prints per-function diff counts; `sec.py` slices
a harness/variants output per function; `v/*.txt` are the variant files).

## Status

`python tools/progress.py cg1`: **187 matched / 241 attempted** (before this wave: 89 / 115). Nothing
regressed except `savedevice` 10 → 9: 0x1B4CF0 (`CSaveDevice::Poll`) was a false match that the
jump-table-following harness now catches; it is marked NONMATCHING (coordinator request).
`valuedb` stays 12/12. An intermediate change of `CFileDevice::OpenFile`'s return type to
`CFile*` briefly broke it; the shared signature is back to `IFile*`.

| TU | Result | Notes |
|---|---|---|
| `math/geometry.cpp` | 0/1 | 0x1AF280 frustum-plane builder: a draft. Convention differs (game: cam=ECX, window=EDX, 4 stack args), and the game keeps many by-value CVec4 temporaries |
| `input/pad.cpp` | **11/11** | `CXInputPad` (vtable 0x3A9B04) plus `CInput::SetRumbleEnabled`/`PollDevices` (0x1B57A0/0x1B57E0, moved in from "timer") |
| `online/xnetlink.cpp` | **9/12** | `CXNetLink`, the Xbox Live link (NetConn, user list, UDP socket). Parity (register choice), Reset (one store scheduled after a push), RecvFrom (epilogue merge) differ |
| `online/buddyclient.cpp` | **23/24** | The `CBuddyClient` requests and callbacks. The sort compare spills two bools into dead argument slots |
| `fs/filedevice.cpp` | **33/38** | DVD file device + RW file hooks. FindDevice, OpenFile, Read, IoThread, NextRequest differ (allocation) |
| `audio/audiostream.cpp` | **18/26** | `CAudioStream`/`CAudioStreamPool` (WMA music streams). Init conventions, Play/Update (large state machines), ReadData, SetMixBins differ |
| `online/trackrankings.cpp` | 2/4 | Clock sync (allocation) and RegisterAll (loop shape) differ |
| `movie/moviectl.cpp` | 1/3 | `CXmvMovie::Update` matches. Create needs the d3d8ltcg surface helper's real convention; Open differs in allocation |
| `math/spheretree.cpp` | 2/7 | Not online code: packed-table fix-up, a fixed-size pool, and a bounding-sphere tree. Insert/Recompute are drafts |
| `online/online_001.cpp`, `online/lobbyclient.cpp`, `math/spherequery.cpp`, `audio/audioengine.cpp`, `render2d/batch2d.cpp`, `render2d/sprites.cpp`, `render2d/uilist.cpp`, `math/intersection.cpp` | not started | Out of time. render2d/uilist was read: leads below |

Order deviation: online_002/moviectl/math/spheretree (small) were taken before online_001 and
C_vt_003AC6F8 (44 and 97 functions).

## New matching rules

1. **Fields in declaration order again.** `CXInputPad::Init` (0x1B5000) matched only with the
   tuning floats assigned in declaration order. Literal floats used twice share a register, and the
   order of the constant loads follows that.
2. **`if (c) r = 0; else r = (1/(max-min)) * v; return r;` in both arms of an outer if** reproduces
   the game's shared tail (0x1B5700, `StickValue`). The `return 0` forms (guard returns, flags,
   gotos, ternaries) all lost the tail merge or the XMM0 convention.
3. **`(1.0f / x) * v` must be parenthesised** to keep `1.0; divss; mulss`. Without the parentheses
   VC folds it to `v / x`.
4. **A pointer local can hide a re-index.** `CXInputPad::Update` matched only when the port was
   written `m_ports[m_port].…` at every use, not through a `SPadPort *port` local. The local swapped
   ECX/EDX for the base and the index.
5. **Read an array element twice instead of through a local** when the game reloads it
   (`if (active[i]) active[i]->Vfn()`, 0x1B57A0).
6. **A parameter-zero test on a `__int64` that tests the low word first** is
   `((LARGE_INTEGER*)&x)->LowPart == 0 && ->HighPart == 0`, not `x == 0` (`CDvdFile::Seek`
   0x1B3770). The parameter was probably a `LARGE_INTEGER`.
7. **A `bool` that the game keeps in a stack byte comes from an inlined out-parameter query.**
   `RemoveBuddy`/`Uninvite` matched once the flag was written through `bool *out = &flag; *out = …`.
   Read: the original called the `IsInGame`/`GetBuddyFlag` members inline (MERGE ITEM below).
8. **Conditional-pointer guard.** `if ((msg.flags & 1) && &msg)` folds the null test. The game's
   explicit `test ecx, ecx` comes from `T *p = (flags & 1) ? &m : NULL; if (p)` (0x1B8960).
9. **Shared, ICF-folded, empty virtuals** (`NullFunction` 0x20CD0, `ret 4` 0x249B0,
   `return false` 0x23C10, `return 4` 0x1F30D0) are best written as inline bodies in the class.
10. **Member-style inline helpers that are both called and inlined.** The audio stream's pause and
    stop logic is out of line at 0x1CE980/0x1CEA80 yet inlined in `Resume` and `StopAll`.
    `__forceinline` private helpers (`ApplyPause`/`ApplyStop`) plus thin out-of-line wrappers
    reproduce both. A plain `inline` defined in the .cpp was not inlined there.
11. **Library stand-ins with register conventions.** The online/netpeers slot functions (0x1B7160:
    player=EAX, in=ECX, out=EDX, five stack args, `ret 0x14`) matched their callers once the
    stand-in stored its register parameters before an opaque call and pinned the stack ones
    (UnregisterAll 0x1B8D70 matched after that).
12. **Unsigned `div` in a pool loop.** `for (unsigned i = 1; i < count; i++)` reproduces
    `cmp ebp,1; jbe`. A `do { } while (n)` copy loop reproduces the game's copy (0x1BEF30, down to a
    register swap).

## Names (proposed `config/symbols.csv` rows)

```
0x001AF280,BuildFrustumPlanes,func,"cam=ecx window=edx 4 stack",guess,src/cg1/math/geometry.cpp,"far/near + 4 side planes (SoA)"
0x001B5000,CXInputPad::Init,func,"this=edx",matched,src/cg1/input/pad.cpp,
0x001B50C0,CXInputPad::SetLargeMotor,func,"this=esi ret 4",matched,src/cg1/input/pad.cpp,"XInputSetState, wLeftMotorSpeed"
0x001B5120,CXInputPad::SetSmallMotor,func,"this=esi ret 4",matched,src/cg1/input/pad.cpp,
0x001B5180,CXInputPad::Update,func,thiscall,matched,src/cg1/input/pad.cpp,"vtable 0x3A9B04 slot 1"
0x001B5650,CXInputPad::ResetRumble,func,"thiscall ret 4",matched,src/cg1/input/pad.cpp,"slot 2"
0x001B56A0,CXInputPad::Attach,func,"thiscall ret 8",matched,src/cg1/input/pad.cpp,"slot 3"
0x001B56E0,CXInputPad::Detach,func,thiscall,matched,src/cg1/input/pad.cpp,"slot 4"
0x001B5700,CXInputPad::StickValue,func,"this=eax v=xmm0",matched,src/cg1/input/pad.cpp,"dead zone"
0x001B5780,CXInputPad::ClearFeedback,func,thiscall,matched,src/cg1/input/pad.cpp,"slot 0"
0x001B57A0,CInput::SetRumbleEnabled,func,"this=edi on=al",matched,src/cg1/input/pad.cpp,
0x001B57E0,CInput::PollDevices,func,"this=stack ret 4",matched,src/cg1/input/pad.cpp,"XGetDeviceChanges/XInputOpen/Close/GetState"
0x001B5D90,CheckPacketParity,func,"pkt=ecx len=esi",guess,src/cg1/online/xnetlink.cpp,
0x001B5DE0,SetTitleKey,func,cdecl,matched,src/cg1/online/xnetlink.cpp,"32-byte key -> 0x49C124"
0x0049C124,g_titleKey,data,,likely,src/cg1/online/xnetlink.cpp,
0x004A1EBC,g_titleKeySet,data,,likely,src/cg1/online/xnetlink.cpp,
0x001B5E70,CXNetLink::Reset,func,"this=esi",guess,src/cg1/online/xnetlink.cpp,"instance 0x57BC28 = session+0x92A8"
0x001B5EE0,CXNetLink::Connect,func,"this=eax",matched,src/cg1/online/xnetlink.cpp,"NetConn + Xbox Live user list"
0x001B6220,CXNetLink::Disconnect,func,thiscall,matched,src/cg1/online/xnetlink.cpp,"vtable 0x3AC7CC slot 0"
0x001B62A0,CXNetLink::SendTo,func,"thiscall ret 0x10",matched,src/cg1/online/xnetlink.cpp,"slot 1"
0x001B6310,CXNetLink::RecvFrom,func,"thiscall ret 0xc",guess,src/cg1/online/xnetlink.cpp,"slot 2"
0x001B6410,CXNetLink::GetType,func,"thiscall ret 8",matched,src/cg1/online/xnetlink.cpp,"slot 8, returns 4"
0x001B6420,CXNetLink::Send,func,"thiscall ret 8",matched,src/cg1/online/xnetlink.cpp,"slot 10"
0x001B6440,CXNetLink::Recv,func,"thiscall ret 8",matched,src/cg1/online/xnetlink.cpp,"slot 11"
0x001B6460,CXNetLink::OpenSocket,func,"this=esi port=eax",matched,src/cg1/online/xnetlink.cpp,"UDP, non-blocking"
0x001B64E0,CXNetLink::UpdateUsers,func,"this=edi ret 4",matched,src/cg1/online/xnetlink.cpp,
0x002151D0,NetConnStartup,func,cdecl,guess,disasm,"EA online lib"
0x00215530,NetConnDisconnect,func,cdecl,guess,disasm,
0x002155A0,NetConnStatus,func,cdecl,likely,disasm,"'conn' / 'addr'"
0x00215790,NetConnShutdown,func,cdecl,guess,disasm,
0x002159B0,NetConnIdle,func,cdecl,guess,disasm,
0x00214C50,SocketInAddrGetText,func,cdecl,guess,disasm,
0x00210940,XlUserCreate,func,cdecl,guess,disasm,"placeholder; NUMUSR/USRPTR/GAMERTAG records"
0x002109B0,XlUserDestroy,func,cdecl,guess,disasm,
0x002109F0,XlUserGetRecord,func,cdecl,guess,disasm,
0x00210C60,XlUserGetError,func,cdecl,guess,disasm,
0x00210C80,XlUserSetState,func,cdecl,guess,disasm,
0x00210CB0,XlUserGetState,func,cdecl,guess,disasm,
0x00210D80,XlUserGetLanguage,func,cdecl,guess,disasm,
0x002134B0,TagFieldFind,func,cdecl,likely,disasm,
0x00213DA0,TagFieldGetNumber,func,cdecl,likely,disasm,
0x00214040,TagFieldGetString,func,cdecl,likely,disasm,
0x00214710,TagFieldGetDate,func,cdecl,guess,disasm,
0x0021C550,NetTime,func,cdecl,guess,disasm,
0x001B8960,CNetClockSync::Update,func,"this=eax clock=edi ret 4",guess,src/cg1/online/netclock.cpp,"ping/offset averages"
0x001B8AB0,CNetMsgPairTable::Init,func,"this=esi pairs=ecx session=edi ret 4",matched,src/cg1/online/netclock.cpp,"session+0x30D90"
0x001B8CE0,CNetMsgPairTable::RegisterAll,func,"this=ebx",guess,src/cg1/online/netclock.cpp,
0x001B8D70,CNetMsgPairTable::UnregisterAll,func,"this=stack ret 4",matched,src/cg1/online/netclock.cpp,
0x001B7160,CNetPlayer::AddMessageSlot,func,"this=eax in=ecx out=edx ret 0x14",likely,disasm,"online/netpeers"
0x001B7240,CNetPlayer::RemoveMessageSlot,func,"this=eax id=ecx",likely,disasm,"online/netpeers"
0x001BDF00,BuddyErrorCallback,func,cdecl,matched,src/cg1/online/buddyclient.cpp,"event 7; passed by the front end"
0x001BDF50,CBuddyClient::AddBuddy,func,"this=eax done=ecx user=edx ret 4",matched,src/cg1/online/buddyclient.cpp,
0x001BDF80,BuddyAddCallback,func,cdecl,matched,src/cg1/online/buddyclient.cpp,
0x001BDFD0,BuddyF0Callback,func,cdecl,matched,src/cg1/online/buddyclient.cpp,
0x001BE020,BuddyF8Callback,func,cdecl,matched,src/cg1/online/buddyclient.cpp,
0x001BE060,CBuddyClient::Invite,func,"this=esi name=edi done=eax user=ecx",matched,src/cg1/online/buddyclient.cpp,
0x001BE0F0,CBuddyClient::RemoveBuddy,func,"this=esi name=edx done=eax user=ecx",matched,src/cg1/online/buddyclient.cpp,
0x001BE190,CBuddyClient::Uninvite,func,"this=esi name=edi",matched,src/cg1/online/buddyclient.cpp,
0x001BE1F0,BuddyInviteCallback,func,cdecl,matched,src/cg1/online/buddyclient.cpp,
0x001BE240,CBuddyClient::GetMessage,func,"this=ecx name=eax index=ebx ret 8",matched,src/cg1/online/buddyclient.cpp,"TIME/BODY"
0x001BE320,CBuddyClient::IsInGame,func,"this=ecx name=eax out=esi",matched,src/cg1/online/buddyclient.cpp,
0x001BE360,CBuddyClient::IsPending,func,"this=ecx name=eax out=esi",matched,src/cg1/online/buddyclient.cpp,
0x001BE3A0,BuddyTranslateError,func,"code=eax",matched,src/cg1/online/buddyclient.cpp,
0x001BE4E0,CBuddyClient::HasMessages,func,"this=edi",matched,src/cg1/online/buddyclient.cpp,
0x001BE530,CBuddyClient::HasInvites,func,"this=edi",matched,src/cg1/online/buddyclient.cpp,
0x001BE580,CBuddyClient::HasGameInvites,func,"this=edi",matched,src/cg1/online/buddyclient.cpp,
0x001BE5E0,CBuddyClient::Block,func,"this=eax ret 4",matched,src/cg1/online/buddyclient.cpp,
0x001BE610,BuddyBlockCallback,func,cdecl,matched,src/cg1/online/buddyclient.cpp,
0x001BE650,CBuddyClient::SendAction,func,"this=eax ret 4",matched,src/cg1/online/buddyclient.cpp,
0x001BE680,CBuddyClient::Accept,func,"this=esi name=ebx ret 8",matched,src/cg1/online/buddyclient.cpp,
0x001BE6E0,CBuddyClient::Decline,func,"this=eax ret 4",matched,src/cg1/online/buddyclient.cpp,
0x001BE710,CBuddyClient::Ignore,func,"this=eax ret 4",matched,src/cg1/online/buddyclient.cpp,"caller 0x93503"
0x001BE740,BuddyRespondCallback,func,cdecl,matched,src/cg1/online/buddyclient.cpp,
0x001BE780,BuddyCompareEntries,func,cdecl,guess,src/cg1/online/buddyclient.cpp,"roster sort (4 args)"
0x00211C20,BuddyApiAdd,func,cdecl,guess,disasm,"placeholders 0x211470-0x212A50: see cg1/buddyclient.h"
0x001B3190,InstallRwFileSystem,func,,matched,src/cg1/fs/filedevice.cpp,"RwOsGetFileInterface hooks"
0x001B3210,FindDevice,func,"path=eax",guess,src/cg1/fs/filedevice.cpp,
0x001B32A0,MakePath,func,"dst=eax root=ecx 3 stack",matched,src/cg1/fs/filedevice.cpp,
0x001B3320,CFileDevice::Init,func,"this=esi files=eax drive=ecx",matched,src/cg1/fs/filedevice.cpp,
0x001B33A0,CFileDevice::OpenFile,func,"this=esi ret 8",guess,src/cg1/fs/filedevice.cpp,
0x001B3410,DvdFOpen,func,cdecl,matched,src/cg1/fs/filedevice.cpp,"rwfopen"
0x001B34B0,DvdFClose,func,cdecl,matched,src/cg1/fs/filedevice.cpp,
0x001B34C0,DvdFRead,func,cdecl,matched,src/cg1/fs/filedevice.cpp,
0x001B34F0,DvdFWrite,func,cdecl,matched,src/cg1/fs/filedevice.cpp,
0x001B3520,DvdFPuts,func,cdecl,matched,src/cg1/fs/filedevice.cpp,
0x001B3550,DvdFEof,func,cdecl,matched,src/cg1/fs/filedevice.cpp,
0x001B3570,DvdFSeek,func,cdecl,matched,src/cg1/fs/filedevice.cpp,
0x001B35D0,DvdFExist,func,cdecl,matched,src/cg1/fs/filedevice.cpp,
0x001B35F0,DvdFTell,func,cdecl,matched,src/cg1/fs/filedevice.cpp,"ICF-folded with ~30 getters"
0x001B3600,FileUpdate,func,cdecl,matched,src/cg1/fs/filedevice.cpp,"given to RW 0x1F56A0"
0x001B3610,FileCancel,func,cdecl,matched,src/cg1/fs/filedevice.cpp,"given to RW 0x1F56B0"
0x001B3620,CDvdFile::Poll,func,thiscall,matched,src/cg1/fs/filedevice.cpp,"vtable 0x3AAD58 slot 7"
0x001B3630,CDvdFile::Open,func,"thiscall ret 0xc",matched,src/cg1/fs/filedevice.cpp,
0x001B36C0,CDvdFile::Close,func,thiscall,matched,src/cg1/fs/filedevice.cpp,
0x001B36E0,CDvdFile::Read,func,"thiscall ret 8",guess,src/cg1/fs/filedevice.cpp,
0x001B3760,CDvdFile::Write,func,"thiscall ret 8",matched,src/cg1/fs/filedevice.cpp,
0x001B3770,CDvdFile::Seek,func,"thiscall ret 0xc",matched,src/cg1/fs/filedevice.cpp,
0x001B3800,CDvdFile::Update,func,"thiscall ret 4",matched,src/cg1/fs/filedevice.cpp,
0x001B3830,CDvdFile::Cancel,func,thiscall,matched,src/cg1/fs/filedevice.cpp,"slot 6 (Slot6 in IFile)"
0x001B3850,CDvdFile::OpenFailed,func,"this=esi",matched,src/cg1/fs/filedevice.cpp,"GetLastError translation"
0x001B3950,CDvdFile::SetPath,func,"this=edx path=ecx",matched,src/cg1/fs/filedevice.cpp,
0x001B3990,CDvdFile::DoOpen,func,"this=eax",matched,src/cg1/fs/filedevice.cpp,
0x001B39F0,CDvdFile::DoRead,func,"this=esi buf=ecx size=edi ret 4",matched,src/cg1/fs/filedevice.cpp,
0x001B3A80,CDvdFile::DoSeek,func,"this=esi ret 0xc",matched,src/cg1/fs/filedevice.cpp,
0x001B3AF0,CDvdFile::FinishCancel,func,"this=eax",matched,src/cg1/fs/filedevice.cpp,
0x001B3B40,CDvdFile::Service,func,"this=eax",matched,src/cg1/fs/filedevice.cpp,"I/O thread step; 128 KB reads, soundtrack songs"
0x001B3CA0,DvdIoThread,func,stdcall,guess,src/cg1/fs/filedevice.cpp,
0x001B3CD0,CDvdDevice::NextRequest,func,"this=ecx",guess,src/cg1/fs/filedevice.cpp,
0x001B3D40,CFileDevice::Exists,func,"thiscall ret 4",matched,src/cg1/fs/filedevice.cpp,"Slot0, returns 1"
0x001B3D50,CFileDevice::GetStatus,func,thiscall,matched,src/cg1/fs/filedevice.cpp,
0x001B3D60,CDvdDevice::Init,func,"this=eax ret 0xc",matched,src/cg1/fs/filedevice.cpp,
0x001B3E00,CDvdDevice::GetFile,func,"thiscall ret 4",matched,src/cg1/fs/filedevice.cpp,
0x001B3E20,CDvdDevice::OpenSong,func,"this=edi ret 8",matched,src/cg1/fs/filedevice.cpp,"caller 0x155D93"
0x0049C0DC,s_rwFileFunctions,data,,likely,src/cg1/fs/filedevice.cpp,"RW's own RwFileFunctions"
0x0049C108,g_driveDevices,data,,likely,src/cg1/fs/filedevice.cpp,
0x0049C110,g_driveNames,data,,likely,src/cg1/fs/filedevice.cpp,
0x004A1EA4,g_numDrives,data,,likely,src/cg1/fs/filedevice.cpp,
0x004A1EA8,s_rwFileSystemInstalled,data,,likely,src/cg1/fs/filedevice.cpp,
0x004A1EAC,g_defaultDevice,data,,likely,src/cg1/fs/filedevice.cpp,
0x003F9040,g_dvdDevice,data,,likely,disasm,"files at 0x3F9070 (5 x 0x160)"
0x001DEEB0,RwOsGetFileInterface,func,cdecl,likely,disasm,
0x001CE050,CAudioStreamPool::Init,func,"size=eax count=ecx this=stack ret 0xc",guess,src/cg1/audio/audiostream.cpp,
0x001CE0B0,CAudioStreamPool::Update,func,"this=ebx",matched,src/cg1/audio/audiostream.cpp,
0x001CE100,CAudioStreamPool::Shutdown,func,"this=ebx",matched,src/cg1/audio/audiostream.cpp,
0x001CE140,CAudioStreamPool::Allocate,func,"this=esi",matched,src/cg1/audio/audiostream.cpp,
0x001CE180,CAudioStreamPool::Free,func,"this=esi stream=edi",matched,src/cg1/audio/audiostream.cpp,
0x001CE1B0,CAudioStreamPool::SetPaused,func,"this=ebx ret 4",matched,src/cg1/audio/audiostream.cpp,
0x001CE1F0,CAudioStreamPool::StopAll,func,"this=ebx",matched,src/cg1/audio/audiostream.cpp,
0x001CE260,StreamPacketDone,func,stdcall,matched,src/cg1/audio/audiostream.cpp,"DirectSound packet callback"
0x001CE290,StreamReadData,func,stdcall,guess,src/cg1/audio/audiostream.cpp,"WMA decoder data callback, 256 KB ring"
0x001CE3B0,CAudioStream::Init,func,"this=eax buffer=edi ret 8",guess,src/cg1/audio/audiostream.cpp,"DirectSoundCreateStream 44.1k stereo"
0x001CE500,CAudioStream::LoadBank,func,"this=edi ret 4",matched,src/cg1/audio/audiostream.cpp,
0x001CE6A0,CAudioStream::Play,func,"this=eax ret 0xc",guess,src/cg1/audio/audiostream.cpp,
0x001CE920,CAudioStream::Close,func,"this=eax",guess,src/cg1/audio/audiostream.cpp,
0x001CE980,CAudioStream::SetPaused,func,"this=esi ret 4",matched,src/cg1/audio/audiostream.cpp,
0x001CE9F0,CAudioStream::Resume,func,"this=esi",guess,src/cg1/audio/audiostream.cpp,
0x001CEA80,CAudioStream::Stop,func,"this=esi",matched,src/cg1/audio/audiostream.cpp,
0x001CEAD0,CAudioStream::CountQueuedPackets,func,"this=ecx",matched,src/cg1/audio/audiostream.cpp,
0x001CEB10,CAudioStream::Update,func,"this=eax",guess,src/cg1/audio/audiostream.cpp,
0x001CECE0,CAudioStream::CreateDecoder,func,"this=esi",matched,src/cg1/audio/audiostream.cpp,"WmaCreateInMemoryDecoderEx"
0x001CED10,CAudioStream::Release,func,"this=esi",matched,src/cg1/audio/audiostream.cpp,
0x001CED70,CAudioStream::IsLoading,func,"this=eax",matched,src/cg1/audio/audiostream.cpp,
0x001CED90,CAudioStream::IsNotPlaying,func,"this=eax",matched,src/cg1/audio/audiostream.cpp,
0x001CEDB0,CAudioStream::SetMixVolumes,func,"this=esi ret 0x10",matched,src/cg1/audio/audiostream.cpp,
0x001CEF10,CAudioStream::ApplyVolume,func,"this=esi",matched,src/cg1/audio/audiostream.cpp,
0x001CEF70,CAudioStream::SetMixBins,func,"this=eax",guess,src/cg1/audio/audiostream.cpp,
0x001CEFC0,CAudioStream::FillRing,func,"this=esi",matched,src/cg1/audio/audiostream.cpp,
0x004A1BEC,g_streamGroupVolumes,data,,guess,disasm,"stride 8, audio engine"
0x001C9200,CMovieFrame::Create,func,"this=eax heap=esi height=ebx ret 4",guess,src/cg1/movie/moviectl.cpp,"inlined XGSetTextureHeader + GetSurfaceLevel"
0x001C92C0,CXmvMovie::Open,func,"this=edi heap=eax flags=ecx ret 8",guess,src/cg1/movie/moviectl.cpp,
0x001C93D0,CXmvMovie::Update,func,"this=esi",matched,src/cg1/movie/moviectl.cpp,
0x00352290,D3D_GetLevelInfo,func,"stdcall 8",guess,disasm,"d3d8ltcg; inlined GetSurfaceLevel2 part 1"
0x0034FA80,D3D_CreateSurface,func,"data=eax parent=edi (ebx) ret 8",guess,disasm,"d3d8ltcg; part 2"
0x001BEEF0,CPackedTable::Fixup,func,"this=eax",matched,src/cg1/math/spheretree.cpp,
0x001BEF30,CPool::Init,func,"align=eax size=ebx this=esi ret 0xc",guess,src/cg1/math/spheretree.cpp,
0x001BEFF0,CPool::RebuildFreeList,func,"this=esi",matched,src/cg1/math/spheretree.cpp,
0x001BF040,CSphereTree::Init,func,"this=ecx",guess,src/cg1/math/spheretree.cpp,
0x001BF0B0,CSphereTree::Update,func,"this=ebx",guess,src/cg1/math/spheretree.cpp,
0x001BF130,CSphereTree::Insert,func,"this=edi list=eax parent=ecx ret 8",guess,src/cg1/math/spheretree.cpp,
0x001BF410,SSphereNode::Recompute,func,"this=edi ret 4",guess,src/cg1/math/spheretree.cpp,
0x001B0650,SphereClassify,func,"outer=eax inner=ecx",likely,disasm,"math/intersection; 0 apart 1 overlap 2 inside"
```

## Split corrections

- **0x1B3150 (a UTF-16 string compare, a=EAX b=EDX) belongs to string/wstring (tu 523)**, which
  should end at 0x1B3190; filedevice (tu 524) starts at 0x1B3190. subsystems.md agrees: strings
  run to 0x1B3190.
- **pad (tu 528)** includes 0x1B57A0/0x1B57E0 and ends at 0x1B5880 (as wave 1 said; now
  decompiled).
- **math/spheretree (tu 542)** isn't online code (pool, packed table, sphere tree); its users are the
  2D, audio and traffic code.
- **render2d/uilist (tu 546): 0x1C06D0 is a false start.** It is the middle of 0x1C0680's
  bounding-box loop (it begins inside a loop on EBP-relative spills).
- The `C_vt_003AC7CC` instance is the net session's +0x92A8 (0x57BC28). It is the transport that
  net's `CNetTransport` (session+0x7C) views.

## Merge items (headers I couldn't edit)

- **`game/input.h`:** `CPadDevice` is `cg1/xinputpad.h`'s `CXInputPad`. Its `pad00[8]` is the
  vptr and `m_type`, and `padB4` holds the tuning floats, `XINPUT_FEEDBACK` (+0xD0), `m_ports`
  (+0x118). `SetLargeMotor`/`SetSmallMotor` are declared on both. `CPadPort` should take
  `SPadPort`'s `m_handle` (+4) and `XINPUT_STATE` (+8). pad.cpp casts between the views until
  then. Also `CInput::PollDevices` takes `this` on the stack (`ret 4`), not EDI as the header comment says.
- **`net/netsession_min.h`:** `CNetTransport` is the interface of `cg1/xnetlink.h`'s
  `CXNetLink` (14 slots: Disconnect, SendTo, RecvFrom, …). `CNetPlayer` should gain the online/netpeers
  slot members (0x1B7160 `AddMessageSlot`, player=EAX; 0x1B7240 `RemoveMessageSlot`).
  `cg1/netclock.h` declares them as free `NetPlayerAddSlot`/`NetPlayerRemoveSlot` for now.
- **`cg1/buddyclient.h` (mine, kept compatible with online_007):**
  - 0x211580 looks names up and 0x2115C0 takes an index, so `BuddyApiFind`/`BuddyApiFindName`
    have their roles swapped. online_007 passes `int id`/`const char *name` to them.
  - `BuddyApiSetSort` really takes the four-argument `BuddySortT`. online_007 and its driver use
    the stale two-argument `BuddyCompareEntries`.
  - online_007's `GetBuddyFlag` and online/buddyclient's `IsInGame` should be `inline` (recipe 6).
    online/buddyclient hand-inlines their bodies through a `bool *` (rule 7).
- **`cg1/hddfile.h`/`cg1/filedevice.h`:** the DVD classes extend the hard-disk header. `CFile`'s
  `m_size`/`m_pos` are compared signed (`jl`) and divided with `_allrem` in the DVD code, so they
  were probably `__int64`, not `unsigned __int64`. IFile slot 6 is "Cancel".
- **`cg1/xmvmovie.h`:** `m_44` is a float (the requested frame time). `m_startTime` was renamed
  `m_time` (the playback clock). `CMovieFrame::m_18/m_1C` are width/height. movie/xmvmovie still matches.
- `cg1/netconn.h` (NetConn/user list/TagField getters) overlaps `cg1/buddyclient.h`'s TagField
  externs. Both belong in the planned `cg1/eaonline.h`.
- The harness XG stand-in (`harness/render/graphicsmgr.xg.cpp` `XGEncodeResource`) is duplicated in
  `harness/cg1/movie/moviectl.d3d.cpp`. A shared `harness/common/xgstubs.h` would help.

## Leads for the untouched TUs

- **render2d/uilist (0x1C0430-0x1C0F50):** 2D Bézier/line renderer. 0x1C0430 widens a polyline into
  quads (count/out on the stack, points=EAX, out=ECX, half-width XMM3). 0x1C0520 sets up the
  global 2D graph state (0x49FA98-0x49FAC0) and calls `CRaceClock::Update` (0x1B5AC0).
  0x1C07F0 recursively subdivides a cubic until 0x1C0890's flatness test passes, then 0x1C0BD0
  draws it. 0x1C09E0 is the de Casteljau split (uses 0x1622C0 lerps).
- **math/intersection:** 0x1B0650 is `SphereClassify` (see math/spheretree's driver for a matching-shape body).
- **online/netpeers:** the `CNetPlayer` message-slot table (0x1B7160/0x1B7240 above). The
  CheckPacketParity caller 0x1B7EF0 is here.
- **C_vt_003AC6F8:** the lobby client. `include/cg1/lobbyclient.h` is the only declaration.
  0x1BCA20 is the long error-code switch (it runs to 0x1BD098).

## Friction

- **Shared-signature hazard.** Changing a shared method's return type in a cg1 header (OpenFile →
  `CFile*`) broke another TU's harness stand-in (valuedb) silently. Only `progress.py` showed it.
  A cheap "compile every harness that includes this header" check would catch it.
- `progress.py` timed out on several TUs while other agents were building in parallel. Some TUs
  showed `0/0` until re-run alone.
- Bash heredocs containing `'` inside a Python heredoc broke the whole command. Writing helper
  scripts to files, or using the Write tool, avoids it.
- `variants.py` needs whole-function blocks. A "replace this snippet" mode would make loop and
  declaration-order sweeps much shorter (I generated blocks with Python each time).

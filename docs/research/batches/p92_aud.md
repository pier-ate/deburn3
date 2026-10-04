p92_aud report

va | size | status | attempts | note
0x001CA080 | 0xa6 | MATCH | 4 | CListenerRef::SetUp (this=ECX, up=EAX); local CVec3f copy via {x,y,z} init; every m_data use reloads (macro, no cached pointer)
0x001CA130 | 0xa6 | MATCH | 1 (same shape) | CListenerRef::SetFront, bit 8
0x001543B0 | 0xa7 | MATCH | 1 | CMusicPlayerImpl::Func_1543B0 now returns bool (header changed void->bool; only stand-in was audio_020.standins.cpp, replaced)
0x001CBCA0 | 0xae | MATCH | 1 | CStreamVoice::Func_1CBCA0 (levels b b c c d e on channel ids +0x174..)
0x001CBD50 | 0xae | MATCH | 1 | CStreamVoice::Func_1CBD50(int a) this=ECX a=EAX
0x001CC010 | 0xae | MATCH | 2 | CVoicePool::Release; hoist `int id = v->slotId` before the loop to get key in ESI

TU totals: audioengine 43/50 (was 38), audio_020 24/28 (was 23).

New rules
- A cross product written through macro-expanded `m_data->...` (no cached pointer) keeps the original's per-statement `mov eax,[ecx+8]` reloads; a __forceinline helper taking the cached frame pointer merged them.
- Local `CVec3f v = {p->x,p->y,p->z}; dst = v;` reproduces the movss-to-stack then integer-move copy.
- CVoicePool::Release's node unlink/push is the same shape as BankNodeMove (0x1C9DE0) but with free at +0x14 / head at +0x18.

Split corrections: none.

Merge items (header ADDs only; one signature change)
- include/audio/musicplayerdata.h: added g_awdDir (0x3EC8D0), g_awdName (0x3EC8D4), kMusicCueSoundId (0x39D468); CMusicPlayerImpl::Func_1543B0 changed void -> bool (stand-in updated).
- include/cg1/audioengine.h: CListenerRef gained SetUp/SetFront; added SRwStreamQuery, SRwVoiceQuery, RwStreamQuery (0x1F94A0), RwStreamGetVoice (0x1F9670), RwVoiceSetChannelLevel (0x1F5A10) decls.
- include/audio/trackaudio.h: CStreamVoice::Func_1CBD50(int).
- harness/cg1/audio/audioengine.drv.cpp got stand-ins for RwStreamQuery/RwStreamGetVoice (unrelated to 0x1F94A0 clobber of EBP, not needed so far).
- audio_020.standins.cpp now has CSoundBankList::Load and FindBankSound stand-ins (duplicates elsewhere are in other TUs' harness files only).
- Note: 0x1543B0's `kMenuSound` (ambientaudio.h) is really g_soundMgr.m_banks (0x40B7F4), the CSoundBankList used as `this` of Load.

symbols.csv rows
0x001CA080,CListenerRef::SetUp,function,ecx_this_eax_arg,medium,p92_aud,copies up vector to frame+0x54 and recomputes right vector
0x001CA130,CListenerRef::SetFront,function,ecx_this_eax_arg,medium,p92_aud,copies front vector to frame+0x48 and recomputes right vector
0x001CBCA0,CStreamVoice::Func_1CBCA0,function,edi_this_ecx_a_ret10,medium,p92_aud,sets channel levels on the stream's voices
0x001CBD50,CStreamVoice::Func_1CBD50,function,ecx_this_eax_a,medium,p92_aud,queries stream voices and sets default levels
0x003EC8D0,g_awdDir,data,,low,p92_aud,first %s of "%s%s%d.awd"
0x003EC8D4,g_awdName,data,,low,p92_aud,second %s of "%s%s%d.awd"
0x0039D468,kMusicCueSoundId,data,,low,p92_aud,CgsID of the menu cue sound looked up in the cue bank
0x001F94A0,RwStreamQuery,function,cdecl,low,p92_aud,(handle, query block) not decompiled; clobbers EBP
0x001F9670,RwStreamGetVoice,function,cdecl,low,p92_aud,(handle, query block) not decompiled
0x001F5A10 already named RwVoiceSetChannelLevel in the pack.

Pack issues
- 0x1CA080/0x1CA130 "struct guess" (CMemStream/SSoundConfig) wrong; real receiver is CListenerRef (+8 -> frame with vectors at +0x48/+0x54, flags +0x6C); its caller names are in listener.h.
- Pack shows kMenuSound for 0x40B7F4 but that address is g_soundMgr.m_banks (the this arg of CSoundBankList::Load).
- 0x1CBD50's callees 0x1F94A0 / 0x1F9670 had no decl or stand-in (created).

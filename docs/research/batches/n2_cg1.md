Batch n2_cg1 report
va | size | status | attempts | note
0x001BDBB0 | 0x19 | not-attempted | 0 | not a function: it is the tail (mov [eax+0x1209e]... call/pop ebx/ret at 0x1BDBC8) of CBuddyClient func at 0x1BDB70 (already in online_007.cpp, ends 0x1BDBC9). False split start.
0x001CC110 | 0x20 | MATCH | 1 | CVoiceList::CountKind1 (this=ECX)
0x001CB9E0 | 0x2a | MATCH | 1 | CChannelLevels::SetLevel(int channel EAX, float stack), channel -1 = both
0x001CBF00 | 0x2c | MATCH | 1 | CSlotTable::Layout(base EDX, stride ESI)
0x001CCDA0 | 0x2e | MATCH | 1 | CVoice::Stop
0x001CC230 | 0x30 | MATCH | 1 | HexDigitValue(char AL, uchar* ECX)
0x001C9ED0 | 0x31 | MATCH | 1 | CBankSlots::Unmark(id EDI), matches slot by +0 handle
0x001C9E50 | 0x37 | NONMATCHING | 8 | CSoundBankList::FindSound: loaded flag in AL/bank in ECX vs original CL/EAX; tried hoisted bank local, while, continue, char flag, bool local, break form
0x001C9E90 | 0x3a | MATCH | 2 | CBankSlots::Mark(id EDI): key at +4, returns handle at +0, loaded flag +8 (struct differs from Unmark's key!)
0x001CA1E0 | 0x3f | MATCH | 1 | CListenerSet::SetCount(count EDI), this=EBX (g_soundMgr+0x520), vcall slot1 Init(i)
0x001CB210 | 0x2f | MATCH | 2 | CSoundHandle::IsActive: flag must be a bitfield (bit 3) to get byte shr al,3/and al,1
0x001CB1C0 | 0x43 | MATCH | 1 | CSoundHandle::Stop
Total: 10 matched / 11 attempted (12 assigned; 1 is not a function).

New rules
- A byte flag test `mov al,[x]; shr al,3; and al,1` is a bitfield member read (unsigned char f:3, bit:1), not (flags>>3)&1 (which gives xor eax,eax; shr eax).
- Loop over 12-byte slots where the compare reads [ecx-4] and flag [ecx] means the pointer is based on the flag field: the key sits before the flag (+4 vs flag +8) while return value is +0; verify field offsets per function, two similar routines can key different fields.

Split corrections
- 0x1BDBB0 is inside the function starting at 0x1BDB70 (ends 0x1BDBC9); remove from the function list.

Merge items (include/): new file include/cg1/audioengine.h (additions only; declares CVoiceList, CChannelLevels, CSlotTable, CBankSlots, CListenerSet, HexDigitValue, RW audio stubs RwSoundStopHandle/RwSoundDetachHandle/RwSoundHandleBusy/AudioSetListenerMode). CSoundBankList::FindSound, CVoice::Stop, CSoundHandle::* defined from existing declarations. Files: src/cg1/audio/audioengine.cpp, harness/cg1/audio/audioengine.drv.cpp. Note harness/audio/audio_020.standins.cpp etc define CSoundHandle::Stop stand-ins in other TUs' harnesses (separate links, fine).

symbols.csv rows
0x0020BCE0,RwSoundStopHandle,func,cdecl,guess,disasm,RW audio handle stop (CSoundHandle::Stop)
0x0020BEB0,RwSoundDetachHandle,func,cdecl,guess,disasm,RW audio handle detach
0x0020BD20,RwSoundHandleBusy,func,cdecl,guess,disasm,RW audio handle busy query (CSoundHandle::IsActive)
0x001F7800,AudioSetListenerMode,func,cdecl,guess,disasm,called with 2 or 3 by 0x1CA1E0
0x001CC110,CVoiceList::CountKind1,func,thiscall,medium,harness,this=ECX
0x001CB9E0,CChannelLevels::SetLevel,func,thiscall,medium,harness,ret 4
0x001CBF00,CSlotTable::Layout,func,thiscall,medium,harness,base EDX stride ESI
0x001CC230,HexDigitValue,func,custom,medium,harness,c=AL out=ECX
0x001C9ED0,CBankSlots::Unmark,func,custom,medium,harness,this=ECX id=EDI
0x001C9E90,CBankSlots::Mark,func,custom,medium,harness,this=ESI id=EDI
0x001CA1E0,CListenerSet::SetCount,func,custom,medium,harness,this=EBX count=EDI

Pack gaps: 0x1BDBB0 listed as a function though it is inside 0x1BDB70; no names for 0x20BCE0/0x20BEB0/0x20BD20/0x1F7800 callees (no decl).

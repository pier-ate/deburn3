rwaE: RenderWare Audio package E, "Xbox device and voice" (src/renderware/audio/xbox/)

118 of 121 functions match, 3 marked NONMATCHING. In five of the six files every function matches.

FILES
file              functions  state
rwadevice.c       27 / 27    complete; rwlink --check: SHA-1 of the image == the original
rwaeffectparam.c   2 / 2     complete; rwlink --check == the original
rwaplatform.c      1 / 1     complete; rwlink --check == the original
rwaifxboxvoice.c   2 / 2     complete; rwlink --check == the original
rwaifxboxdevice.c  2 / 2     every function matches, but rwlink --check REFUSES the file: STATIC xboxDeviceSetTable (0x3C3E00) "used from
                             outside the file" at 0x22F73. That is `push 0x3C3E00`, a number and not an address: a false relocation, to be
                             taken out of the relocation list by its owner. Not shown to link until then.
rwavoice.c        84 / 87    not complete

OPEN
va       | size | status      | note
0x20B610 | 729  | NONMATCHING | 19 rows, registers only: frontLeft/lowFrequency in EBX/EBP the other way round, and the spill slot of `device`.
                                The 42 parameter orders that keep the game's order of the stack arguments all tried, 19 at best. Next idea:
                                the lesson of 0x20B8F0 (how often a parameter is used).
0x20BEB0 | 962  | NONMATCHING | one pair of instructions (mov ecx,7 / lea edi) in the copy of the format. rwperm cannot parse the function
                                ("missing ;"), so no permuter ran on it.
0x20D130 | 2852 | NONMATCHING | 2850 bytes, 86 rows, mostly stack slots; the order of the I3DL2 source's fields (74 rows at best with other
                                orders, not taken over); one `mov eax, edx` missing. No permuter ran on it.

NOT CHECKED
- rwavoice.c's .rdata: the float scalars have addresses only where a matching function reads them. Unused ones (minFrequency, angleCentre, most
  bias/offset values) stand in the order read from the data, unproved.
- rwmatch lists D3DDIRTYFROMTEXTURESTATE / D3DDIRTYFROMRENDERSTATE (264 bytes, from the XDK header) in rwavoice.c's .rdata without an address. Look
  at it when the file is complete.
- Names of functions, fields and ids are mine, from what the code does.

MAP CORRECTIONS (address,name,file,evidence)
0x20A090,(commits the I3DL2 listener),rwadevice.c,not SetHeadroom
0x20A1F0 / 0x20A2D0 / 0x20A2E0,physical listener set/get,rwadevice.c,not effects
0x20A220,GetOutputLevels,rwadevice.c,calls 0x2F55E8
0x20A280,GetEffectData,rwadevice.c,calls 0x2F5543
0x20A330,GetSpeakers,rwadevice.c,returns the device's speakers
0x20B4B0,VoiceResetBuffer,rwavoice.c,static
0x20B590,VoiceStop,rwavoice.c,StopEx and wait for the status
0x20B610,VoiceEncodeLevels,rwavoice.c,signs of the levels choose the encoder's mix bins
0x20B8F0,VoicePan,rwavoice.c,levels of the speakers from an angle
0x20BDF0,VoiceGetDefaultMixBins,rwavoice.c,chooses from _rwaDefaultMixBins
0x20BEB0,RwaVoiceSetWave,rwavoice.c,sets wave and format and makes the buffer
0x20C280,RwaVoiceGetWave,rwavoice.c,not GetI3DL2
0x20C2B0,(reverb level),rwavoice.c,not headroom
0x20C2F0 / 0x20C310,cone orientation,rwavoice.c,
0x20C330 / 0x20C360,buffer cone orientation,rwavoice.c,
0x20C670 / 0x20C6A0,buffer position,rwavoice.c,x negated
0x20C6D0 / 0x20C700,buffer velocity,rwavoice.c,x negated
0x20CA50,VoiceConstruct,rwavoice.c,class function
0x20D050,VoiceStopIfOutput,rwavoice.c,callback over all objects
0x20D130,VoiceEndFrame,rwavoice.c,class function
0x20DFD0,_rwaXboxWaveGetAddress,(rwaxboxwave),called from rwavoice.c
0x24D5E0 / 0x24D650,sound list,,not the voice's
0x20F9A0,(size 14),,
0x1FACE0,takes a wave (flag 0x80),,not a voice
0x20C390 and following: the names are in rwavoice.c.
config/symbols.csv: RwDsp*, RwSound* and AudioAttachEffects names in this range are wrong. Names of the folded DirectSound functions
(0x2F4217-0x2F726C) are in the doc section. No symbols.csv rows proposed: these addresses are in the generated map.

HEADER WISHES (headers that are not mine)
- rwalistener.h: a named data structure inside RwaPhysListener.
- prototypes: _rwaInterfaceOpenAll; _rwaXboxWaveClassRelease and _rwaXboxWaveGetAddress (0x20DFD0) for the owner of rwaxboxwave.
- RwaMixEntry.unknown8 is the index of the voice's mix bin; VoiceEndFrame writes it.
- rwaUUIDVoiceSetUp / GetUp and the ...At ids are the buffer's position and velocity on the Xbox. rwaUUIDVoice* is declared in rwavoice.h and in
  rwasound.h: one of them should go.
- rwavoice.h (mine): RwaDeviceParams.speakers is RwUInt32, RwaDeviceData.speakers RwInt32; VoicePan compares the second one signed.

TOOLS
- tools/rwmatch.py: one line of mine in check(): the test for bytes behind a function also accepts the end of a range. test_rwmatch.py: 13 tests OK.

RULES LEARNED: docs/research/renderware-matching.md, "Rules from the Xbox device and voice (rwaE)". The best one: write equal stores in every switch
case; the number of uses of a parameter decides its register (0x20B8F0: 177 rows -> match).
Scratch: build/agent_rwaE/ (can go).

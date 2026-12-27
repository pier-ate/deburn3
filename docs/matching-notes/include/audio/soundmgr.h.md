# Matching notes: include/audio/soundmgr.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The cg1 engine base of CSoundMgr (esc56): its own slots 0-2 are 0x1CA680 (pause), 0x1CA710 (resume) and
0x1CA780 (CSoundMgr's slot 2, not overridden). CSoundMgr overrides 0 and 1 and calls these qualified; the
base is never instantiated, so its vtable is discarded and neither address appears in the XBE. Being
virtual, they keep thiscall (R1: this=ECX, as in the game). A view: CSoundMgr does not derive from it.

`void PauseVoices() { ((CAudioMgrBase *)this)->CAudioMgrBase::Pause(); }`
0x001CA680 (esc56)

`void ResumeVoices() { ((CAudioMgrBase *)this)->CAudioMgrBase::Resume(); }`
0x001CA710 (esc56)

`char          m_pad6b66[0x6B70 - 0x6B66];`
dp1: the next object stands at 0x411E80; no code reads the last 8 bytes

# Matching notes: src/profile/profiles.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const char *g_slotDefaultName;`
0x004A1C7C (profile_002.cpp, q33x)

## 0x00021D60 C_vt_003AADFC::OnMessage

FUNCTION: 0x00021d60 ?OnMessage@C_vt_003AADFC@@UAEXHHHH@Z
The two m_current->OnMessage arms are tail calls that patch the four incoming argument slots
(`jmp [edx]`): only legal because LTCG sees that Poll does not capture &msg (esc109: the Poll
stand-in's CONV_STACK(outSize) made it look captured).
Save-flow state that polls the device (the poll's out-size reuses the message argument): the
flow is told how a failed poll ended.

## 0x000222C0 C_vt_003AADF0::OnMessage

The save flow's master with its six states (q33x: from core/objdata.cpp, where it had none of them; g_saveMasterStates above holds their
offsets). The other files declare it with a base class, so the names they use are aliases of this object.

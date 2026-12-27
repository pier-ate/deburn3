# Matching notes: src/audio/soundmgrpause.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00135740 CSoundMgr::SetSfxVolume

FUNCTION: 0x00135740  (esc38: the XMM0/XMM1 swap came from the driver escaping g_sfxGainCScale, which the game never writes)
Sets the effects volume (0.1 .. 1).

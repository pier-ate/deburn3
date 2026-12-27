# Matching notes: include/cg1/audioengine.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x001CA270 is CListenerSet::Find (esc659; formerly a __fastcall FindListener(pos, id) free function).

0x1CD8D0 CSoundPlayer::Play (params=EDI, this=ESI). A free-function view of it (esc229: the member is the
game's single function; this forwarder is always expanded).

(q27x) The mix bins of a RenderWare voice, as LoadChannelLayer 0x1CA820 hands them over: front, centre, low frequency and back at volume 0,
the bins 0x11 and 0x12 (DSMIXBIN_FXSEND_6 and 7, the reverb's inputs) at full volume.

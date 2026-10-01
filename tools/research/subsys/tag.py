import pickle, re, collections
d = pickle.load(open('build/agent_subsys/feat.pkl','rb')); feat = d['feat']
RULES = [  # (tag, regex over strings)
 ('online', r'ea\.com|GAMERTAG|NETCFG|BUDDY|SYSFLAGS|IDENT|USERPARAMS|PASSCODE|SERVICEID|%d\.%d\.%d\.%d|0\.0\.0\.0|XBL|password|TOSAC|NEWS_URL|harassment|<html>|DNAS|PERS|^ROOM$|^MAIL$|^TEXT$|^NAME$'),
 ('valuedb', r'GtCommVa|vdb\.xml'),
 ('audio', r'\.awd|Sound/|ValueDB/Sound|VehicleAudioAI|\.xwb|EATrax|^dj|Boost(Out|In|Loop|Big|Sml)|bstps|trkeng|buseng|cartar|crashescap|trafskd|_v[12]$|B3XboxFx|Volume|Pitch'),
 ('video', r'\.xmv|movie|ovid'),
 ('rumble/input', r'Rumble|Jolt'),
 ('camera', r'Camera|Camchange|HandyCam|InGame/Effect'),
 ('replay', r'\.kfs|Replay|Ghost car'),
 ('ai', r'^AI/|aggression|AI car|slam'),
 ('score/boost', r'Score/|Boost Bar|BP$|Boost value'),
 ('vehicle physics', r'VehiclePhysics|Physics/|Air Ram|Mass \(Kg\)'),
 ('vehicle/assets', r'pveh|HEVY|HSPC|SUPR|SPRT|CUPE|MSCL|TRAF|COMPCAR|vlist'),
 ('hud', r'HUD_|hud_|boostfire|boostflare|pickup_|CarArrow|AWARDED|Strikeout|%01d:%02d|%02d:%02d:%02d'),
 ('frontend', r'Frontend|Buttons|TButton|loading_bars|volumebar|Profile [123]|LOADING|Head..\.bin|Global..\.bin|LoadScrn|Show All|Unlock All|stagehed|-st[12]$|CHEATS'),
 ('save/profile', r'Gamedata\.bgd|SgRcF|RRgeF|BrLpF|CRASHEXTRA|RACEEXTRA|DCDP'),
 ('render/fx', r'^fx|radialblur|envmap|blobbyshadow|Glass|Font$|\.bum|Fresnel|corona|sunblob|enviro\.dat|Bloom|TrackBloom|static\.dat|streamed\.dat|\.btv|\.bgv'),
 ('track/world', r'tracks?/|Tracks/|tlist'),
 ('disc/fileio', r'disc you|dvd:|dirty or damaged'),
]
def tags_for(v):
    f = feat[v]; t = collections.Counter()
    for s in f['strs']:
        for tag, rx in RULES:
            if re.search(rx, s): t[tag] += 1; break
    ln = f['libnames']; lr = f['libregions']
    for n, c in ln.items():
        if n.startswith('D3D') or n.startswith('XG'): t['render/fx'] += c
        elif 'DirectSound' in n or 'dsound' in n or 'Soundtrack' in n: t['audio'] += c
        elif 'XMV' in n.upper() and 'xmv' in n: t['video'] += c
        elif 'XInput' in n: t['rumble/input'] += c
        elif re.search(r'CreateFile|ReadFile|SetFilePointer|GetFileSize|FindFirst|FindClose|GetDiskCluster', n): t['disc/fileio'] += c
        elif re.search(r'XCreateSaveGame|XCalculateSignature|XFindFirstSaveGame|XDeleteSaveGame', n): t['save/profile'] += c
        elif re.search(r'ntoh|hton|WSA|XOnline|XNet|socket|recv|send', n): t['online'] += c
    if lr.get('rw'): t['rw-user'] += lr['rw']
    if lr.get('XNET') or lr.get('XONLINE'): t['online'] += 1
    if lr.get('DSOUND'): t['audio'] += 1
    if lr.get('XMV'): t['video'] += 1
    if lr.get('XPP'): t['rumble/input'] += 1
    return t
if __name__ == '__main__':
    tags = {v: tags_for(v) for v in feat}
    pickle.dump(tags, open('build/agent_subsys/tags.pkl','wb'))
    for v in sorted(feat):
        t = tags[v]
        if t:
            s = feat[v]['strs'][:2]
            print(f"{v:#08x} {feat[v]['size']:6} " + ','.join(f'{k}:{c}' for k, c in t.most_common(3)) + '  ' + ' | '.join(x[:30] for x in s))
